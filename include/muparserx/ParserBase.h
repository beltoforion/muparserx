#pragma once

/** \file
    \brief Definition of the muParserX engine.

<pre>
               __________                                 ____  ___
    _____  __ _\______   \_____ _______  ______ __________\   \/  /
   /     \|  |  \     ___/\__  \\_  __ \/  ___// __ \_  __ \     /
  |  Y Y  \  |  /    |     / __ \|  | \/\___ \\  ___/|  | \/     \
  |__|_|  /____/|____|    (____  /__|  /____  >\___  >__| /___/\  \
        \/                     \/           \/     \/           \_/
                                       Copyright (C) 2026, Ingo Berg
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

#include <cmath>
#include <string>
#include <iostream>
#include <map>
#include <cstdint>
#include <memory>
#include <optional>
#include <random>

#include "jit/IJit.h"
#include "ILinAlg.h"
#include "IOprt.h"
#include "IOprtBinShortcut.h"
#include "IValReader.h"
#include "IPackage.h"
#include "Stack.h"
#include "TokenReader.h"
#include "Error.h"
#include "Value.h"
#include "Variable.h"
#include "Types.h"
#include "RPN.h"
#include "RealProgram.h"
#include "ValueCache.h"

namespace mup
{

/** \brief The settings of a parser.

    They are passed to the constructor and can not be changed later:

    \code
      ParserX p({.packages = pckALL_COMPLEX, .indexStyle = idxPARENTHESES, .indexBase = 1});
    \endcode
  */
struct ParserOptions
{
    /** \brief The built-in functions and operators, a combination of EPackages. */
    unsigned packages = pckALL_NON_COMPLEX;

    /** \brief The brackets of the index operator: m[1,2] or m(1,2). The other form is an error. */
    EIndexStyle indexStyle = idxBRACKETS;

    /** \brief Index of the first element, either 0 or 1. MATLAB uses idxPARENTHESES and 1.

        The keyword "end" and the positions returned by max, min and sort depend on it too.
      */
    int indexBase = 0;

    /** \brief Create unknown variables automatically. */
    bool autoCreateVar = false;

    /** \brief Calculate constant parts only once and evaluate real numbers the fast way.

        Applies to the built-in functions and operators and to callbacks with the flag IToken::flPURE.
      */
    bool optimize = true;

    /** \brief Start value of the random numbers, without one they are different for each run.

        The same value always creates the same numbers. A copy of the parser starts again.
      */
    std::optional<std::uint64_t> seed = std::nullopt;

    /** \brief Used by A\b, inv, det and A^-1, nullptr selects the built-in implementation. */
    std::shared_ptr<const ILinAlg> linAlg = nullptr;

    /** \brief Just-in-time compiler for expressions containing only real numbers, nullptr turns it off.
        \sa IJit, JitSljit, JitCuda

        Generating the code takes some time. This pays off if an expression is evaluated several
        hundred times. Everything that can not be translated works like before.
      */
    std::shared_ptr<const IJit> jit = nullptr;

    /** \brief Language of the error messages, i.e. messagesGerman().

        For your own translation pass an array of ErrorMessage. It must exist as long as the parser
        and its errors. Missing texts are English.
      */
    std::span<const ErrorMessage> messages = messagesEnglish();

    /** \brief Maximum expression length in bytes. Increase only for trusted input. */
    std::size_t maxExpressionLength = 9999;

    /** \brief Reuse common subexpressions within one evaluation. Independent of the choice of JIT. */
    bool cse = true;
};

/** \brief Implementation of the parser engine.
      \author Ingo Berg

    This is the muParser core. It provides the parsing logic and manages
    the callback functions, operators, variables and constants. Do not
    instantiate this class directly. Create an instance of mup::ParserX instead.
  */
class ParserXBase
{
    friend class TokenReader;

private:
    typedef const IValue &(ParserXBase::*parse_function_type)() const;
    static const char *c_DefaultOprt[];
    static bool s_bDumpStack;
    static bool s_bDumpRPN;

public:
    static std::string GetVersion();
    static void EnableDebugDump(bool bDumpRPN, bool bDumpStack);

    ParserXBase(const ParserOptions &options = {});
    ParserXBase(const ParserXBase &a_Parser);
    ParserXBase &operator=(const ParserXBase &a_Parser);
    virtual ~ParserXBase();

    const IValue &Eval() const;
    float_type EvalFloat() const;

    /** \brief Compile a separate evaluator for a batch of input points.

        The compiler may use the bytecode during this call only. Parsing a copy keeps
        the scalar evaluator intact and avoids running the expression to compile it.
      */
    template <class Compiler> auto CompileBatch(const Compiler &compiler) const
    {
        ParserXBase copy(*this);
        try
        {
            copy.CreateRPN();
            if (m_options.optimize)
                copy.m_rpn.FoldConstants();
            auto program = compiler.Compile(copy.m_rpn, m_options.optimize, m_options.cse);
            if constexpr (requires { program.SetMessages(m_options.messages); })
                program.SetMessages(m_options.messages);
            return program;
        }
        catch (ParserError &exc)
        {
            if (exc.GetExpr().empty())
                exc.GetContext().Expr = GetExpr();
            exc.SetMessages(m_options.messages);
            throw;
        }
        catch (const std::bad_alloc &)
        {
            ThrowOutOfMemory();
        }
    }

    void SetExpr(const std::string &a_sExpr);
    void AddValueReader(IValueReader *a_pReader);

    void AddPackage(IPackage *p);

    const ParserOptions &GetOptions() const;
    std::mt19937_64 &GetRandomGenerator();

