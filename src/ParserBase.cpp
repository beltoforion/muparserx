/** \file
    \brief Implementation of the muParserX engine.

    <pre>
               __________                                 ____  ___
     _____  __ _\______   \_____ _______  ______ __________\   \/  /
    /     \|  |  \     ___/\__  \\_  __ \/  ___// __ \_  __ \     /
    |  Y Y  \  |  /    |     / __ \|  | \/\___ \\  ___/|  | \/     \
    |__|_|  /____/|____|    (____  /__|  /____  >\___  >__| /___/\  \
          \/                     \/           \/     \/           \_/
    Copyright (C) 2026 Ingo Berg
    All rights reserved.

    Redistribution and use in source and binary forms, with or without
    modification, are permitted provided that the following conditions are met:

    * Redistributions of source code must retain the above copyright notice,
    this list of conditions and the following disclaimer.
    * Redistributions in binary form must reproduce the above copyright notice,
    this list of conditions and the following disclaimer in the documentation
    and/or other materials provided with the distribution.

    THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND
    ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
    WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED.
    IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT,
    INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT
    NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
    PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
    WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
    ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
    POSSIBILITY OF SUCH DAMAGE.
    </pre>
    */
#include "muparserx/ParserBase.h"

#include <cmath>
#include <memory>
#include <vector>
#include <sstream>

#include "muparserx/Generic.h"
#include "muparserx/LinAlg.h"
#include "muparserx/Defines.h"
#include "muparserx/IfThenElse.h"
#include "muparserx/OprtBinAssign.h"
#include "muparserx/OprtIndex.h"
#include "muparserx/OprtMatrix.h"
#include "muparserx/ScriptTokens.h"
#include "muparserx/OprtBinShortcut.h"

using namespace std;

