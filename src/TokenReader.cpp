/** \file
    \brief Implementation of the token reader used to break the expression string up
    into tokens.

    <pre>
                __________                                 ____  ___
     _____  __ _\______   \_____ _______  ______ __________\   \/  /
    /     \|  |  \     ___/\__  \\_  __ \/  ___// __ \_  __ \     /
    |  Y Y  \  |  /    |     / __ \|  | \/\___ \\  ___/|  | \/     \
    |__|_|  /____/|____|    (____  /__|  /____  >\___  >__| /___/\  \
          \/                     \/           \/     \/           \_/
    Copyright (C) 2026 Ingo Berg, et al.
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

#include "muparserx/TokenReader.h"

#include <cassert>
#include <cctype>
#include <cstring>
#include <algorithm>
#include <limits>

#include "muparserx/ParserBase.h"
#include "muparserx/IValReader.h"
#include "muparserx/IfThenElse.h"
#include "muparserx/ScriptTokens.h"
#include "muparserx/OprtIndex.h"
#include "muparserx/OprtMatrix.h"
#include "muparserx/OprtBinAssign.h"

namespace mup
{

const char *TokenReader::c_ReservedName = "end";

//---------------------------------------------------------------------------
/** \brief Copy constructor.
    \sa Assign
    \throw nothrow
    */
TokenReader::TokenReader(const TokenReader &a_Reader) { Assign(a_Reader); }

//---------------------------------------------------------------------------
/** \brief Assignement operator.
    \param a_Reader Object to copy to this token reader.
    \throw nothrow

    Self assignement will be suppressed otherwise #Assign is called.
    */
TokenReader &TokenReader::operator=(const TokenReader &a_Reader)
{
    if (&a_Reader != this)
        Assign(a_Reader);

    return *this;
}

//---------------------------------------------------------------------------
/** \brief Assign state of a token reader to this token reader.
    \param a_Reader Object from which the state should be copied.
    \throw nothrow
    */
void TokenReader::Assign(const TokenReader &obj)
{
    m_pParser = obj.m_pParser;
    m_sExpr = obj.m_sExpr;
    m_nPos = obj.m_nPos;
    m_bSpaceBefore = obj.m_bSpaceBefore;
    m_vBrackets = obj.m_vBrackets;
    m_nNumIfElse = obj.m_nNumIfElse;
    m_bHasIfElse = obj.m_bHasIfElse;
    m_nSynFlags = obj.m_nSynFlags;
    m_UsedVar = obj.m_UsedVar;
    m_pVarDef = obj.m_pVarDef;
    m_pPostOprtDef = obj.m_pPostOprtDef;
    m_pInfixOprtDef = obj.m_pInfixOprtDef;
    m_pOprtDef = obj.m_pOprtDef;
    m_pOprtShortcutDef = obj.m_pOprtShortcutDef;
    m_pFunDef = obj.m_pFunDef;
    m_pConstDef = obj.m_pConstDef;
    m_pDynVarShadowValues = obj.m_pDynVarShadowValues;
    m_vTokens = obj.m_vTokens;

    // Reader klassen klonen
    DeleteValReader();
    std::size_t i, iSize = obj.m_vValueReader.size();
    for (i = 0; i < iSize; ++i)
    {
        m_vValueReader.push_back(obj.m_vValueReader[i]->Clone(this));
    }
}

//---------------------------------------------------------------------------
/** \brief Constructor.

    Create a Token reader and bind it to a parser object.

    \pre [assert] a_pParser may not be nullptr
    \post #m_pParser==a_pParser
    \param a_pParent Parent parser object of the token reader.
    */
TokenReader::TokenReader(ParserXBase *a_pParent)
    : m_pParser(a_pParent)
    , m_sExpr()
    , m_nPos(0)
    , m_bSpaceBefore(false)
    , m_nNumIfElse(0)
    , m_bHasIfElse(false)
    , m_nSynFlags(0)
    , m_vBrackets()
    , m_vTokens()
    , m_eLastTokCode(cmUNKNOWN)
    , m_pFunDef(nullptr)
    , m_pOprtDef(nullptr)
    , m_pOprtShortcutDef(nullptr)
    , m_pInfixOprtDef(nullptr)
    , m_pPostOprtDef(nullptr)
    , m_pConstDef(nullptr)
    , m_pDynVarShadowValues(nullptr)
    , m_pVarDef(nullptr)
    , m_vValueReader()
    , m_UsedVar()
    , m_fZero(0)
{
    assert(m_pParser);
    SetParent(m_pParser);
}

//---------------------------------------------------------------------------
/** \brief Destructor (trivial).

    \throw nothrow
    */
TokenReader::~TokenReader() { DeleteValReader(); }

//---------------------------------------------------------------------------
void TokenReader::DeleteValReader()
{
    int iSize = (int)m_vValueReader.size();
    for (int i = 0; i < iSize; ++i)
        delete m_vValueReader[i];

    m_vValueReader.clear();
}

//---------------------------------------------------------------------------
/** \brief Create instance of a ParserTokenReader identical with this
          and return its pointer.

          This is a factory method the calling function must take care of the object destruction.

          \return A new ParserTokenReader object.
          \throw nothrow
          */
TokenReader *TokenReader::Clone(ParserXBase *a_pParent) const
{
    std::unique_ptr<TokenReader> ptr(new TokenReader(*this));
    ptr->SetParent(a_pParent);
    return ptr.release();
}

//---------------------------------------------------------------------------
void TokenReader::AddValueReader(IValueReader *a_pReader)
{
    a_pReader->SetParent(this);
    m_vValueReader.push_back(a_pReader);
}

//---------------------------------------------------------------------------
void TokenReader::AddSynFlags(int flag) { m_nSynFlags |= flag; }