    void DefineConst(const std::string &ident, const Value &val);
    void DefineVar(const std::string &ident, const Variable &var);
    void DefineFun(const ptr_cal_type &fun);
    void DefineOprt(const TokenPtr<IOprtBin> &oprt);
    void DefineOprt(const TokenPtr<IOprtBinShortcut> &oprt);
    void DefinePostfixOprt(const TokenPtr<IOprtPostfix> &oprt);
    void DefineInfixOprt(const TokenPtr<IOprtInfix> &oprt);

    bool IsVarDefined(const std::string &ident) const;
    bool IsConstDefined(const std::string &ident) const;
    bool IsFunDefined(const std::string &ident) const;
    bool IsOprtDefined(const std::string &ident) const;
    bool IsPostfixOprtDefined(const std::string &ident) const;
    bool IsInfixOprtDefined(const std::string &ident) const;

    void RemoveVar(const std::string &ident);
    void RemoveConst(const std::string &ident);
    void RemoveFun(const std::string &ident);
    void RemoveOprt(const std::string &ident);
    void RemovePostfixOprt(const std::string &ident);
    void RemoveInfixOprt(const std::string &ident);

    // Clear user defined variables, constants or functions
    void ClearVar();
    void ClearFun();
    void ClearConst();
    void ClearInfixOprt();
    void ClearPostfixOprt();
    void ClearOprt();
    void DumpRPN() const;

    const var_maptype &GetExprVar() const;
    const var_maptype &GetVar() const;
    const val_maptype &GetConst() const;
    const fun_maptype &GetFun() const;
    const std::string &GetExpr() const;

    void DefineOprtChars(const char *a_szCharset);
    void DefineInfixOprtChars(const char *a_szCharset);

    const char *ValidNameChars() const;
    const char *ValidOprtChars() const;
    const char *ValidInfixOprtChars() const;

    void Error(EErrorCodes a_iErrc, int a_iPos = -1, const IToken *a_pTok = 0) const;

    // Allow clients to check syntacticaly correctnes of name against character set.
    void CheckName(const std::string &a_sName, const std::string &a_CharSet) const;

protected:
    fun_maptype m_FunDef;                        ///< Function definitions
    oprt_pfx_maptype m_PostOprtDef;              ///< Postfix operator callbacks
    oprt_ifx_maptype m_InfixOprtDef;             ///< Infix operator callbacks.
    oprt_bin_maptype m_OprtDef;                  ///< Binary operator callbacks
    oprt_bin_shortcut_maptype m_OprtShortcutDef; ///< short circuit operator definitions
    val_maptype m_valDef;                        ///< Definition of parser constants
    var_maptype m_varDef;                        ///< user defind variables.

private:
    [[noreturn]] void ThrowError(const ErrorContext &err) const;
    [[noreturn]] void ThrowOutOfMemory() const;
    void ReInit() const;
    void ClearExpr();
    void CreateRPN() const;
    void StackDump(const Stack<ptr_tok_type> &a_stOprt) const;

    // Used by by DefineVar and DefineConst methods
    // for better checking of var/const/oprt/fun existence.
    void CheckForEntityExistence(const std::string &ident, EErrorCodes error_code);

    void Assign(const ParserXBase &a_Parser);
    void DefineNameChars(const char *a_szCharset);
    void InitTokenReader();

    void ApplyFunc(Stack<ptr_tok_type> &a_stOpt, int a_iArgCount) const;
    void ApplyOprtShortcut(Stack<ptr_tok_type> &a_stOpt) const;
    void ApplyIfElse(Stack<ptr_tok_type> &a_stOpt) const;
    void ApplyRemainingOprt(Stack<ptr_tok_type> &a_stOpt) const;
    const IValue &ParseFromString() const;
    const IValue &ParseFromRPN() const;
    const IValue &EvalReal() const;
    const IValue &EvalExpression() const;
    inline const IValue &EvalWithEngine(parse_function_type engine) const;

    /** \brief Pointer to the parser function.


      Eval() calls the function whose address is stored there.
    */
    mutable parse_function_type m_pParserEngine;

    /** \brief Managed pointer to the token reader object. */
    std::unique_ptr<TokenReader> m_pTokenReader;

    val_vec_type m_valDynVarShadow; ///< Value objects referenced by variables created at parser runtime
    std::string m_sNameChars;       ///< Charset for names
    std::string m_sOprtChars;       ///< Charset for postfix/ binary operator tokens
    std::string m_sInfixOprtChars;  ///< Charset for infix operator tokens
    mutable int m_nPos;

    /** \brief Index of the final result in the stack array.

      The parser supports expressions using with commas for seperating
      multiple expression. Each comma will increase this number.
      (i.e. "a=10,b=15,c=a*b")

    */
    mutable int m_nFinalResultIdx;

    /** \brief A flag indicating querying of expression variables is underway.


      If this flag is set the parser is momentarily querying the expression
      variables. In these cases undefined variable errors must be ignored cause
      the whole point of querying the expression variables is for finding out
      which variables mut be defined.

    */
    mutable bool m_bIsQueryingExprVar = false;

    ParserOptions m_options;                    ///< Copies of the parser share linAlg and jit
    std::unique_ptr<std::mt19937_64> m_pRandom; ///< Only used if there is a start value

    mutable RPN m_rpn;          ///< reverse polish notation
    mutable RealProgram m_real; ///< Used instead of m_rpn if all values are real numbers
    mutable Value m_realResult; ///< Result of m_real
    mutable val_vec_type m_vStackBuffer;
    mutable std::vector<int> m_vIndexedValues; ///< Stack positions of the values being indexed, required by "end"
    mutable ValueCache m_cache;                ///< A cache for recycling value items instead of deleting them
};
} // namespace mup