namespace mup
{

//------------------------------------------------------------------------------
const char *g_sCmdCode[] = {"BRCK. OPEN       ", "BRCK. CLOSE      ",
                            "IDX OPEN         ", "IDX CLOSE        ",
                            "SQR BRCK. OPEN   ", "SQR BRCK. CLOSE  ",
                            "ARG_SEP          ", "IF               ",
                            "ELSE             ", "ENDIF            ",
                            "VAL              ", "FUNC             ",
                            "OPRT_BIN         ", "OPRT_IFX         ",
                            "OPRT_PFX         ", "SC_BEGIN         ",
                            "SC_END           ", "END              ",
                            "NEWLINE          ", "IDX_LAST         ",
                            "UNKNOWN          ", nullptr};

//------------------------------------------------------------------------------
bool ParserXBase::s_bDumpStack = false;
bool ParserXBase::s_bDumpRPN = false;

//------------------------------------------------------------------------------
/** \brief Identifiers for built in binary operators.

      When defining custom binary operators with AddOprt(...) make sure not to choose
      names conflicting with these definitions.
      */
const char *ParserXBase::c_DefaultOprt[] = {"(", ")",
                                            "(", // index, the token reader decides by position
                                            ")", "[", "]", ",", "?", ":", 0};

//------------------------------------------------------------------------------
ParserXBase::ParserXBase(const ParserOptions &options)
    : m_FunDef()
    , m_PostOprtDef()
    , m_InfixOprtDef()
    , m_OprtDef()
    , m_OprtShortcutDef()
    , m_valDef()
    , m_varDef()
    , m_pParserEngine(&ParserXBase::ParseFromString)
    , m_pTokenReader()
    , m_valDynVarShadow()
    , m_sNameChars()
    , m_sOprtChars()
    , m_sInfixOprtChars()
    , m_bIsQueryingExprVar(false)
    , m_options(options)
    , m_rpn()
    , m_vStackBuffer()
{
    if (m_options.dialect.indexBase != 0 && m_options.dialect.indexBase != 1)
        ThrowError(ErrorContext(ecINVALID_INDEX_BASE));

    const std::string &types = m_options.dialect.types;
    if (types.find('f') == std::string::npos || types.find_first_not_of("fcsbm") != std::string::npos)
        ThrowError(ErrorContext(ecINVALID_TYPE_LIST));

    if (!m_options.linAlg)
        m_options.linAlg = std::make_shared<LinAlg>();

    if (m_options.seed)
        m_pRandom = std::make_unique<std::mt19937_64>(*m_options.seed);

    InitTokenReader();
}

//---------------------------------------------------------------------------
/** \brief Copy constructor.
      \param a_Parser Reference to the other parser object

      Implemented by calling Assign(a_Parser)
      */
ParserXBase::ParserXBase(const ParserXBase &a_Parser)
    : m_FunDef()
    , m_PostOprtDef()
    , m_InfixOprtDef()
    , m_OprtDef()
    , m_OprtShortcutDef()
    , m_valDef()
    , m_varDef()
    , m_pParserEngine(&ParserXBase::ParseFromString)
    , m_pTokenReader()
    , m_valDynVarShadow()
    , m_sNameChars()
    , m_sOprtChars()
    , m_sInfixOprtChars()
    , m_options()
    , m_rpn()
    , m_vStackBuffer()
{
    m_pTokenReader.reset(new TokenReader(this));
    Assign(a_Parser);
}

//---------------------------------------------------------------------------
/** \brief Destructor.
      \throw nothrow
      */
ParserXBase::~ParserXBase()
{
    // It is important to release the stack buffer before
    // releasing the value cache. Since it may contain
    // Values referencing the cache.
    m_vStackBuffer.clear();
    m_cache.ReleaseAll();
}

//---------------------------------------------------------------------------
/** \brief Assignement operator.
      \param a_Parser Object to copy to this.
      \return *this
      \throw nothrow

      Implemented by calling Assign(a_Parser). Self assignement is suppressed.
      */
ParserXBase &ParserXBase::operator=(const ParserXBase &a_Parser)
{
    Assign(a_Parser);
    return *this;
}

//---------------------------------------------------------------------------
/** \brief Copy state of a parser object to this.
      \param a_Parser the source object.

      Clears Variables and Functions of this parser.
      Copies the states of all internal variables.
      Resets parse function to string parse mode.
      */
void ParserXBase::Assign(const ParserXBase &ref)
{
    if (&ref == this)
        return;

    // Don't copy bytecode instead cause the parser to create new bytecode
    // by resetting the parse function.
    ReInit();

    m_pTokenReader.reset(ref.m_pTokenReader->Clone(this));

    m_OprtDef = ref.m_OprtDef;
    m_OprtShortcutDef = ref.m_OprtShortcutDef;
    m_FunDef = ref.m_FunDef;
    m_PostOprtDef = ref.m_PostOprtDef;
    m_InfixOprtDef = ref.m_InfixOprtDef;
    m_valDef = ref.m_valDef;
    m_valDynVarShadow = ref.m_valDynVarShadow;
    m_varDef = ref.m_varDef; // Copy user defined variables

    // Copy charsets
    m_sNameChars = ref.m_sNameChars;
    m_sOprtChars = ref.m_sOprtChars;
    m_sInfixOprtChars = ref.m_sInfixOprtChars;

    m_options = ref.m_options;
    m_pRandom = m_options.seed ? std::make_unique<std::mt19937_64>(*m_options.seed) : nullptr;

    // Things that should not be copied:
    // - m_vStackBuffer
    // - m_cache
    // - m_rpn
    // - m_real
}

//---------------------------------------------------------------------------
/** \brief Evaluate the expression.
      \pre A formula must be set.
      \pre Variables must have been set (if needed)
      \sa SetExpr
      \return The evaluation result
      \throw ParseException if no Formula is set or in case of any other error related to the formula.

      A note on const correctness:
      I consider it important that Calc is a const function.
      Due to caching operations Calc changes only the state of internal variables with one exception
      m_UsedVar this is reset during string parsing and accessible from the outside. Instead of making
      Calc non const GetExprVar is non const because it explicitely calls Eval() forcing this update.
      */
const IValue &ParserXBase::Eval() const
{
    try
    {
        return (this->*m_pParserEngine)();
    }
    catch (const std::bad_alloc &)
    {
        ThrowError(ErrorContext(ecOUT_OF_MEMORY));
    }
    catch (ParserError &exc)
    {
        exc.SetMessages(m_options.messages);
        throw;
    }
}

//---------------------------------------------------------------------------
/** \brief Return the strings of all Operator identifiers.
      \return Returns a pointer to the c_DefaultOprt array of const char *.
      \throw nothrow

      GetOprt is a const function returning a pinter to an array of const char pointers.
      */
const char **ParserXBase::GetOprtDef() const { return (const char **)(&c_DefaultOprt[0]); }

//---------------------------------------------------------------------------
/** \brief Define the set of valid characters to be used in names of
              functions, variables, constants.
              */
void ParserXBase::DefineNameChars(const char *a_szCharset) { m_sNameChars = a_szCharset; }

//---------------------------------------------------------------------------
/** \brief Define the set of valid characters to be used in names of
             binary operators and postfix operators.
             \param a_szCharset A string containing all characters that can be used
             in operator identifiers.
             */
void ParserXBase::DefineOprtChars(const char *a_szCharset) { m_sOprtChars = a_szCharset; }

//---------------------------------------------------------------------------
/** \brief Define the set of valid characters to be used in names of
             infix operators.
             \param a_szCharset A string containing all characters that can be used
             in infix operator identifiers.
             */
void ParserXBase::DefineInfixOprtChars(const char *a_szCharset) { m_sInfixOprtChars = a_szCharset; }

//---------------------------------------------------------------------------
/** \brief Virtual function that defines the characters allowed in name identifiers.
      \sa #ValidOprtChars, #ValidPrefixOprtChars
      */
const char *ParserXBase::ValidNameChars() const
{
    MUP_VERIFY(m_sNameChars.size());
    return m_sNameChars.c_str();
}

//---------------------------------------------------------------------------
/** \brief Virtual function that defines the characters allowed in operator definitions.
      \sa #ValidNameChars, #ValidPrefixOprtChars
      */
const char *ParserXBase::ValidOprtChars() const
{
    MUP_VERIFY(m_sOprtChars.size());
    return m_sOprtChars.c_str();
}

//---------------------------------------------------------------------------
/** \brief Virtual function that defines the characters allowed in infix operator definitions.
      \sa #ValidNameChars, #ValidOprtChars
      */
const char *ParserXBase::ValidInfixOprtChars() const
{
    MUP_VERIFY(m_sInfixOprtChars.size());
    return m_sInfixOprtChars.c_str();
}

//---------------------------------------------------------------------------
/** \brief Initialize the token reader.
      \post m_pTokenReader.Get()!=0
      \throw nothrow

      Create new token reader object and submit pointers to function, operator,
      constant and variable definitions.
      */
void ParserXBase::InitTokenReader() { m_pTokenReader.reset(new TokenReader(this)); }

//---------------------------------------------------------------------------
/** \brief Reset parser to string parsing mode and clear internal buffers.
      \throw nothrow

      Resets the token reader.
      */
//---------------------------------------------------------------------------
/** \brief Evaluate the expression, the result must be a real number.

    This is faster than Eval if the expression contains only real numbers.
  */
float_type ParserXBase::EvalFloat() const
{
    float_type result;
    if (m_real.IsValid() && !m_real.IsBool() && m_real.Eval(result))
        return result;

    const IValue &val = Eval();
    if (!val.IsNonComplexScalar())
    {
        ErrorContext err;
        err.Expr = GetExpr();
        err.Errc = ecTYPE_CONFLICT;
        err.Pos = 0;
        err.Ident = val.ToString();
        err.Type1 = val.GetType();
        err.Type2 = 'f';
        ThrowError(err);
    }

    return val.GetFloat();
}

//---------------------------------------------------------------------------
/** \brief Evaluate an expression containing only real numbers. */
const IValue &ParserXBase::EvalReal() const
{
    float_type result;
    if (!m_real.Eval(result))
        return ParseFromRPN();

    m_realResult.SetScalar(result, m_real.IsBool());
    return m_realResult;
}

//---------------------------------------------------------------------------
void ParserXBase::ReInit() const
{
    m_pParserEngine = &ParserXBase::ParseFromString;
    m_pTokenReader->ReInit();
    m_rpn.Reset();
    m_real.Reset();
    m_vStackBuffer.clear();
    m_nPos = 0;
}

//---------------------------------------------------------------------------
/** \brief The settings passed to the constructor, linAlg is never a null pointer. */
const ParserOptions &ParserXBase::GetOptions() const { return m_options; }

//---------------------------------------------------------------------------
/** \brief The random number generator used by rand, randn and randi. */
std::mt19937_64 &ParserXBase::GetRandomGenerator()
{
    if (m_pRandom)
        return *m_pRandom;

    // One generator per thread, parsers can be used in several threads
    static thread_local std::mt19937_64 gen(std::random_device{}());
    return gen;
}

//---------------------------------------------------------------------------
/** \brief Adds a new package to the parser.

    The parser becomes the owner of the package pointer and is responsible for
    its deletion.
    */
void ParserXBase::AddPackage(IPackage *p) { p->AddToParser(this); }

//---------------------------------------------------------------------------
/** \brief Add a value reader object to muParserX.
      \param a_pReader Pointer to the value reader object.
      */
void ParserXBase::AddValueReader(IValueReader *a_pReader) { m_pTokenReader->AddValueReader(a_pReader); }

//---------------------------------------------------------------------------
/** \brief Check if a given name contains invalid characters.
      \param a_strName The name to check
      \param a_szCharSet The characterset
      \throw ParserException if the name contains invalid charakters.
      */
void ParserXBase::CheckName(const std::string &a_strName, const std::string &a_szCharSet) const
{
    if (!a_strName.length() || (a_strName.find_first_not_of(a_szCharSet) != std::string::npos) ||
        (a_strName[0] >= (char)'0' && a_strName[0] <= (char)'9') || a_strName == TokenReader::c_ReservedName)
    {
        Error(ecINVALID_NAME);
    }
}

//---------------------------------------------------------------------------
/** \brief Set the mathematical expression.
      \param a_sExpr String with the expression
      \throw ParserException in case of syntax errors.

      Triggers first time calculation thus the creation of the bytecode and
      scanning of used variables.
      */
void ParserXBase::SetExpr(const std::string &a_sExpr)
{
    try
    {
        m_pTokenReader->SetExpr(a_sExpr);
    }
    catch (ParserError &exc)
    {
        exc.SetMessages(m_options.messages);
        throw;
    }

    ReInit();
}

//---------------------------------------------------------------------------
/** \brief Add a user defined variable.
      \param a_sName The variable name
      \param a_Var The variable to be added to muParserX
      */
void ParserXBase::DefineVar(const std::string &ident, const Variable &var)
{
    CheckName(ident, ValidNameChars());

    CheckForEntityExistence(ident, ecVARIABLE_DEFINED);

    if (var.GetRealPtr() == nullptr && var.GetPtr() == nullptr)
        ThrowError(ErrorContext(ecINVALID_VAR_PTR, 0, ident));

    m_varDef[ident] = ptr_tok_type(var.Clone());
}

void ParserXBase::CheckForEntityExistence(const std::string &ident, EErrorCodes error_code)
{
    if (IsVarDefined(ident) || IsConstDefined(ident) || IsFunDefined(ident) || IsOprtDefined(ident) ||
        IsPostfixOprtDefined(ident) || IsInfixOprtDefined(ident))
        ThrowError(ErrorContext(error_code, 0, ident));
}

//---------------------------------------------------------------------------
/** \brief Define a parser Constant.
        \param a_sName The name of the constant
        \param a_Val Const reference to the constants value

        Parser constants are handed over by const reference as opposed to variables
        which are handed over by reference. Consequently the parser can not change
        their value.
        */
void ParserXBase::DefineConst(const std::string &ident, const Value &val)
{
    CheckName(ident, ValidNameChars());

    CheckForEntityExistence(ident, ecCONSTANT_DEFINED);

    m_valDef[ident] = ptr_tok_type(val.Clone());
}

//---------------------------------------------------------------------------
/** \brief Add a callback object to the parser.
        \param a_pFunc Pointer to the intance of a parser callback object
        representing the function.
        \sa GetFunDef, functions

        The parser takes ownership over the callback object.
        */
void ParserXBase::DefineFun(const ptr_cal_type &fun)
{
    // "name(1)" is either a function call or an index, the name must be unique
    if (IsFunDefined(fun->GetIdent()) || IsVarDefined(fun->GetIdent()) || IsConstDefined(fun->GetIdent()))
        ThrowError(ErrorContext(ecFUNOPRT_DEFINED, 0, fun->GetIdent()));

    if (fun->GetIdent() == TokenReader::c_ReservedName)
        Error(ecINVALID_NAME);

    fun->SetParent(this);
    m_FunDef[fun->GetIdent()] = ptr_tok_type(fun->Clone());
}

//---------------------------------------------------------------------------
/** \brief Define a binary operator.
        \param a_pCallback Pointer to the callback object
        */
void ParserXBase::DefineOprt(const TokenPtr<IOprtBin> &oprt)
{
    if (IsOprtDefined(oprt->GetIdent()))
        ThrowError(ErrorContext(ecFUNOPRT_DEFINED, 0, oprt->GetIdent()));

    oprt->SetParent(this);
    m_OprtDef[oprt->GetIdent()] = ptr_tok_type(oprt->Clone());
}

//---------------------------------------------------------------------------
/** \brief Define a short circuit operator.
        \param a_pCallback Pointer to the callback object
        */
void ParserXBase::DefineOprt(const TokenPtr<IOprtBinShortcut> &oprt)
{
    if (IsOprtDefined(oprt->GetIdent()))
        ThrowError(ErrorContext(ecFUNOPRT_DEFINED, 0, oprt->GetIdent()));

    m_OprtShortcutDef[oprt->GetIdent()] = ptr_tok_type(oprt->Clone());
}

//---------------------------------------------------------------------------
/** \brief Add a user defined operator.
      \post Will reset the Parser to string parsing mode.
      \param a_pOprt Pointer to a unary postfix operator object. The parser will
      become the new owner of this object hence will destroy it.
      */
void ParserXBase::DefinePostfixOprt(const TokenPtr<IOprtPostfix> &oprt)
{
    if (IsPostfixOprtDefined(oprt->GetIdent()))
        ThrowError(ErrorContext(ecFUNOPRT_DEFINED, 0, oprt->GetIdent()));

    // Operator is not added yet, add it.
    oprt->SetParent(this);
    m_PostOprtDef[oprt->GetIdent()] = ptr_tok_type(oprt->Clone());
}

//---------------------------------------------------------------------------
/** \brief Add a user defined operator.
    \param a_pOprt Pointer to a unary postfix operator object. The parser will
           become the new owner of this object hence will destroy it.
*/
void ParserXBase::DefineInfixOprt(const TokenPtr<IOprtInfix> &oprt)
{
    if (IsInfixOprtDefined(oprt->GetIdent()))
        ThrowError(ErrorContext(ecFUNOPRT_DEFINED, 0, oprt->GetIdent()));

    // Function is not added yet, add it.
    oprt->SetParent(this);
    m_InfixOprtDef[oprt->GetIdent()] = ptr_tok_type(oprt->Clone());
}

//---------------------------------------------------------------------------
void ParserXBase::RemoveVar(const std::string &ident)
{
    m_varDef.erase(ident);
    ReInit();
}

//---------------------------------------------------------------------------
void ParserXBase::RemoveConst(const std::string &ident)
{
    m_valDef.erase(ident);
    ReInit();
}

//---------------------------------------------------------------------------
void ParserXBase::RemoveFun(const std::string &ident)
{
    m_FunDef.erase(ident);
    ReInit();
}

//---------------------------------------------------------------------------
void ParserXBase::RemoveOprt(const std::string &ident)
{
    m_OprtDef.erase(ident);
    m_OprtShortcutDef.erase(ident);
    ReInit();
}

//---------------------------------------------------------------------------
void ParserXBase::RemovePostfixOprt(const std::string &ident)
{
    m_PostOprtDef.erase(ident);
    ReInit();
}

//---------------------------------------------------------------------------
void ParserXBase::RemoveInfixOprt(const std::string &ident)
{
    m_InfixOprtDef.erase(ident);
    ReInit();
}

//---------------------------------------------------------------------------
bool ParserXBase::IsVarDefined(const std::string &ident) const { return m_varDef.find(ident) != m_varDef.end(); }

//---------------------------------------------------------------------------
bool ParserXBase::IsConstDefined(const std::string &ident) const { return m_valDef.find(ident) != m_valDef.end(); }

//---------------------------------------------------------------------------
bool ParserXBase::IsFunDefined(const std::string &ident) const { return m_FunDef.find(ident) != m_FunDef.end(); }

//---------------------------------------------------------------------------
bool ParserXBase::IsOprtDefined(const std::string &ident) const
{
    return m_OprtDef.find(ident) != m_OprtDef.end() || m_OprtShortcutDef.find(ident) != m_OprtShortcutDef.end();
}

//---------------------------------------------------------------------------
bool ParserXBase::IsPostfixOprtDefined(const std::string &ident) const
{
    return m_PostOprtDef.find(ident) != m_PostOprtDef.end();
}

//---------------------------------------------------------------------------
bool ParserXBase::IsInfixOprtDefined(const std::string &ident) const
{
    return m_InfixOprtDef.find(ident) != m_InfixOprtDef.end();
}

//---------------------------------------------------------------------------
/** \brief Return a map containing the used variables only. */
const var_maptype &ParserXBase::GetExprVar() const
{
    utils::scoped_setter<bool> guard(m_bIsQueryingExprVar, true);

    // Create RPN,  but do not compute the result or switch to RPN
    // parsing mode. The expression may contain yet to be defined variables.
    try
    {
        CreateRPN();
    }
    catch (ParserError &exc)
    {
        exc.SetMessages(m_options.messages);
        throw;
    }

    return m_pTokenReader->GetUsedVar();
}

//---------------------------------------------------------------------------
/** \brief Return a map containing the used variables only. */
const var_maptype &ParserXBase::GetVar() const { return m_varDef; }

//---------------------------------------------------------------------------
/** \brief Return a map containing all parser constants. */
const val_maptype &ParserXBase::GetConst() const { return m_valDef; }

//---------------------------------------------------------------------------
/** \brief Return prototypes of all parser functions.
      \return #m_FunDef
      \sa FunProt, functions
      \throw nothrow

      The return type is a map of the public type #fun_maptype containing the prototype
      definitions for all numerical parser functions. String functions are not part of
      this map. The Prototype definition is encapsulated in objects of the class FunProt
      one per parser function each associated with function names via a map construct.
      */
const fun_maptype &ParserXBase::GetFunDef() const { return m_FunDef; }

//---------------------------------------------------------------------------
/** \brief Retrieve the mathematical expression. */
const std::string &ParserXBase::GetExpr() const { return m_pTokenReader->GetExpr(); }

//---------------------------------------------------------------------------
/** \brief Get the version number of muParserX.
      \return A string containing the version number of muParserX.
      */
std::string ParserXBase::GetVersion() { return MUP_PARSER_VERSION; }

//---------------------------------------------------------------------------
void ParserXBase::ApplyRemainingOprt(Stack<ptr_tok_type> &stOpt) const

{
    while (stOpt.size() && stOpt.top()->GetCode() != cmBO && stOpt.top()->GetCode() != cmIO &&
           stOpt.top()->GetCode() != cmSBO && stOpt.top()->GetCode() != cmIF)
    {
        ptr_tok_type &op = stOpt.top();
        switch (op->GetCode())
        {
        case cmOPRT_INFIX:
        case cmOPRT_BIN: ApplyFunc(stOpt, 2); break;
        case cmSHORTCUT_END: ApplyOprtShortcut(stOpt); break;
        case cmELSE: ApplyIfElse(stOpt); break;
        default: Error(ecINTERNAL_ERROR);
        } // switch operator token type
    } // While operator stack not empty
}

//---------------------------------------------------------------------------
/** \brief Simulates the call of a parser function with its corresponding arguments.
      \param a_stOpt The operator stack
      \param a_stVal The value stack
      \param a_iArgCount The number of function arguments
      */
void ParserXBase::ApplyFunc(Stack<ptr_tok_type> &a_stOpt, int a_iArgCount) const
{
    if (a_stOpt.empty())
        return;

    ptr_tok_type tok = a_stOpt.pop();
    ICallback *pFun = tok->AsICallback();

    int iArgCount = (pFun->GetArgc() >= 0) ? pFun->GetArgc() : a_iArgCount;
    pFun->SetNumArgsPresent(iArgCount);

    if (auto *pAssign = dynamic_cast<OprtMultiAssign *>(pFun))
    {
        // The right hand side must be a function call, its token is the last one in the rpn.
        ICallback *pRhs = (m_rpn.GetSize() > 0) ? m_rpn.GetData().back()->AsICallback() : nullptr;
        if (pRhs == nullptr || pRhs->GetCode() != cmFUNC || pAssign->GetTargetCount() > pRhs->GetRetc())
            Error(ecMULTI_ASSIGN, pAssign->GetExprPos(), pAssign);

        pRhs->SetNumRetsPresent(pAssign->GetTargetCount());
    }

    m_nPos -= (iArgCount - 1);
    m_rpn.Add(tok);
}

void ParserXBase::ApplyOprtShortcut(Stack<ptr_tok_type> &a_stOpt) const
{
    if (a_stOpt.empty())
        return;

    ptr_tok_type tok = a_stOpt.pop();
    m_nPos -= 1;
    m_rpn.Add(tok);
}

//---------------------------------------------------------------------------
/** \brief Simulates the effect of the execution of an if-then-else block.
*/
void ParserXBase::ApplyIfElse(Stack<ptr_tok_type> &a_stOpt) const
{
    while (a_stOpt.size() && a_stOpt.top()->GetCode() == cmELSE)
    {
        MUP_VERIFY(a_stOpt.size() > 0);
        MUP_VERIFY(m_nPos >= 3);
        MUP_VERIFY(a_stOpt.top()->GetCode() == cmELSE);

        ptr_tok_type opElse = a_stOpt.pop();
        ptr_tok_type opIf = a_stOpt.pop();
        MUP_VERIFY(opElse->GetCode() == cmELSE)

        if (opIf->GetCode() != cmIF)
        {
            ErrorContext err;
            err.Expr = m_pTokenReader->GetExpr();
            err.Errc = ecMISPLACED_COLON;
            err.Pos = m_pTokenReader->GetPos();
            throw ParserError(err);
        }

        // If then else has 3 arguments and creates one return value (3-1=2)
        m_nPos -= 2;
        m_rpn.Add(ptr_tok_type(new TokenIfThenElse(cmENDIF)));
    }
}

//---------------------------------------------------------------------------
void ParserXBase::DumpRPN() const { m_rpn.AsciiDump(); }

//---------------------------------------------------------------------------
void ParserXBase::CreateRPN() const
{
    if (!m_pTokenReader->GetExpr().length())
        Error(ecUNEXPECTED_EOF, 0);

    // The Stacks take the ownership over the tokens
    Stack<ptr_tok_type> stOpt;
    Stack<int> stArgCount;
    ptr_tok_type pTok, pTokPrev;
    int nCommaPos = -1;

    ReInit();

    for (;;)
    {
        pTokPrev = pTok;
        pTok = m_pTokenReader->ReadNextToken();

        ECmdCode eCmd = pTok->GetCode();
        switch (eCmd)
        {
        case cmVAL:
        case cmIDX_LAST:
            m_nPos++;
            m_rpn.Add(pTok);
            break;

        case cmSBC:
        case cmIC:
        {
            ECmdCode eStarter = (ECmdCode)((int)eCmd - 1);
            MUP_VERIFY(eStarter == cmSBO || eStarter == cmIO);

            // The argument count for parameterless functions is zero
            // by default an opening bracket sets parameter count to 1
            // in preparation of arguments to come. If the last token
            // was an opening bracket we know better...
            if (pTokPrev.Get() != nullptr && pTokPrev->GetCode() == eStarter)
                --stArgCount.top();

            ApplyRemainingOprt(stOpt);

            // if opt is "]" and opta is "[" the bracket content has been evaluated.
            // Now check whether there is an index operator on the stack.
            if (stOpt.size() && stOpt.top()->GetCode() == eStarter)
            {
                //
                // Find out how many dimensions were used in the index operator.
                //
                int iArgc = stArgCount.pop();
                stOpt.pop(); // Take opening bracket from stack

                ICallback *pOprtIndex = pTok->AsICallback();
                MUP_VERIFY(pOprtIndex != nullptr);

                // The indexed value is the first argument of the index operator
                pOprtIndex->SetNumArgsPresent((eCmd == cmIC) ? iArgc + 1 : iArgc);
                m_rpn.Add(pOprtIndex);

                // If this is an index operator there must be something else in the register (the variable to index)
                MUP_VERIFY(eCmd != cmIC || m_nPos >= (int)iArgc + 1);

                // Reduce the index into the value registers accordingly
                m_nPos -= iArgc;

                if (eCmd == cmSBC)
                {
                    ++m_nPos;
                }
            } // if opening index bracket is on top of operator stack
        }
        break;

        case cmBC:
        {
            // The argument count for parameterless functions is zero
            // by default an opening bracket sets parameter count to 1
            // in preparation of arguments to come. If the last token
            // was an opening bracket we know better...
            if (pTokPrev.Get() != nullptr && pTokPrev->GetCode() == cmBO)
                --stArgCount.top();

            ApplyRemainingOprt(stOpt);

            // if opt is ")" and opta is "(" the bracket content has been evaluated.
            // Now its time to check if there is either a function or a sign pending.
            // - Neither the opening nor the closing bracket will be pushed back to
            //   the operator stack
            // - Check if a function is standing in front of the opening bracket,
            //   if so evaluate it afterwards to apply an infix operator.
            if (stOpt.size() && stOpt.top()->GetCode() == cmBO)
            {
                //
                // Here is the stuff to evaluate a function token
                //
                int iArgc = stArgCount.pop();

                stOpt.pop(); // Take opening bracket from stack
                if (stOpt.empty() || (stOpt.top()->GetCode() != cmFUNC && stOpt.top()->GetCode() != cmOPRT_INFIX))
                {
                    if (iArgc > 1)
                        Error(ecUNEXPECTED_COMMA, nCommaPos);

                    break;
                }

                ICallback *pFun = stOpt.top()->AsICallback();

                if (pFun->GetArgc() != -1 && iArgc > pFun->GetArgc())
                    Error(ecTOO_MANY_PARAMS, pTok->GetExprPos(), pFun);

                if (iArgc < pFun->GetArgc())
                    Error(ecTOO_FEW_PARAMS, pTok->GetExprPos(), pFun);

                // Apply function, if present
                if (stOpt.size() && stOpt.top()->GetCode() != cmOPRT_INFIX && stOpt.top()->GetCode() != cmOPRT_BIN)
                {
                    ApplyFunc(stOpt, iArgc);
                }
            }
        }
        break;

        case cmELSE:
            ApplyRemainingOprt(stOpt);
            m_rpn.Add(pTok);
            stOpt.push(pTok);
            break;

        case cmNEWLINE:
            ApplyRemainingOprt(stOpt);
            m_rpn.AddNewline(pTok, m_nPos);
            stOpt.clear();
            m_nPos = 0;
            break;

        case cmARG_SEP:
            nCommaPos = m_pTokenReader->GetPos() - 1;
            if (stArgCount.empty())
                Error(ecUNEXPECTED_COMMA, nCommaPos);

            ++stArgCount.top();

            ApplyRemainingOprt(stOpt);
            break;

        case cmEOE:
            ApplyRemainingOprt(stOpt);
            m_rpn.Finalize();
            break;

        case cmIF:
        case cmOPRT_BIN:
        case cmSHORTCUT_BEGIN:
        {
            bool bIsStep = false;
            while (stOpt.size() && stOpt.top()->GetCode() != cmBO && stOpt.top()->GetCode() != cmIO &&
                   stOpt.top()->GetCode() != cmSBO && stOpt.top()->GetCode() != cmELSE &&
                   stOpt.top()->GetCode() != cmIF)
            {
                IToken *pOprt1 = stOpt.top().Get();
                IToken *pOprt2 = pTok.Get();
                MUP_VERIFY(pOprt1 != nullptr && pOprt2 != nullptr);
                MUP_VERIFY(pOprt1->AsIPrecedence() && pOprt2->AsIPrecedence());

                // "a:s:b" is a single operator with three arguments
                OprtColon *pColon = dynamic_cast<OprtColon *>(pOprt1);
                if (pColon != nullptr && dynamic_cast<OprtColon *>(pOprt2) != nullptr)
                {
                    if (!pColon->AddStep())
                        Error(ecMISPLACED_COLON, pTok->GetExprPos(), pOprt2);

                    bIsStep = true;
                    break;
                }

                int nPrec1 = pOprt1->AsIPrecedence()->GetPri(), nPrec2 = pOprt2->AsIPrecedence()->GetPri();

                if (pOprt1->GetCode() == pOprt2->GetCode())
                {
                    // Deal with operator associativity
                    EOprtAsct eOprtAsct = pOprt1->AsIPrecedence()->GetAssociativity();
                    if ((eOprtAsct == oaRIGHT && (nPrec1 <= nPrec2)) || (eOprtAsct == oaLEFT && (nPrec1 < nPrec2)))
                    {
                        break;
                    }
                }
                else if (nPrec1 < nPrec2)
                {
                    break;
                }

                if (pOprt1->GetCode() == cmSHORTCUT_END)
                {
                    ApplyOprtShortcut(stOpt);
                    break;
                }
                // apply the operator now
                // (binary operators are identic to functions with two arguments)
                ApplyFunc(stOpt, 2);
            } // while ( ... )

            if (pTok->GetCode() == cmIF || pTok->GetCode() == cmSHORTCUT_BEGIN)
                m_rpn.Add(pTok);

            if (pTok->GetCode() == cmSHORTCUT_BEGIN)
            {
                if (pTok->AsIPrecedence()->GetPri() == prLOGIC_OR)
                {
                    stOpt.push(ptr_tok_type(new OprtShortcutLogicOrEnd));
                }
                else
                {
                    stOpt.push(ptr_tok_type(new OprtShortcutLogicAndEnd));
                }
            }
            else if (!bIsStep)
            {
                stOpt.push(pTok);
            }

            // A(1,2)=3: the index operator must provide the location of the elements
            if (pTok->GetCode() == cmOPRT_BIN && pTok->AsIPrecedence()->GetPri() == prASSIGN && m_rpn.GetSize() > 0)
            {
                if (OprtIndex *pIndex = dynamic_cast<OprtIndex *>(m_rpn.GetData().back().Get()))
                    pIndex->SetAssignTarget();
            }
        }
        break;

        //
        //  Postfix Operators
        //
        case cmOPRT_POSTFIX:
            MUP_VERIFY(m_nPos);
            m_rpn.Add(pTok);
            break;

        case cmIO:
            m_rpn.Add(pTok); // marks the position of the indexed value
            stOpt.push(pTok);
            stArgCount.push(1);
            break;

        case cmSBO:
        case cmBO:
            stOpt.push(pTok);
            stArgCount.push(1);
            break;

            //
            // Functions
            //
        case cmOPRT_INFIX:
        case cmFUNC:
        {
            ICallback *pFunc = pTok->AsICallback();
            MUP_VERIFY(pFunc != nullptr);
            stOpt.push(pTok);
        }
        break;

        default: Error(ecINTERNAL_ERROR);
        } // switch Code

        if (ParserXBase::s_bDumpStack)
        {
            StackDump(stOpt);
        }

        if (pTok->GetCode() == cmEOE)
            break;
    } // for (all tokens)

    if (ParserXBase::s_bDumpRPN)
    {
        m_rpn.AsciiDump();
    }

    if (m_nPos > 1)
    {
        Error(ecUNEXPECTED_COMMA, -1);
    }
}

//---------------------------------------------------------------------------
/** \brief One of the two main parse functions.
      \sa ParseCmdCode(), ParseValue()

      Parse expression from input string. Perform syntax checking and create bytecode.
      After parsing the string and creating the bytecode the function pointer
      #m_pParseFormula will be changed to the second parse routine the uses bytecode instead of string parsing.
      */
const IValue &ParserXBase::ParseFromString() const
{
    CreateRPN();
    if (m_options.optimize)
        m_rpn.FoldConstants(m_options.dialect);

    // Switch to RPN
    m_vStackBuffer.assign(m_rpn.GetRequiredStackSize(), ptr_val_type());
    for (std::size_t i = 0; i < m_vStackBuffer.size(); ++i)
    {
        Value *pValue = new Value;
        pValue->BindToCache(&m_cache);
        m_vStackBuffer[i].Reset(pValue);
    }

    for (const ptr_tok_type &tok : m_rpn.GetData())
    {
        if (ICallback *pFun = tok->AsICallback())
            pFun->BindToCache(&m_cache);
    }

    m_pParserEngine = &ParserXBase::ParseFromRPN;

    // The result of an expression consisting of a single variable is the variable itself
    // and the types of intermediate results are only checked by the general engine.
    const Dialect &dialect = m_options.dialect;
    if (m_options.optimize && (dialect.numericBool || dialect.IsTypeAllowed('b')) &&
        m_real.Compile(m_rpn, m_options.jit.get(), dialect.numericBool) && m_rpn.GetSize() > 1)
        m_pParserEngine = &ParserXBase::EvalReal;

    return (this->*m_pParserEngine)();
}

//---------------------------------------------------------------------------
const IValue &ParserXBase::ParseFromRPN() const
{
    ptr_val_type *pStack = &m_vStackBuffer[0];
    if (m_rpn.GetSize() == 0)
    {
        // Happens if the string is empty or contains only spaces
        ErrorContext err;
        err.Expr = m_pTokenReader->GetExpr();
        err.Errc = ecUNEXPECTED_EOF;
        err.Pos = 0;
        throw ParserError(err);
    }

    const ptr_tok_type *pRPN = &(m_rpn.GetData()[0]);
    const bool bNumericBool = m_options.dialect.numericBool;

    int sidx = -1;
    m_vIndexedValues.clear();
    std::size_t lenRPN = m_rpn.GetSize();
    for (std::size_t i = 0; i < lenRPN; ++i)
    {
        IToken *pTok = pRPN[i].Get();
        ECmdCode eCode = pTok->GetCode();

        switch (eCode)
        {
        case cmNEWLINE: sidx = -1; continue;

        case cmVAL:
        {
            IValue *pVal = static_cast<IValue *>(pTok);

            sidx++;
            MUP_VERIFY(sidx < (int)m_vStackBuffer.size());
            if (pVal->IsVariable())
            {
                CheckType(pVal->GetType(), pTok->GetExprPos());
                pStack[sidx].Reset(pVal);
            }
            else
            {
                ptr_val_type &val = pStack[sidx];
                if (val->IsVariable())
                    val.Reset(m_cache.CreateFromCache());

                // Neither the slot nor the constant is a variable, both are of type Value
                if (pVal->GetType() != 'v')
                    static_cast<Value &>(*val) = static_cast<const Value &>(*pVal);
                else
                    *val = *pVal;
            }
        }
            continue;

        case cmIO: m_vIndexedValues.push_back(sidx); continue;

        case cmIDX_LAST:
        {
            sidx++;
            MUP_VERIFY(sidx < (int)m_vStackBuffer.size() && !m_vIndexedValues.empty());
            ptr_val_type &val = pStack[sidx];
            if (val->IsVariable())
                val.Reset(m_cache.CreateFromCache());

            *val = (float_type) static_cast<TokenIndexLast *>(pTok)->GetLast(*pStack[m_vIndexedValues.back()],
                                                                             m_options.dialect.indexBase);
        }
            continue;

        case cmIC:
        {
            m_vIndexedValues.pop_back();
            ICallback *pIdxOprt = static_cast<ICallback *>(pTok);
            int nArgs = pIdxOprt->GetArgsPresent();
            sidx -= nArgs - 1;
            MUP_VERIFY(sidx >= 0);
            if (bNumericBool)
                pIdxOprt->EvalNumericBool(&pStack[sidx], nArgs, 1);
            else
                pIdxOprt->Eval(&pStack[sidx], nArgs, 1);
        }
            continue;

        case cmSBC:
        case cmOPRT_POSTFIX:
        case cmFUNC:
        case cmOPRT_BIN:
        case cmOPRT_INFIX:
        {
            ICallback *pFun = static_cast<ICallback *>(pTok);
            int nArgs = pFun->GetArgsPresent();
            sidx -= nArgs - 1;

            // most likely cause: Comma in if-then-else sum(false?1,0,0:3)
            if (sidx < 0)
            {
                ErrorContext err;
                err.Expr = m_pTokenReader->GetExpr();
                err.Errc = ecUNEXPECTED_COMMA;
                err.Pos = m_pTokenReader->GetPos();
                throw ParserError(err);
            }

            try
            {
                if (bNumericBool)
                    pFun->EvalNumericBool(&pStack[sidx], nArgs, pFun->GetRetsPresent());
                else
                    pFun->Eval(&pStack[sidx], nArgs, pFun->GetRetsPresent());
            }
            catch (ParserError &exc)
            {
                // These error codes are more specific than ecEVAL but lack the position
                if (exc.GetCode() == ecTOO_FEW_PARAMS || exc.GetCode() == ecDOMAIN_ERROR ||
                    exc.GetCode() == ecEMPTY_MATRIX || exc.GetCode() == ecSINGULAR_MATRIX ||
                    exc.GetCode() == ecOVERFLOW || exc.GetCode() == ecINVALID_NUMBER_OF_PARAMETERS ||
                    exc.GetCode() == ecASSIGNMENT_TO_VALUE)
                {
                    exc.GetContext().Pos = pFun->GetExprPos();
                    throw;
                }
                else
                {
                    ErrorContext err;
                    err.Expr = m_pTokenReader->GetExpr();
                    err.Ident = pFun->GetIdent();
                    err.Errc = ecEVAL;
                    err.Pos = pFun->GetExprPos();
                    exc.SetMessages(m_options.messages);
                    err.Hint = exc.GetMsg();
                    throw ParserError(err);
                }
            }
            catch (MatrixError & /*exc*/)
            {
                ErrorContext err;
                err.Expr = m_pTokenReader->GetExpr();
                err.Ident = pFun->GetIdent();
                err.Errc = ecMATRIX_DIMENSION_MISMATCH;
                err.Pos = pFun->GetExprPos();
                throw ParserError(err);
            }

            for (int n = 0; n < pFun->GetRetsPresent(); ++n)
                CheckType(pStack[sidx + n]->GetType(), pFun->GetExprPos());
        }
            continue;

        case cmIF:
            MUP_VERIFY(sidx >= 0);
            if (!IsTrue(*pStack[sidx--]))
                i += static_cast<TokenIfThenElse *>(pTok)->GetOffset();
            continue;

        case cmELSE: i += static_cast<TokenIfThenElse *>(pTok)->GetOffset(); continue;

        case cmENDIF: continue;

        case cmSHORTCUT_BEGIN:
            if (pTok->AsIPrecedence()->GetPri() == prLOGIC_OR)
            {
                // occur short circuit feature
                if (IsTrue(*pStack[sidx]))
                {
                    if (bNumericBool)
                        SetNumber(pStack[sidx], 1);
                    i += static_cast<IOprtBinShortcut *>(pTok)->GetOffset();
                }
                else
                {
                    // pop stack ,becuase this value had used
                    --sidx;
                }
            }
            else // logic and
            {
                // occur short circuit feature
                if (!IsTrue(*pStack[sidx]))
                {
                    if (bNumericBool)
                        SetNumber(pStack[sidx], 0);
                    i += static_cast<IOprtBinShortcut *>(pTok)->GetOffset();
                }
                else
                {
                    // pop stack ,becuase this value had used
                    --sidx;
                }
            }
            continue;

        case cmSHORTCUT_END:
        {
            const bool bTrue = IsTrue(*pStack[sidx]); // the second operand must be boolean too
            if (bNumericBool)
                SetNumber(pStack[sidx], bTrue);
        }
            continue;

        default: Error(ecINTERNAL_ERROR);
        } // switch token
    } // for all RPN tokens

    if (bNumericBool && pStack[0]->GetType() == 'b' && !pStack[0]->IsVariable())
        SetNumber(pStack[0], pStack[0]->GetFloat());

    return *pStack[0];
}

//---------------------------------------------------------------------------
/** \brief Evaluate a condition. */
bool ParserXBase::IsTrue(const IValue &val) const
{
    if (m_options.dialect.numericBool && val.IsNonComplexScalar())
        return val.GetFloat() != 0;

    return val.GetBool();
}

//---------------------------------------------------------------------------
/** \brief Throw an error if the dialect does not support a type. */
void ParserXBase::CheckType(char type, int nPos) const
{
    if (m_options.dialect.IsTypeAllowed(type))
        return;

    ErrorContext err(ecTYPE_NOT_SUPPORTED, nPos);
    err.Expr = m_pTokenReader->GetExpr();
    err.Type1 = type;
    ThrowError(err);
}

//---------------------------------------------------------------------------
/** \brief Replace a value on the stack. A variable located there is not changed. */
void ParserXBase::SetNumber(ptr_val_type &val, float_type num) const
{
    if (val->IsVariable())
        val.Reset(m_cache.CreateFromCache());

    *val = num;
}

//---------------------------------------------------------------------------
void ParserXBase::Error(EErrorCodes a_iErrc, int a_iPos, const IToken *a_pTok) const
{
    ErrorContext err;
    err.Errc = a_iErrc;
    err.Pos = a_iPos;
    err.Expr = m_pTokenReader->GetExpr();
    err.Ident = (a_pTok) ? a_pTok->GetIdent() : "";
    ThrowError(err);
}

//---------------------------------------------------------------------------
/** \brief Throw an error with a message in the language of this parser. */
void ParserXBase::ThrowError(const ErrorContext &err) const
{
    ParserError exc(err);
    exc.SetMessages(m_options.messages);
    throw exc;
}

//------------------------------------------------------------------------------
/** \brief Clear all user defined variables.
      \throw nothrow

      Resets the parser to string parsing mode by calling #ReInit.
      */
void ParserXBase::ClearVar()
{
    m_varDef.clear();
    m_valDynVarShadow.clear();
    ReInit();
}

//------------------------------------------------------------------------------
/** \brief Clear the expression.
      \throw nothrow

      Clear the expression and existing bytecode.
      */
void ParserXBase::ClearExpr()
{
    m_pTokenReader->SetExpr("");
    ReInit();
}

//------------------------------------------------------------------------------
/** \brief Clear all function definitions.
      \throw nothrow
      */
void ParserXBase::ClearFun()
{
    m_FunDef.clear();
    ReInit();
}

//------------------------------------------------------------------------------
/** \brief Clear all user defined constants.
      \throw nothrow

      Both numeric and string constants will be removed from the internal storage.
      */
void ParserXBase::ClearConst()
{
    m_valDef.clear();
    ReInit();
}

//------------------------------------------------------------------------------
/** \brief Clear all user defined postfix operators.
      \throw nothrow
      */
void ParserXBase::ClearPostfixOprt()
{
    m_PostOprtDef.clear();
    ReInit();
}

//------------------------------------------------------------------------------
/** \brief Clear all user defined binary operators.
      \throw nothrow
      */
void ParserXBase::ClearOprt()
{
    m_OprtDef.clear();
    m_OprtShortcutDef.clear();
    ReInit();
}

//------------------------------------------------------------------------------
/** \brief Clear the user defined Prefix operators.
      \throw nothrow
      */
void ParserXBase::ClearInfixOprt()
{
    m_InfixOprtDef.clear();
    ReInit();
}

//---------------------------------------------------------------------------
/** \brief Enable the dumping of bytecode amd stack content on the console.
      \param bDumpCmd Flag to enable dumping of the current bytecode to the console.
      \param bDumpStack Flag to enable dumping of the stack content is written to the console.

      This function is for debug purposes only!
      */
void ParserXBase::EnableDebugDump(bool bDumpRPN, bool bDumpStack)
{
    ParserXBase::s_bDumpRPN = bDumpRPN;
    ParserXBase::s_bDumpStack = bDumpStack;
}

//------------------------------------------------------------------------------
/** \brief Dump stack content.

      This function is used for debugging only.
      */
void ParserXBase::StackDump(const Stack<ptr_tok_type> &a_stOprt) const
{
    using std::cout;
    Stack<ptr_tok_type> stOprt(a_stOprt);

    std::string sInfo = "StackDump>  ";
    console() << sInfo;

    if (stOprt.empty())
        console() << "\n" << sInfo << "Operator stack is empty.\n";
    else
        console() << "\n" << sInfo << "Operator stack:\n";

    while (!stOprt.empty())
    {
        ptr_tok_type tok = stOprt.pop();
        console() << sInfo << " " << g_sCmdCode[(int)tok->GetCode()] << " \"" << tok->GetIdent() << "\" \n";
    }

    console() << endl;
}
} // namespace mup