//---------------------------------------------------------------------------
bool TokenReader::IsNameChar(char c) const { return c != '\0' && std::strchr(m_pParser->ValidNameChars(), c); }

//---------------------------------------------------------------------------
const TokenReader::token_buf_type &TokenReader::GetTokens() const { return m_vTokens; }

//---------------------------------------------------------------------------
/** \brief Return the current position of the token reader in the formula string.

    \return #m_nPos
    \throw nothrow
    */
int TokenReader::GetPos() const { return m_nPos; }

//---------------------------------------------------------------------------
/** \brief Return a reference to the formula.

    \return #m_sExpr
    \throw nothrow
    */
const std::string &TokenReader::GetExpr() const { return m_sExpr; }

//---------------------------------------------------------------------------
/** \brief Return a map containing the used variables only. */
const var_maptype &TokenReader::GetUsedVar() const { return m_UsedVar; }

//---------------------------------------------------------------------------
/** \brief Initialize the token Reader.

    Sets the expression position index to zero and set Syntax flags to
    default for initial parsing.
    */
void TokenReader::SetExpr(const std::string &a_sExpr)
{
    if (a_sExpr.find_first_not_of(' ') == std::string::npos)
        throw ParserError(ErrorContext(ecUNEXPECTED_EOF, 0));

    if (std::all_of(a_sExpr.begin(), a_sExpr.end(), [](unsigned char c) { return c <= 32 || c == 127; }))
        throw ParserError(ErrorContext(ecNOT_PRINTABLE));

    // Positions and bytecode indices are ints. A small power can expand to several nodes.
    const std::size_t limit = std::min<std::size_t>(m_pParser->GetOptions().maxExpressionLength,
                                                    (std::numeric_limits<int>::max)() / 4);
    if (a_sExpr.length() > limit)
    {
        ErrorContext err(ecEXPRESSION_TOO_LONG);
        err.Arg = static_cast<int>(limit);
        throw ParserError(err);
    }

    m_sExpr = a_sExpr;
    ReInit();
}

//---------------------------------------------------------------------------
/** \brief Reset the token reader to the start of the formula.
    \post #m_nPos==0, #m_nSynFlags = noOPT | noBC | noPOSTOP | noSTR
    \throw nothrow
    \sa ESynCodes

    The syntax flags will be reset to a value appropriate for the
    start of a formula.
    */
void TokenReader::ReInit()
{
    m_nPos = 0;
    m_bSpaceBefore = false;
    m_vBrackets.clear();
    m_nNumIfElse = 0;
    m_bHasIfElse = false;
    m_nSynFlags = sfSTART_OF_LINE;
    m_UsedVar.clear();
    m_eLastTokCode = cmUNKNOWN;
    m_vTokens.clear();
}

//---------------------------------------------------------------------------
const ptr_tok_type &TokenReader::Store(const ptr_tok_type &t, int token_pos)
{
    m_eLastTokCode = t->GetCode();
    t->SetExprPos(token_pos);

    // Tokens are clones of objects that may have been defined in another parser
    if (ICallback *pCallback = t->AsICallback())
        pCallback->SetParent(m_pParser);

    m_vTokens.push_back(t);
    return t;
}

//---------------------------------------------------------------------------
void TokenReader::SkipCommentsAndWhitespaces()
{
    bool bSkip = true;
    while (m_nPos < static_cast<int>(m_sExpr.length()) && bSkip)
    {
        switch (m_sExpr[m_nPos])
        {
            // skip comments
        case '#':
        {
            std::size_t i = m_sExpr.find_first_of('\n', m_nPos + 1);
            m_nPos = static_cast<int>((i != std::string::npos) ? i : m_sExpr.length());
        }
        break;

        // skip whitespaces
        case ' ': ++m_nPos; break;

        default: bSkip = false;
        } // switch
    } // while comment or whitespace
}

//---------------------------------------------------------------------------
/** \brief Read the next token from the string. */
ptr_tok_type TokenReader::ReadNextToken()
{
    assert(m_pParser);

    int token_pos = m_nPos;
    SkipCommentsAndWhitespaces();
    m_bSpaceBefore = m_nPos > token_pos;

    token_pos = m_nPos;
    ptr_tok_type pTok;

    // Check for end of expression
    if (IsEOF(pTok))
        return Store(pTok, token_pos);

    if (IsNewline(pTok))
        return Store(pTok, token_pos);

    if (IsMultiAssign(pTok))
        return Store(pTok, token_pos);

    if (IsElementSeparator(pTok))
        return Store(pTok, token_pos);

    if (!(m_nSynFlags & noOPT) && IsShortCutOprt(pTok))
        return Store(pTok, token_pos);

    if (!(m_nSynFlags & noOPT) && IsOprt(pTok))
        return Store(pTok, token_pos); // Check for user defined binary operator

    if (!(m_nSynFlags & noIFX) && IsInfixOpTok(pTok))
        return Store(pTok, token_pos); // Check for unary operators

    if (IsValTok(pTok))
        return Store(pTok, token_pos); // Check for values / constant tokens

    if (IsBuiltIn(pTok))
        return Store(pTok, token_pos); // Check built in operators / tokens

    if (IsIndexLast(pTok))
        return Store(pTok, token_pos);

    if (IsVarOrConstTok(pTok))
        return Store(pTok, token_pos); // Check for variable tokens

    if (IsFunTok(pTok))
        return Store(pTok, token_pos);

    if (!(m_nSynFlags & noPFX) && IsPostOpTok(pTok))
        return Store(pTok, token_pos); // Check for unary operators

    // 2.) We have found no token, maybe there is a token that we don't expect here.
    //     Again call the Identifier functions but this time only those we don't expect
    //     to find.
    if ((m_nSynFlags & noOPT) && IsOprt(pTok))
        return Store(pTok, token_pos); // Check for user defined binary operator

    if ((m_nSynFlags & noIFX) && IsInfixOpTok(pTok))
        return Store(pTok, token_pos); // Check for unary operators

    if ((m_nSynFlags & noPFX) && IsPostOpTok(pTok))
        return Store(pTok, token_pos); // Check for unary operators

    // Now we are in trouble because there is something completely unknown....

    // Check the string for an undefined variable token. This is done
    // only if a flag is set indicating to ignore undefined variables.
    // This is a way to conditionally avoid an error if undefined variables
    // occur. The GetExprVar function must supress the error for undefined
    // variables in order to collect all variable names including the
    // undefined ones.
    if ((m_pParser->m_bIsQueryingExprVar || m_pParser->m_options.autoCreateVar) && IsUndefVarTok(pTok))
        return Store(pTok, token_pos);

    // Check for unknown token
    //
    // !!! From this point on there is no exit without an exception possible...
    //
    std::string sTok;
    int iEnd = ExtractToken(m_pParser->ValidNameChars(), sTok, m_nPos);

    ErrorContext err;
    err.Errc = ecUNASSIGNABLE_TOKEN;
    err.Expr = m_sExpr;
    err.Pos = m_nPos;

    if (iEnd != m_nPos)
        err.Ident = sTok;
    else
        err.Ident = m_sExpr.substr(m_nPos);

    throw ParserError(err);
}

//---------------------------------------------------------------------------
void TokenReader::SetParent(ParserXBase *a_pParent)
{
    m_pParser = a_pParent;
    m_pFunDef = &a_pParent->m_FunDef;
    m_pOprtDef = &a_pParent->m_OprtDef;
    m_pOprtShortcutDef = &a_pParent->m_OprtShortcutDef;
    m_pInfixOprtDef = &a_pParent->m_InfixOprtDef;
    m_pPostOprtDef = &a_pParent->m_PostOprtDef;
    m_pVarDef = &a_pParent->m_varDef;
    m_pConstDef = &a_pParent->m_valDef;
    m_pDynVarShadowValues = &a_pParent->m_valDynVarShadow;
}

//---------------------------------------------------------------------------
/** \brief Extract all characters that belong to a certain charset.
    \param a_szCharSet [in] Const char array of the characters allowed in the token.
    \param a_strTok [out]  The string that consists entirely of characters listed in a_szCharSet.
    \param a_iPos [in] Position in the string from where to start reading.
    \return The Position of the first character not listed in a_szCharSet.
    \throw nothrow
    */
int TokenReader::ExtractToken(const char *a_szCharSet, std::string &a_sTok, int a_iPos) const
{
    int iEnd = (int)m_sExpr.find_first_not_of(a_szCharSet, a_iPos);

    if (iEnd == (int)std::string::npos)
        iEnd = (int)m_sExpr.length();

    if (iEnd != a_iPos)
        a_sTok.assign(m_sExpr.begin() + a_iPos, m_sExpr.begin() + iEnd);

    return iEnd;
}

//---------------------------------------------------------------------------
/** \brief Check if a built in operator or other token can be found.
*/
bool TokenReader::IsBuiltIn(ptr_tok_type &a_Tok)
{
    const char **pOprtDef = ParserXBase::c_DefaultOprt, *szFormula = m_sExpr.c_str();
    int i;

    if (szFormula[m_nPos] == '{' || szFormula[m_nPos] == '}')
        throw ParserError(ErrorContext(ecUNEXPECTED_CURLY_BRACKET, m_nPos, std::string(1, szFormula[m_nPos])));

    if (szFormula[m_nPos] == ';' && IsInLiteral() && !(m_nSynFlags & noCOMMA))
    {
        // Next row of a matrix literal. For the parser this is just another argument separator.
        m_vBrackets.back().rows.push_back(1);
        a_Tok = CreateSeparator(";");
        ++m_nPos;
        return true;
    }

    try
    {
        // Compare token with function and operator strings
        // check string for operator/function
        for (i = 0; pOprtDef[i]; i++)
        {
            std::size_t len(std::char_traits<char>::length(pOprtDef[i]));
            if (m_sExpr.compare(m_nPos, len, pOprtDef[i]) == 0)
            {
                switch ((ECmdCode)i)
                {
                case cmARG_SEP:
                    if (m_nSynFlags & noCOMMA)
                        throw ecUNEXPECTED_COMMA;

                    if (IsInLiteral())
                        ++m_vBrackets.back().rows.back();
                    else if (!m_vBrackets.empty() && m_vBrackets.back().code == cmIO)
                        m_vBrackets.back().whole.push_back(false);

                    a_Tok = CreateSeparator(pOprtDef[i]);
                    break;

                case cmELSE:
                    // A colon used in place of an index selects everything: A(:,1)
                    if (!m_vBrackets.empty() && m_vBrackets.back().code == cmIO &&
                        (m_eLastTokCode == cmIO || m_eLastTokCode == cmARG_SEP))
                    {
                        m_vBrackets.back().whole.back() = true;
                        m_nSynFlags = sfALLOW_NONE ^ (noBC | noSBC | noCOMMA);
                        a_Tok = ptr_tok_type(new Value((float_type)0));
                        a_Tok->SetIdent(pOprtDef[i]);
                        break;
                    }

                    if (m_nSynFlags & noELSE)
                        throw ecMISPLACED_COLON;

                    if (m_nNumIfElse == 0)
                    {
                        // This is a range. Next to a conditional operator it must be put in parentheses.
                        if (m_bHasIfElse)
                            throw ecMISPLACED_COLON;

                        m_nSynFlags = noBC | noIO | noSBC | noOPT | noCOMMA | noEND | noNEWLINE | noPFX | noIF | noELSE;
                        a_Tok = ptr_tok_type(new OprtColon());
                        break;
                    }

                    m_nNumIfElse--;
                    m_nSynFlags = noBC | noIO | noSBC | noPFX | noEND | noNEWLINE | noCOMMA | noOPT | noIF | noELSE;
                    a_Tok = ptr_tok_type(new TokenIfThenElse(cmELSE));
                    break;

                case cmIF:
                    if (m_nSynFlags & noIF)
                        throw ecUNEXPECTED_CONDITIONAL;

                    m_nNumIfElse++;
                    m_bHasIfElse = true;
                    m_nSynFlags = noBC | noIO | noPFX | noSBC | noEND | noNEWLINE | noCOMMA | noOPT | noIF | noELSE;
                    a_Tok = ptr_tok_type(new TokenIfThenElse(cmIF));
                    break;

                case cmBO:
                {
                    // An opening bracket following a value starts an index
                    bool bIndex = !(m_nSynFlags & noIO) && m_pParser->m_options.indexStyle == idxPARENTHESES;
                    if (!bIndex && (m_nSynFlags & noBO))
                        throw ecUNEXPECTED_PARENS;

                    if (m_eLastTokCode == cmFUNC)
                        CheckSpaceInLiteral(ecUNEXPECTED_PARENS);

                    m_nSynFlags = noOPT | noEND | noNEWLINE | noCOMMA | noPFX | noSBC | noIO | noIF | noELSE;
                    if (m_eLastTokCode != cmFUNC)
                        m_nSynFlags |= noBC;

                    ECmdCode eCode = bIndex ? cmIO : cmBO;
                    OpenBracket(eCode);
                    a_Tok = ptr_tok_type(new GenericToken(eCode, pOprtDef[i]));
                }
                break;

                case cmBC:
                {
                    if ((m_nSynFlags & noBC) || m_vBrackets.empty() || IsSquareBracket(m_vBrackets.back()))
                        throw ecUNEXPECTED_PARENS;

                    Bracket bracket = CloseBracket();
                    if (bracket.code == cmIO)
                        a_Tok = CreateIndex(bracket);
                    else
                        a_Tok = ptr_tok_type(new GenericToken((ECmdCode)i, pOprtDef[i]));

                    m_nSynFlags = noBO | noVAR | noVAL | noFUN | noIFX;
                }
                break;

                case cmSBO:
                {
                    bool bIndex = !(m_nSynFlags & noIO) && m_pParser->m_options.indexStyle == idxBRACKETS;
                    if (!bIndex && (m_nSynFlags & noVAL))
                        throw ecUNEXPECTED_SQR_BRACKET;

                    m_nSynFlags = noIO | noOPT | noPFX | noBC | noEND | noNEWLINE | noCOMMA | noIF | noELSE;
                    if (bIndex)
                        m_nSynFlags |= noSBC;

                    ECmdCode eCode = bIndex ? cmIO : cmSBO;
                    OpenBracket(eCode);
                    a_Tok = ptr_tok_type(new GenericToken(eCode, pOprtDef[i]));
                }
                break;

                case cmSBC:
                {
                    if ((m_nSynFlags & noSBC) || m_vBrackets.empty() || !IsSquareBracket(m_vBrackets.back()))
                        throw ecUNEXPECTED_SQR_BRACKET;

                    Bracket bracket = CloseBracket();
                    if (bracket.code == cmIO)
                        a_Tok = CreateIndex(bracket);
                    else
                        a_Tok = ptr_tok_type(
                            new OprtCreateArray((m_eLastTokCode == cmSBO) ? std::vector<int>() : bracket.rows));

                    m_nSynFlags = noBO | noVAR | noVAL | noFUN | noIFX;
                }
                break;

                default: // The operator is listed in c_DefaultOprt, but not here. This is a bad thing...
                    throw ecINTERNAL_ERROR;
                } // switch operator id

                m_nPos += (int)len;
                return true;
            } // if operator string found
        } // end of for all operator strings
    }
    catch (EErrorCodes e)
    {
        ErrorContext err;
        err.Errc = e;
        err.Expr = m_sExpr;
        err.Ident = pOprtDef[i];
        err.Pos = m_nPos;
        throw ParserError(err);
    }

    return false;
}

//---------------------------------------------------------------------------
/** \brief Check for the end of a statement, either a newline or a semicolon.
*/
bool TokenReader::IsNewline(ptr_tok_type &a_Tok)
{
    // not after:    binary operators, infix operators, argument separators
    // allowed after: values, variables, closing brackets, closing index
    bool bRet(false);
    try
    {
        if (m_sExpr[m_nPos] == '\n' || (m_sExpr[m_nPos] == ';' && !IsInLiteral()))
        {
            // Check if all brackets were closed
            if (m_nSynFlags & noNEWLINE)
                throw ecUNEXPECTED_NEWLINE;

            CheckBracketsClosed();

            if (m_nNumIfElse > 0)
                throw(ecMISSING_ELSE_CLAUSE);

            m_nPos++;
            m_nSynFlags = sfSTART_OF_LINE;
            m_bHasIfElse = false;
            a_Tok = ptr_tok_type(new TokenNewline());
            bRet = true;
        }
    }
    catch (EErrorCodes e)
    {
        ErrorContext err;
        err.Errc = e;
        err.Ident = "";
        err.Expr = m_sExpr;
        err.Pos = m_nPos;
        throw ParserError(err);
    }

    return bRet;
}

//---------------------------------------------------------------------------
/** \brief Check for End of expression
*/
bool TokenReader::IsEOF(ptr_tok_type &a_Tok)
{
    bool bRet(false);
    try
    {
        if (m_sExpr.length() && m_nPos >= (int)m_sExpr.length())
        {
            if (m_nSynFlags & noEND)
                throw ecUNEXPECTED_EOF;

            CheckBracketsClosed();

            if (m_nNumIfElse > 0)
                throw ecMISSING_ELSE_CLAUSE;

            m_nSynFlags = 0;
            a_Tok = ptr_tok_type(new GenericToken(cmEOE));
            bRet = true;
        }
    }
    catch (EErrorCodes e)
    {
        ErrorContext err;
        err.Errc = e;
        err.Ident = "";
        err.Expr = m_sExpr;
        err.Pos = m_nPos;
        throw ParserError(err);
    }

    return bRet;
}

//---------------------------------------------------------------------------
/** \brief Check if a string position contains a unary infix operator.
    \return true if a function token has been found false otherwise.
    */
bool TokenReader::IsInfixOpTok(ptr_tok_type &a_Tok)
{
    std::string sTok;
    int iEnd = ExtractToken(m_pParser->ValidInfixOprtChars(), sTok, m_nPos);

    if (iEnd == m_nPos)
        return false;

    try
    {
        // iteraterate over all infix operator strings
        // (in reverse order to find the longest match first, see IsPostOpTok)
        for (auto item = m_pInfixOprtDef->crbegin(); item != m_pInfixOprtDef->crend(); ++item)
        {
            if (!sTok.starts_with(item->first))
                continue;

            // "note" is a name and not the operator "not"
            const std::size_t end = m_nPos + item->first.length();
            if (end < m_sExpr.length() && IsNameChar(item->first.back()) && IsNameChar(m_sExpr[end]))
                continue;

            a_Tok = ptr_tok_type(item->second->Clone());
            m_nPos += (int)item->first.length();

            if (m_nSynFlags & noIFX)
                throw ecUNEXPECTED_OPERATOR;

            m_nSynFlags = noPFX | noIFX | noOPT | noBC | noSBC | noIO | noEND | noCOMMA | noNEWLINE | noIF | noELSE;
            return true;
        }

        return false;
    }
    catch (EErrorCodes e)
    {
        ErrorContext err;
        err.Errc = e;
        err.Pos = m_nPos;
        err.Ident = a_Tok->GetIdent();
        err.Expr = m_sExpr;
        throw ParserError(err);
    }
}

//---------------------------------------------------------------------------
/** \brief Check expression for function tokens. */
bool TokenReader::IsFunTok(ptr_tok_type &a_Tok)
{
    if (m_pFunDef->size() == 0)
        return false;

    std::string sTok;
    int iEnd = ExtractToken(m_pParser->ValidNameChars(), sTok, m_nPos);
    if (iEnd == m_nPos)
        return false;

    try
    {
        fun_maptype::iterator item = m_pFunDef->find(sTok);
        if (item == m_pFunDef->end())
            return false;

        m_nPos = (int)iEnd;
        a_Tok = ptr_tok_type(item->second->Clone());
        a_Tok->Compile("xxx");

        if (m_nSynFlags & noFUN)
            throw ecUNEXPECTED_FUN;

        m_nSynFlags = sfALLOW_NONE ^ noBO;
        return true;
    }
    catch (EErrorCodes e)
    {
        ErrorContext err;
        err.Errc = e;
        err.Pos = m_nPos - (int)a_Tok->GetIdent().length();
        err.Ident = a_Tok->GetIdent();
        err.Expr = m_sExpr;
        throw ParserError(err);
    }
}

//---------------------------------------------------------------------------
/** \brief Check if a string position contains a unary post value operator. */
bool TokenReader::IsPostOpTok(ptr_tok_type &a_Tok)
{
    if (m_nSynFlags & noPFX)
    {
        // "n" is a variable in "sin(n)", even if there is a postfix operator "n"
        return false;
    }

    // Tricky problem with equations like "3m+5":
    //     m is a postfix operator, + is a valid sign for postfix operators and
    //     for binary operators parser detects "m+" as operator string and
    //     finds no matching postfix operator.
    //
    // This is a special case so this routine slightly differs from the other
    // token readers.

    // Test if there could be a postfix operator
    std::string sTok;
    int iEnd = ExtractToken(m_pParser->ValidOprtChars(), sTok, m_nPos);
    if (iEnd == m_nPos)
        return false;

    try
    {
        // A string sorts after its proper prefixes, so reverse iteration
        // finds the longest matching postfix first (e.g. "mm" before "m").
        for (auto item = m_pPostOprtDef->crbegin(); item != m_pPostOprtDef->crend(); ++item)
        {
            if (!sTok.starts_with(item->first))
                continue;

            a_Tok = ptr_tok_type(item->second->Clone());
            m_nPos += (int)item->first.length();

            if (m_nSynFlags & noPFX)
                throw ecUNEXPECTED_OPERATOR;

            CheckSpaceInLiteral(ecUNEXPECTED_OPERATOR);

            m_nSynFlags = noVAL | noVAR | noFUN | noBO | noPFX /*| noIO*/ | noIF;
            return true;
        }

        return false;
    }
    catch (EErrorCodes e)
    {
        ErrorContext err;
        err.Errc = e;
        err.Pos = m_nPos - (int)a_Tok->GetIdent().length();
        err.Ident = a_Tok->GetIdent();
        err.Expr = m_sExpr;
        throw ParserError(err);
    }
}

//---------------------------------------------------------------------------
/** \brief Check if a string position contains a binary operator. */
bool TokenReader::IsOprt(ptr_tok_type &a_Tok)
{
    std::string sTok;
    int iEnd = ExtractToken(m_pParser->ValidOprtChars(), sTok, m_nPos);
    if (iEnd == m_nPos)
        return false;

    oprt_bin_maptype::reverse_iterator item;
    try
    {
        // Note:
        // All tokens in oprt_bin_maptype are have been sorted by their length
        // Long operators must come first! Otherwise short names (like: "add") that
        // are part of long token names (like: "add123") will be found instead
        // of the long ones.
        // Length sorting is done with ascending length so we use a reverse iterator here.
        for (item = m_pOprtDef->rbegin(); item != m_pOprtDef->rend(); ++item)
        {
            if (!sTok.starts_with(item->first))
                continue;

            // operator found, check if we expect one...
            if (m_nSynFlags & noOPT)
            {
                // An operator was found but is not expected to occur at
                // this position of the formula, maybe it is an infix
                // operator, not a binary operator. Both operator types
                // can use the same characters in their identifiers.
                if (IsInfixOpTok(a_Tok))
                    return true;

                // nope, it's no infix operator and we dont expect
                // an operator
                throw ecUNEXPECTED_OPERATOR;
            }
            else
            {
                a_Tok = ptr_tok_type(item->second->Clone());

                m_nPos += (int)a_Tok->GetIdent().length();
                m_nSynFlags = noBC | noIO | noSBC | noOPT | noCOMMA | noEND | noNEWLINE | noPFX | noIF | noELSE;
                return true;
            }
        }

        return false;
    }
    catch (EErrorCodes e)
    {
        ErrorContext err;
        err.Errc = e;
        err.Pos = m_nPos; // - (int)item->first.length();
        err.Ident = item->first;
        err.Expr = m_sExpr;
        throw ParserError(err);
    }
}

//---------------------------------------------------------------------------
/** \brief Check if a string position contains a binary operator with short cut evaluation. */
bool TokenReader::IsShortCutOprt(ptr_tok_type &a_Tok)
{
    std::string sTok;
    int iEnd = ExtractToken(m_pParser->ValidOprtChars(), sTok, m_nPos);
    if (iEnd == m_nPos)
        return false;

    oprt_bin_shortcut_maptype::reverse_iterator item;
    try
    {
        // Note:
        // All tokens in oprt_bin_maptype are have been sorted by their length
        // Long operators must come first! Otherwise short names (like: "add") that
        // are part of long token names (like: "add123") will be found instead
        // of the long ones.
        // Length sorting is done with ascending length so we use a reverse iterator here.
        for (item = m_pOprtShortcutDef->rbegin(); item != m_pOprtShortcutDef->rend(); ++item)
        {
            if (!sTok.starts_with(item->first))
                continue;

            // operator found, check if we expect one...
            a_Tok = ptr_tok_type(item->second->Clone());

            m_nPos += (int)a_Tok->GetIdent().length();
            m_nSynFlags = noBC | noIO | noSBC | noOPT | noCOMMA | noEND | noNEWLINE | noPFX | noIF | noELSE;
            return true;
        }

        return false;
    }
    catch (EErrorCodes e)
    {
        ErrorContext err;
        err.Errc = e;
        err.Pos = m_nPos; // - (int)item->first.length();
        err.Ident = item->first;
        err.Expr = m_sExpr;
        throw ParserError(err);
    }
}

//---------------------------------------------------------------------------
/** \brief Check whether the token at a given position is a value token.

  Value tokens are either values or constants.

  \param a_Tok [out] If a value token is found it will be placed here.
  \return true if a value token has been found.
  */
bool TokenReader::IsValTok(ptr_tok_type &a_Tok)
{
    if (m_vValueReader.size() == 0)
        return false;

    std::string sTok;

    try
    {
        // call the value recognition functions provided by the user
        // Call user defined value recognition functions
        int iSize = (int)m_vValueReader.size();
        Value val;
        for (int i = 0; i < iSize; ++i)
        {
            int iStart = m_nPos;
            if (m_vValueReader[i]->IsValue(m_sExpr.c_str(), m_nPos, val))
            {
                sTok.assign(m_sExpr, iStart, m_nPos - iStart);
                if (m_nSynFlags & noVAL)
                    throw ecUNEXPECTED_VAL;

                m_nSynFlags = noVAL | noVAR | noFUN | noBO | noIFX | noIO;
                a_Tok = ptr_tok_type(val.Clone());
                a_Tok->SetIdent(sTok);
                return true;
            }
        }
    }
    catch (EErrorCodes e)
    {
        ErrorContext err;
        err.Errc = e;
        err.Pos = m_nPos;
        err.Ident = sTok;
        err.Expr = m_sExpr;
        err.Pos = m_nPos - (int)sTok.length();
        throw ParserError(err);
    }

    return false;
}

//---------------------------------------------------------------------------
/** \brief Check wheter a token at a given position is a variable token.
    \param a_Tok [out] If a variable token has been found it will be placed here.
    \return true if a variable token has been found.
    */
bool TokenReader::IsVarOrConstTok(ptr_tok_type &a_Tok)
{
    if (!m_pVarDef->size() && !m_pConstDef->size() && !m_pFunDef->size())
        return false;

    std::string sTok;
    int iEnd;
    try
    {
        iEnd = ExtractToken(m_pParser->ValidNameChars(), sTok, m_nPos);
        if (iEnd == m_nPos || (sTok.size() > 0 && sTok[0] >= '0' && sTok[0] <= '9'))
            return false;

        // Check for variables
        var_maptype::const_iterator item = m_pVarDef->find(sTok);
        if (item != m_pVarDef->end())
        {
            if (m_nSynFlags & noVAR)
                throw ecUNEXPECTED_VAR;

            m_nPos = iEnd;
            m_nSynFlags = noVAL | noVAR | noFUN | noBO | noIFX;
            a_Tok = ptr_tok_type(item->second->Clone());
            a_Tok->SetIdent(sTok);
            m_UsedVar[item->first] = item->second; // Add variable to used-var-list
            return true;
        }

        // Check for constants
        item = m_pConstDef->find(sTok);
        if (item != m_pConstDef->end())
        {
            if (m_nSynFlags & noVAL)
                throw ecUNEXPECTED_VAL;

            m_nPos = iEnd;
            m_nSynFlags = noVAL | noVAR | noFUN | noBO | noIFX | noIO;
            a_Tok = ptr_tok_type(item->second->Clone());
            a_Tok->SetIdent(sTok);
            return true;
        }
    }
    catch (EErrorCodes e)
    {
        ErrorContext err;
        err.Errc = e;
        err.Pos = m_nPos;
        err.Ident = sTok;
        err.Expr = m_sExpr;
        throw ParserError(err);
    }

    return false;
}

//---------------------------------------------------------------------------
/** \brief Check for the keyword "end" used as an index: v(end) */
bool TokenReader::IsIndexLast(ptr_tok_type &a_Tok)
{
    std::string sTok;
    int iEnd = ExtractToken(m_pParser->ValidNameChars(), sTok, m_nPos);
    if (iEnd == m_nPos || sTok != c_ReservedName)
        return false;

    // The keyword belongs to the innermost index, function calls in between don't matter.
    auto item = std::find_if(m_vBrackets.rbegin(), m_vBrackets.rend(), [](const Bracket &b) { return b.code == cmIO; });
    if (item == m_vBrackets.rend())
        return false;

    if (m_nSynFlags & noVAL)
    {
        ErrorContext err(ecUNEXPECTED_VAL, m_nPos, sTok);
        err.Expr = m_sExpr;
        throw ParserError(err);
    }

    m_nPos = iEnd;
    m_nSynFlags = noVAL | noVAR | noFUN | noBO | noIFX | noIO;
    a_Tok = ptr_tok_type(new TokenIndexLast((int)item->whole.size() - 1));
    item->last.push_back(a_Tok);
    return true;
}

//---------------------------------------------------------------------------
/** \brief Create a token separating arguments or the elements of a matrix literal. */
ptr_tok_type TokenReader::CreateSeparator(const char *szIdent)
{
    m_nSynFlags = noBC | noSBC | noOPT | noEND | noNEWLINE | noCOMMA | noPFX | noIO | noIF | noELSE;
    m_bHasIfElse = false;
    return ptr_tok_type(new GenericToken(cmARG_SEP, szIdent));
}

//---------------------------------------------------------------------------
void TokenReader::OpenBracket(ECmdCode code)
{
    m_vBrackets.push_back({code, {1}, {false}, {}, m_nNumIfElse, m_bHasIfElse});
    m_nNumIfElse = 0;
    m_bHasIfElse = false;
}

//---------------------------------------------------------------------------
TokenReader::Bracket TokenReader::CloseBracket()
{
    if (m_nNumIfElse > 0)
        throw ecMISSING_ELSE_CLAUSE;

    Bracket bracket = m_vBrackets.back();
    m_vBrackets.pop_back();
    m_nNumIfElse = bracket.numIfElse;
    m_bHasIfElse = bracket.hasIfElse;
    return bracket;
}

//---------------------------------------------------------------------------
ptr_tok_type TokenReader::CreateIndex(const Bracket &bracket) const
{
    for (const ptr_tok_type &tok : bracket.last)
        static_cast<TokenIndexLast *>(tok.Get())->SetIndexCount((int)bracket.whole.size());

    return ptr_tok_type(new OprtIndex(bracket.whole));
}

//---------------------------------------------------------------------------
/** \brief Returns true if a bracket must be closed with "]". */
bool TokenReader::IsSquareBracket(const Bracket &bracket) const
{
    return bracket.code == cmSBO || (bracket.code == cmIO && m_pParser->m_options.indexStyle == idxBRACKETS);
}

//---------------------------------------------------------------------------
/** \brief Returns true if the innermost open bracket belongs to a matrix literal. */
bool TokenReader::IsInLiteral() const { return !m_vBrackets.empty() && m_vBrackets.back().code == cmSBO; }

//---------------------------------------------------------------------------
void TokenReader::CheckBracketsClosed() const
{
    if (!m_vBrackets.empty())
        throw IsSquareBracket(m_vBrackets.back()) ? ecMISSING_SQR_BRACKET : ecMISSING_PARENS;
}

//---------------------------------------------------------------------------
/** \brief Reject whitespace in front of the current token inside of matrix literals.

    Whitespace separates the elements of a literal. It can not be used in the middle of an
    element, such as in "[sin (1)]" or "[a ']".
*/
void TokenReader::CheckSpaceInLiteral(EErrorCodes errc) const
{
    if (m_bSpaceBefore && IsInLiteral())
        throw errc;
}

//---------------------------------------------------------------------------
/** \brief Check for whitespace separating two elements of a matrix literal: "[1 2]"

    The rules are the same as in MATLAB: "[a -b]" has two elements, "[a - b]" and "[a-b]" have one.
*/
bool TokenReader::IsElementSeparator(ptr_tok_type &a_Tok)
{
    // There must be a complete value in front of the whitespace
    if (!m_bSpaceBefore || !IsInLiteral() || !(m_nSynFlags & noVAL) || (m_nSynFlags & noOPT))
        return false;

    const char c = m_sExpr[m_nPos];
    std::string sTok;
    bool bNewElement;
    if (ExtractToken(m_pParser->ValidNameChars(), sTok, m_nPos) != m_nPos)
    {
        // Binary operators may have names too, i.e. "and"
        bNewElement = !m_pOprtDef->count(sTok) && !m_pOprtShortcutDef->count(sTok);
    }
    else if (c == '.')
        bNewElement = m_sExpr[m_nPos + 1] >= '0' && m_sExpr[m_nPos + 1] <= '9';
    else if (c == '(' || c == '[' || c == '"')
        bNewElement = true;
    else
    {
        // Length of the longest operator found at the current position
        auto MatchLength = [this](const auto &oprtDef) {
            std::size_t len = 0;
            for (const auto &item : oprtDef)
            {
                if (item.first.length() > len && m_sExpr.compare(m_nPos, item.first.length(), item.first) == 0)
                    len = item.first.length();
            }
            return len;
        };

        std::size_t nInfix = MatchLength(*m_pInfixOprtDef);
        std::size_t nBinary = std::max(MatchLength(*m_pOprtDef), MatchLength(*m_pOprtShortcutDef));
        bNewElement = nInfix > 0 && (nBinary == 0 || (nBinary <= nInfix && m_sExpr[m_nPos + nInfix] != ' '));
    }

    if (!bNewElement)
        return false;

    ++m_vBrackets.back().rows.back();
    a_Tok = CreateSeparator(" ");
    return true;
}

//---------------------------------------------------------------------------
/** \brief Check for the left hand side of a multiple assignment: "[a,b] =" */
bool TokenReader::IsMultiAssign(ptr_tok_type &a_Tok)
{
    // Only allowed at the beginning of a statement
    if (m_sExpr[m_nPos] != '[' || (m_eLastTokCode != cmUNKNOWN && m_eLastTokCode != cmNEWLINE))
        return false;

    // Find the end of the bracket. There must be an assignment operator next to it, otherwise
    // this is a matrix literal. Quotes may only occur in literals.
    int nEnd = m_nPos, nDepth = 0;
    do
    {
        nEnd = (int)m_sExpr.find_first_of("[]\"\n#", nEnd);
        if (nEnd == (int)std::string::npos || (m_sExpr[nEnd] != '[' && m_sExpr[nEnd] != ']'))
            return false;

        nDepth += (m_sExpr[nEnd++] == '[') ? 1 : -1;
    } while (nDepth > 0);

    int nAssign = (int)m_sExpr.find_first_not_of(' ', nEnd);
    if (nAssign == (int)std::string::npos || m_sExpr[nAssign] != '=' || m_sExpr[nAssign + 1] == '=')
        return false;

    std::vector<ptr_tok_type> vTargets;
    ++m_nPos;
    do
    {
        // Targets are separated by a comma or by whitespace
        if (!vTargets.empty() && m_sExpr[m_nPos] == ',')
            ++m_nPos;
        SkipCommentsAndWhitespaces();

        m_nSynFlags = 0;
        int nStart = m_nPos;
        ptr_tok_type pTok;
        bool bFound =
            IsVarOrConstTok(pTok) || ((m_pParser->m_bIsQueryingExprVar || m_pParser->m_options.autoCreateVar) &&
                                      !IsFunTok(pTok) && IsUndefVarTok(pTok));
        int nTargetEnd = m_nPos;
        SkipCommentsAndWhitespaces();

        if (!bFound || !pTok->AsIValue()->IsVariable() ||
            (m_nPos == nTargetEnd && m_sExpr[m_nPos] != ',' && m_sExpr[m_nPos] != ']'))
        {
            ErrorContext err(ecASSIGNMENT_TO_VALUE, nStart, "=");
            err.Expr = m_sExpr;
            throw ParserError(err);
        }

        vTargets.push_back(pTok);
    } while (m_sExpr[m_nPos] != ']');

    m_nPos = nAssign + 1;
    m_nSynFlags = noBC | noIO | noSBC | noOPT | noCOMMA | noEND | noNEWLINE | noPFX | noIF | noELSE;
    a_Tok = ptr_tok_type(new OprtMultiAssign(vTargets));
    return true;
}

//---------------------------------------------------------------------------
/** \brief Check wheter a token at a given position is an undefined variable.
    \param a_Tok [out] If a variable tom_pParser->m_vStringBufken has been found it will be placed here.
    \return true if a variable token has been found.
    \throw nothrow
    */
bool TokenReader::IsUndefVarTok(ptr_tok_type &a_Tok)
{
    std::string sTok;
    int iEnd = ExtractToken(m_pParser->ValidNameChars(), sTok, m_nPos);
    if (iEnd == m_nPos || (sTok.size() > 0 && sTok[0] >= '0' && sTok[0] <= '9'))
        return false;

    // An unknown name in front of a bracket is most likely a misspelled function
    int iNext = (int)m_sExpr.find_first_not_of(' ', iEnd);
    if (sTok == c_ReservedName || (iNext != (int)std::string::npos && m_sExpr[iNext] == '('))
        return false;

    if (m_nSynFlags & noVAR)
    {
        ErrorContext err;
        err.Errc = ecUNEXPECTED_VAR;
        err.Ident = sTok;
        err.Expr = m_sExpr;
        err.Pos = m_nPos;
        throw ParserError(err);
    }

    // Create a variable token
    if (m_pParser->m_options.autoCreateVar)
    {
        ptr_val_type val(new Value);                   // Create new value token
        m_pDynVarShadowValues->push_back(val);         // push to the vector of shadow values
        a_Tok = ptr_tok_type(new Variable(val.Get())); // bind variable to the new value item
        // Add a copy to the variable list: the flags of this occurrence are not the ones of the variable
        (*m_pVarDef)[sTok] = ptr_tok_type(a_Tok->Clone());
    }
    else
        a_Tok = ptr_tok_type(new Variable()); // bind variable to empty variable

    a_Tok->SetIdent(sTok);
    m_UsedVar[sTok] = a_Tok; // add new variable to used-var-list

    m_nPos = iEnd;
    m_nSynFlags = noVAL | noVAR | noFUN | noBO | noIFX;
    return true;
}
} // namespace mup
