/** \file
    \brief Implementation of the unit test for muParserX.

    <pre>
                  __________                                 ____  ___
      _____  __  _\______   \_____ _______  ______ __________\   \/  /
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

#include "Test.h"
#include "TestCallbacks.h"
#include "../src/operators/OprtBinShortcut.h"
#include "../src/operators/OprtPostfixCommon.h"
#include "../src/functions/FuncStr.h"
#include "../src/operators/IfThenElse.h"
#include "../src/operators/OprtBinAssign.h"
#include "../src/operators/OprtIndex.h"
#include "../src/operators/OprtMatrix.h"
#include "../src/functions/PackageCmplx.h"
#include "../src/functions/PackageCommon.h"
#include "../src/functions/PackageMatrix.h"
#include "../src/functions/PackageNonCmplx.h"
#include "../src/functions/PackageStr.h"
#include "../src/functions/PackageUnit.h"
#include "../src/ScriptTokens.h"

#include <cmath>
#include <complex>
#include <limits>
#include <new>
#include <sstream>
#include <string>
#include <vector>

using namespace std;

namespace mup
{

//---------------------------------------------------------------------------
int ParserTester::TestParserValue()
{
    int iNumErr = 0;
    *m_stream << "testing parser value types...";

    // Define values and variables for each type
    Value bVal = true;
    Value fVal = (float_type)3.14;
    Value sVal = std::string("hello world");
    Value sVal1 = "hello world"; // Test assignment from const char* to string
    Value cVal = cmplx_type(1, 1);
    Value aVal(2, 0);
    aVal.At(0) = (float_type)2.0;
    aVal.At(1) = (float_type)3.0;

    // Create a 3x3 matrix
    Value matrix(3, 0);
    matrix.At(0) = Value(3, 0);
    matrix.At(1) = Value(3, 0);
    matrix.At(2) = Value(3, 0);

    Variable bVar(&bVal), fVar(&fVal), sVar(&sVal), sVar1(&sVal1), cVar(&cVal), aVar(&aVal);

    // Check the value types
    try
    {
        // Test if matrix values do work
        if (!matrix.IsMatrix() || matrix.GetRows() != 3)
            iNumErr++;

        std::size_t sz = matrix.GetRows();
        for (std::size_t i = 0; i < sz; ++i)
        {
            std::size_t dim_row = matrix.At(static_cast<int>(i)).GetRows();
            if (dim_row != 3)
            {
                iNumErr++;
                console() << "\n  Array dimension mismatch in matrix row " << i << " (expected=3; dim=" << dim_row
                          << ")";
            }
        }

        // test type checking of values
        if (!fVal.IsScalar() || fVal.IsMatrix() || fVal.GetType() != 'f')
            iNumErr++;
        if (!cVal.IsScalar() || cVal.IsMatrix() || cVal.GetType() != 'c')
            iNumErr++;
        if (aVal.IsScalar() || !aVal.IsMatrix() || aVal.GetType() != 'm')
            iNumErr++;
        if (sVal.IsScalar() || sVal.IsMatrix() || sVal.GetType() != 's')
            iNumErr++;
        if (sVal1.IsScalar() || sVal1.IsMatrix() || sVal1.GetType() != 's')
            iNumErr++;
        if (bVal.IsScalar() || bVal.IsMatrix() || bVal.GetType() != 'b')
            iNumErr++;

        // test type checking of variables
        if (!fVar.IsScalar() || fVar.IsMatrix() || fVar.GetType() != 'f')
            iNumErr++;
        if (!cVar.IsScalar() || cVar.IsMatrix() || cVar.GetType() != 'c')
            iNumErr++;
        if (aVar.IsScalar() || !aVar.IsMatrix() || aVar.GetType() != 'm')
            iNumErr++;
        if (sVar.IsScalar() || sVar.IsMatrix() || sVar.GetType() != 's')
            iNumErr++;
        if (sVar1.IsScalar() || sVar1.IsMatrix() || sVar1.GetType() != 's')
            iNumErr++;
        if (bVar.IsScalar() || bVar.IsMatrix() || bVar.GetType() != 'b')
            iNumErr++;

        // Issue 33
        // Remark: Type information was not properly set when invoking +=, -= operators
        {
            Value x = 1.0;
            Value y = cmplx_type(0, 1);
            x += y;
            if (x.GetImag() != 1 || x.GetFloat() != 1 || x.GetType() != 'c')
            {
                *m_stream << "\nValue::operator+=(...) failed.";
                iNumErr++;
            }

            x = 1.0;
            y = cmplx_type(0, 1);
            x -= y;
            if (x.GetImag() != -1 || x.GetFloat() != 1 || x.GetType() != 'c')
            {
                *m_stream << "\nValue::operator-=(...) failed.";
                iNumErr++;
            }
        }
    }
    catch (...)
    {
        iNumErr++;
    }

    bool bError;

#define VALUE_THROWCHECK(VAR, FAIL, MEMBER) \
    bError = (FAIL);                        \
    try                                     \
    {                                       \
        VAR.MEMBER();                       \
    }                                       \
    catch (...)                             \
    {                                       \
        bError ^= true;                     \
    }                                       \
    iNumErr += (bError) ? 1 : 0;            \
    c_iCount++;

    // Check if the getter functions really throw an exception
    // when used with an incorrect value type
    // Case 1:  test float values
    VALUE_THROWCHECK(fVal, false, GetFloat)
    VALUE_THROWCHECK(fVal, false, GetImag)
    VALUE_THROWCHECK(fVal, true, GetBool)
    VALUE_THROWCHECK(fVal, true, GetString)
    VALUE_THROWCHECK(fVal, true, GetMatrix)
    // for variables
    VALUE_THROWCHECK(fVar, false, GetFloat)
    VALUE_THROWCHECK(fVar, false, GetImag)
    VALUE_THROWCHECK(fVar, true, GetBool)
    VALUE_THROWCHECK(fVar, true, GetString)
    VALUE_THROWCHECK(fVar, true, GetMatrix)

    // Case 2:  test bool values
    VALUE_THROWCHECK(bVal, false, GetFloat)
    VALUE_THROWCHECK(bVal, true, GetImag)
    VALUE_THROWCHECK(bVal, false, GetBool)
    VALUE_THROWCHECK(bVal, true, GetString)
    VALUE_THROWCHECK(bVal, true, GetMatrix)
    // for variables
    VALUE_THROWCHECK(bVar, false, GetFloat)
    VALUE_THROWCHECK(bVar, true, GetImag)
    VALUE_THROWCHECK(bVar, false, GetBool)
    VALUE_THROWCHECK(bVar, true, GetString)
    VALUE_THROWCHECK(bVar, true, GetMatrix)

    // Case 3:  test string values
    //    VALUE_THROWCHECK(sVal, true,  GetFloat)
    VALUE_THROWCHECK(sVal, true, GetImag)
    VALUE_THROWCHECK(sVal, true, GetBool)
    VALUE_THROWCHECK(sVal, false, GetString)
    VALUE_THROWCHECK(sVal, true, GetMatrix)
    // for variables
    //    VALUE_THROWCHECK(sVar, true,  GetFloat)
    VALUE_THROWCHECK(sVar, true, GetImag)
    VALUE_THROWCHECK(sVar, true, GetBool)
    VALUE_THROWCHECK(sVar, false, GetString)
    VALUE_THROWCHECK(sVar, true, GetMatrix)

    // Case 4:  test array values
    //    VALUE_THROWCHECK(aVal, true,  GetFloat)
    VALUE_THROWCHECK(aVal, true, GetImag)
    VALUE_THROWCHECK(aVal, true, GetBool)
    VALUE_THROWCHECK(aVal, true, GetString)
    VALUE_THROWCHECK(aVal, false, GetMatrix)
    // for variables
    //    VALUE_THROWCHECK(aVar, true,  GetFloat)
    VALUE_THROWCHECK(aVar, true, GetImag)
    VALUE_THROWCHECK(aVar, true, GetBool)
    VALUE_THROWCHECK(aVar, true, GetString)
    VALUE_THROWCHECK(aVar, false, GetMatrix)

    // Case 5:  test complex values
    //    VALUE_THROWCHECK(cVal, false,  GetFloat)
    VALUE_THROWCHECK(cVal, false, GetImag)
    VALUE_THROWCHECK(cVal, true, GetBool)
    VALUE_THROWCHECK(cVal, true, GetString)
    VALUE_THROWCHECK(cVal, true, GetMatrix)
    // for variables
    //    VALUE_THROWCHECK(cVar, false,  GetFloat)
    VALUE_THROWCHECK(cVar, false, GetImag)
    VALUE_THROWCHECK(cVar, true, GetBool)
    VALUE_THROWCHECK(cVar, true, GetString)
    VALUE_THROWCHECK(cVar, true, GetMatrix)
#undef VALUE_THROWCHECK

    Assessment(iNumErr);
    return iNumErr;
}

//---------------------------------------------------------------------------
/** \brief Gives access to all callbacks of the parser. */
class ParserAccess : public ParserX
{
public:
    using ParserX::ParserX;

    std::vector<ICallback *> GetCallbacks() const
    {
        std::vector<ICallback *> callbacks;
        const auto add = [&](const auto &definitions) {
            for (const auto &item : definitions)
                callbacks.push_back(item.second->AsICallback());
        };
        add(m_FunDef);
        add(m_OprtDef);
        add(m_PostOprtDef);
        add(m_InfixOprtDef);
        return callbacks;
    }
};

//---------------------------------------------------------------------------
/** \brief Test the member functions of the parser for managing variables, functions and operators. */
int ParserTester::TestInterface()
{
    int iNumErr = 0;
    *m_stream << "testing member functions...";

    const auto check = [&](bool bOk, const std::string &sWhat) {
        ParserTester::c_iCount++;
        if (!bOk)
        {
            *m_stream << "\n  " << sWhat << " failed";
            iNumErr++;
        }
    };

    // Returns the error code or ecNONE
    const auto ecNONE = static_cast<EErrorCodes>(-2);
    const auto error = [&](auto fun) {
        try
        {
            fun();
        }
        catch (ParserError &e)
        {
            return e.GetCode();
        }
        return ecNONE;
    };
    const auto eval = [&](Program &f) { return error([&] { f.Eval(); }); };

    // Assignments must translate allocation failures on the first and all subsequent calls.
    {
        struct ThrowingValue : Value
        {
            using Value::operator=;
            IValue &operator=(float_type) override { throw std::bad_alloc(); }
        } target;
        float_type x = 1;
        ParserX p;
        p.DefineVar("x", &x);
        p.DefineVar("y", &target);
        Program f = p.Compile("y=x+1");
        check(eval(f) == ecOUT_OF_MEMORY && eval(f) == ecOUT_OF_MEMORY, "allocation failure during Eval");
    }

    // Names
    for (const char *szName : {"0a", "9a", "123abc", "+a", "-a", "?a", "!a", "a+", "a-", "a*", "a?", "a b", "", "end"})
    {
        ParserX p;
        float_type real = 1;
        Value value = 1.;
        check(error([&] { p.DefineConst(szName, 1.); }) == ecINVALID_NAME, std::string("constant name ") + szName);
        check(error([&] { p.DefineVar(szName, &real); }) == ecINVALID_NAME, std::string("double name ") + szName);
        check(error([&] { p.DefineVar(szName, &value); }) == ecINVALID_NAME, std::string("variable name ") + szName);
    }
    for (const char *szName : {"a", "_a", "a_min", "a_min0", "a_min9", "ending"})
    {
        ParserX p;
        Value value = 2.;
        p.DefineVar(szName, &value);
        Program f = p.Compile(std::string("2*") + szName);
        check(f.EvalFloat() == 4, std::string("variable name ") + szName);
        check(p.IsVarDefined(szName) && !p.IsConstDefined(szName), "IsVarDefined");
    }

    // Options
    {
        const ParserX p;
        const ParserOptions &opt = p.GetOptions();
        check(opt.packages == pckALL_NON_COMPLEX && p.IsFunDefined("atan2") && !p.IsConstDefined("i"),
              "real numbers are the default");
        check(opt.indexStyle == idxBRACKETS && opt.indexBase == 0, "default of the index operator");
        check(!opt.autoCreateVar && opt.optimize && opt.linAlg, "other defaults");

        ParserX pOther({.packages = pckALL_COMPLEX, .indexBase = 1, .autoCreateVar = true});
        check(pOther.IsConstDefined("i"), "packages");
        const ParserX pCopy(pOther);
        check(pCopy.GetOptions().indexBase == 1 && pCopy.GetOptions().autoCreateVar, "options of a copy");
        pOther = p;
        check(pOther.GetOptions().indexBase == 0 && !pOther.IsConstDefined("i"), "options after an assignment");
        check(ParserX(pckALL_COMPLEX).GetOptions().packages == pckALL_COMPLEX, "short form");
    }

    // Null pointers
    for (const Variable &var : {Variable(), Variable((IValue *)nullptr), Variable((float_type *)nullptr)})
    {
        ParserX p;
        check(error([&] { p.DefineVar("a", var); }) == ecINVALID_VAR_PTR, "variable without a value");
        check(!p.IsVarDefined("a"), "IsVarDefined of a variable without a value");
    }

    // Names must be unique
    {
        ParserX p;
        check(error([&] { p.DefineFun(new FunTest0); }) == ecNONE, "DefineFun");
        check(error([&] { p.DefineFun(new FunTest0); }) == ecFUNOPRT_DEFINED, "DefineFun (twice)");
        check(error([&] { p.DefineConst("test0", 1.); }) != ecNONE, "constant with the name of a function");
        check(error([&] { p.DefineOprt(TokenPtr<IOprtBin>(new OprtAnd)); }) == ecFUNOPRT_DEFINED, "DefineOprt (twice)");
        check(error([&] { p.DefineOprt(TokenPtr<IOprtBinShortcut>(new OprtShortcutLogicOrBegin)); }) ==
                  ecFUNOPRT_DEFINED,
              "DefineOprt with a short circuit operator (twice)");
        check(error([&] { p.DefineInfixOprt(new OprtNot); }) == ecFUNOPRT_DEFINED, "DefineInfixOprt (twice)");
        check(error([&] { p.DefinePostfixOprt(new OprtFact); }) == ecFUNOPRT_DEFINED, "DefinePostfixOprt (twice)");
    }

    // Names can start with the name of an operator but must not be equal to it
    {
        ParserX p;
        float_type val = 3;
        for (const char *szName : {"note", "not_", "not1", "nothing", "notnot"})
        {
            p.DefineVar(szName, &val);
            Program f = p.Compile(std::string("-") + szName + "+2*" + szName);
            check(eval(f) == ecNONE && f.EvalFloat() == 3, szName);
        }
        check(error([&] { p.DefineVar("not", &val); }) == ecVARIABLE_DEFINED, "variable with the name of an operator");
    }

    // Names can start with "true" or "false"
    {
        ParserX p;
        float_type val = 3;
        for (const char *szName : {"trueval", "true_val", "true1", "falseval", "false_val", "false1", "falsetrue"})
        {
            p.DefineVar(szName, &val);
            Program f = p.Compile(std::string("-") + szName + "+2*" + szName);
            check(eval(f) == ecNONE && f.EvalFloat() == 3, szName);
        }

        p.DefineConst("trueconst", 7);
        Program f = p.Compile("false ? 1 : trueconst");
        check(eval(f) == ecNONE && f.EvalFloat() == 7, "trueconst");

        p.DefineVar("trueandfalse", &val);
        f = p.Compile("trueandfalse+1");
        check(eval(f) == ecNONE && f.EvalFloat() == 4, "trueandfalse");

        ptr_cal_type fun(new FunTest0);
        fun->SetIdent("false_f");
        p.DefineFun(fun);
        f = p.Compile("false_f()");
        check(eval(f) == ecNONE && f.EvalFloat() == 0, "false_f()");
    }

    // Removing definitions affects new programs only
    {
        const struct
        {
            const char *szExpr, *szIdent;
            void (ParserXBase::*remove)(const std::string &);
            void (ParserXBase::*clear)();
        } tests[] = {
            {"1+c", "c", &ParserXBase::RemoveVar, &ParserXBase::ClearVar},
            {"1+pi", "pi", &ParserXBase::RemoveConst, &ParserXBase::ClearConst},
            {"1+sin(1)", "sin", &ParserXBase::RemoveFun, &ParserXBase::ClearFun},
            {"1+2", "+", &ParserXBase::RemoveOprt, &ParserXBase::ClearOprt},
            {"true||false", "||", &ParserXBase::RemoveOprt, &ParserXBase::ClearOprt},
            {"3!", "!", &ParserXBase::RemovePostfixOprt, &ParserXBase::ClearPostfixOprt},
            {"~true", "~", &ParserXBase::RemoveInfixOprt, &ParserXBase::ClearInfixOprt},
            {"not true", "not", &ParserXBase::RemoveInfixOprt, &ParserXBase::ClearInfixOprt},
        };

        for (const auto &test : tests)
        {
            for (bool bClear : {false, true})
            {
                ParserX p;
                float_type c = 3;
                p.DefineVar("c", &c);
                Program f = p.Compile(test.szExpr);
                check(eval(f) == ecNONE && eval(f) == ecNONE, test.szExpr);

                if (bClear)
                    (p.*test.clear)();
                else
                    (p.*test.remove)(test.szIdent);
                check(eval(f) == ecNONE && error([&] { p.Compile(test.szExpr); }) != ecNONE,
                      std::string(bClear ? "clearing " : "removing ") + test.szIdent);
            }
        }
    }

    // A failed expression must report the same error again and must not affect the next one
    {
        ParserX p;
        float_type a = 1, b = 2;
        p.DefineVar("a", &a);
        p.DefineVar("b", &b);
        for (const char *szExpr : {"a<b ? 1", "1+2+)", "a+b+)", "a+undef", "a+\"b"})
        {
            Program f = p.Compile("a+b");
            check(f.EvalFloat() == 3 && f.EvalFloat() == 3, "a+b");
            const EErrorCodes code = error([&] { p.Compile(szExpr); });
            check(code != ecNONE && error([&] { p.Compile(szExpr); }) == code && f.EvalFloat() == 3, szExpr);
        }
    }

    // Queries
    {
        ParserX p;
        float_type a = 1;
        p.DefineVar("a", &a);
        check(p.GetExprVar("a+undef1!+undef2").size() == 3 && p.GetVar().size() == 1, "GetExprVar");
        check(p.GetConst().count("pi") == 1 && p.GetFun().count("sin") == 1, "GetConst and GetFun");
        check(ParserXBase::GetVersion().substr(0, 2) == "5.", "GetVersion");

        Program f = p.Compile("parserid()");
        check(f.Eval().GetString().find(ParserXBase::GetVersion()) != std::string::npos, "parserid");
    }

    // An undefined variable at the wrong position is an error, even if it is created automatically
    {
        ParserX p({.autoCreateVar = true});
        check(error([&] { p.Compile("1 undef"); }) == ecUNEXPECTED_VAR, "unexpected undefined variable");
    }

    // Reading a variable without a value is an error, this is most likely a misspelled name
    {
        float_type x = 2;
        Value empty;
        ParserX p({.autoCreateVar = true});
        p.DefineVar("x", &x);
        p.DefineVar("empty", Variable(&empty));
        for (const char *szExpr :
             {"x+typo", "alpha=x*2; alhpa+1", "sin(typo)", "typo", "typo==1", "[typo 1]", "typo ? 1 : 2",
              "true and typo", "b=typo", "c+=1", "d=d+1", "x<0 ? (k=1) : 0; k+1", "f[0]=1", "empty+1"})
        {
            Program f = p.Compile(szExpr);
            check(eval(f) == ecVARIABLE_WITHOUT_VALUE && eval(f) == ecVARIABLE_WITHOUT_VALUE,
                  std::string("variable without a value in ") + szExpr);
        }

        try
        {
            Program f = p.Compile("alpha=x*2; alhpa+1");
            f.Eval();
            check(false, "name of the variable without a value");
        }
        catch (ParserError &e)
        {
            check(e.GetToken() == "alhpa" && e.GetPos() == 11 && e.GetMsg() == "Variable \"alhpa\" has no value.",
                  "name of the variable without a value");
        }

        // An assignment provides the value
        for (const char *szExpr : {"g=x*2; g+1", "x>0 ? (h=5) : 0; h", "[rows,cols]=size([1 2 3]); rows+cols+1",
                                   "m=[1 2]; m[0]=4; m[0]+m[1]-1", "n=3; n+=2"})
        {
            Program f = p.Compile(szExpr);
            check(f.EvalFloat() == 5 && f.EvalFloat() == 5, std::string("variable with a value in ") + szExpr);
        }

        // The application provides the value
        Program f = p.Compile("later+1");
        *p.GetVar().at("later").Get()->AsIValue() = 4;
        check(f.EvalFloat() == 5, "value assigned by the application");
    }

    // String constants can be redefined after deleting them
    {
        ParserX p;
        p.DefineConst("s1", "hello");
        Program f = p.Compile("strlength(s1)");
        check(f.EvalFloat() == 5, "string constant");
        p.ClearConst();
        p.DefineConst("s1", "hi");
        check(f.EvalFloat() == 5, "programs keep their constants");
        f = p.Compile("strlength(s1)");
        check(f.EvalFloat() == 2, "redefined string constant");
    }

    // Numbers have the full precision of float_type
    for (const auto &[szExpr, result] : std::initializer_list<std::pair<const char *, float_type>>{
             {"pi", (float_type)3.141592653589793238462643L},
             {"e", (float_type)2.718281828459045235360287L},
             {"0.1", (float_type)0.1L},
             {"1m", (float_type)1e-3L},
             {"str2double(\"0.1\")", (float_type)0.1L},
             {"str2double(format(\"%.25e\",pi))", (float_type)3.141592653589793238462643L}})
    {
        ParserX p;
        Program f = p.Compile(szExpr);
        check(f.EvalFloat() == result && f.Eval().GetFloat() == result, std::string("precision of ") + szExpr);
    }

    // Expressions rejected before reading the first token
    {
        ParserX p;
        check(error([&] { p.Compile(""); }) == ecUNEXPECTED_EOF, "empty expression");
        check(error([&] { p.Compile("\t\n"); }) == ecNOT_PRINTABLE, "expression without printable characters");
        check(error([&] { p.Compile(std::string(10000, '1')); }) == ecEXPRESSION_TOO_LONG, "too long expression");
        check(p.Compile("1+" + std::string(9000, ' ') + "1").EvalFloat() == 2, "long expression");

        ParserX small({.maxExpressionLength = 3});
        Program f = small.Compile("1+2");
        check(f.EvalFloat() == 3, "expression at configured length limit");
        try
        {
            f = small.Compile("1+23");
            check(false, "configured length limit");
        }
        catch (const ParserError &error)
        {
            check(error.GetCode() == ecEXPRESSION_TOO_LONG && error.GetMsg().find("3 bytes") != std::string::npos,
                  "configured byte limit in the error message");
        }
    }

    // The short-product loop must keep the original grouping and read current values.
    for (bool cse : {false, true})
    {
        ParserX p({.cse = cse});
        Value x(1);
        float_type y = 2, out = 0;
        p.DefineVar("x", Variable(&x));
        p.DefineVar("y", &y);
        p.DefineVar("out", &out);
        std::vector<float_type> values(48, 1);
        std::string sum;
        for (std::size_t i = 0; i < values.size(); ++i)
        {
            const auto name = "v" + std::to_string(i);
            p.DefineVar(name, &values[i]);
            if (i)
                sum += "+";
            sum += name + "*x*y";
        }
        Program f = p.Compile(sum);
        check(f.EvalFloat() == 96, "short products");
        values[0] = std::ldexp(float_type(1), std::numeric_limits<float_type>::digits);
        check(f.EvalFloat() == values[0] * 2, "short product addition order");
        values[0] = 3;
        x = "bad";
        check(eval(f) != ecNONE, "short products with a string");
        x = 3;
        check(f.Eval().GetFloat() == 300, "short products after a type change");
        f = p.Compile("out=" + sum);
        check(f.EvalFloat() == 300 && out == 300, "assignment of a sum");
        f = p.Compile("out=out+y");
        check(f.EvalFloat() == 302 && out == 302 && f.Eval().GetFloat() == 304 && out == 304, "direct store");
    }

    // A long flat sum does not require deep recursion. Keep checking the type of a bound Value.
    {
        std::string expr = "0.5";
        for (int i = 0; i < 6000; ++i)
            expr += "+x";
        for (bool optimize : {false, true})
        {
            Value x(1);
            ParserX p({.optimize = optimize, .maxExpressionLength = expr.size()});
            p.DefineVar("x", Variable(&x));
            Program f = p.Compile(expr);
            check(f.EvalFloat() == 6000.5, "long sum");
            x = "text";
            check(eval(f) != ecNONE, "long sum with a string");
            x = 2;
            check(f.Eval().GetFloat() == 12000.5, "long sum after a type change");
        }
    }

    // An operator name longer than the rest of the expression
    for (int i = 0; i < 40; ++i)
    {
        ParserX p;
        float_type a = 1;
        p.DefineVar("a", &a);
        Program f = p.Compile(std::string(i, ' ') + "a");
        check(f.EvalFloat() == 1, "operator name longer than the expression");
    }

    // Operators that are not part of a package
    {
        ParserX p;
        p.DefinePostfixOprt(new OprtPercentage);
        p.DefineOprt(TokenPtr<IOprtBin>(new OprtLogicAnd("land")));
        p.DefineOprt(TokenPtr<IOprtBin>(new OprtLogicOr("lor")));
        Program f = p.Compile("50%+1");
        check(f.EvalFloat() == 1.5, "50%");
        f = p.Compile("\"a\"%");
        check(eval(f) == ecEVAL, "\"a\"%");
        f = p.Compile("true land false");
        check(!f.Eval().GetBool(), "land");
        f = p.Compile("true lor false");
        check(f.Eval().GetBool(), "lor");
    }

    // Description, text representation and copy of all callbacks
    for (unsigned ePackages : {pckALL_COMPLEX, pckALL_NON_COMPLEX})
    {
        ParserAccess p(ePackages);
        std::vector<ICallback *> callbacks = p.GetCallbacks();
        check(callbacks.size() > 70, "number of callbacks");

        // These are not registered in a parser
        OprtLogicAnd logicAnd;
        OprtLogicOr logicOr;
        OprtPercentage percentage;
        OprtIndex index({false});
        OprtCreateArray createArray({1});
        OprtColon colon;
        OprtMultiAssign multiAssign({});
        callbacks.insert(callbacks.end(),
                         {&logicAnd, &logicOr, &percentage, &index, &createArray, &colon, &multiAssign});

        for (ICallback *pCallback : callbacks)
        {
            const std::string &sIdent = pCallback->GetIdent();
            // "sin(x) - Returns the sine of x."
            const std::string sDesc = pCallback->GetDesc(), sCall = sDesc.substr(0, sDesc.find(" - "));
            check(sCall != sDesc && sDesc.back() == '.', "description of " + sIdent);
            if (pCallback->GetCode() == cmFUNC)
                check((" " + sCall).find(" " + sIdent + "(") != std::string::npos,
                      "call in the description of " + sIdent);
            check(pCallback->AsciiDump().find(sIdent) != std::string::npos, "AsciiDump of " + sIdent);

            const ptr_tok_type copy(pCallback->Clone());
            check(copy->GetIdent() == sIdent && copy->GetCode() == pCallback->GetCode(), "copy of " + sIdent);
        }
    }

    // Copies of the remaining tokens
    {
        const ptr_tok_type tokens[] = {
            ptr_tok_type(new TokenNewline),
            ptr_tok_type(new TokenIfThenElse(cmIF)),
            ptr_tok_type(new TokenIndexLast(0)),
            ptr_tok_type(new GenericToken(cmBO, "(")),
            ptr_tok_type(new OprtShortcutLogicOrBegin),
            ptr_tok_type(new OprtShortcutLogicOrEnd),
            ptr_tok_type(new OprtShortcutLogicAndBegin),
            ptr_tok_type(new OprtShortcutLogicAndEnd),
        };
        for (const ptr_tok_type &token : tokens)
        {
            const ptr_tok_type copy(token->Clone());
            check(copy->GetCode() == token->GetCode() && copy->GetIdent() == token->GetIdent(), "copy of a token");
            check(!copy->ToString().empty(), "ToString of a token");
        }
    }

    // Packages
    for (IPackage *pPackage : {PackageCmplx::Instance(), PackageCommon::Instance(), PackageMatrix::Instance(),
                               PackageNonCmplx::Instance(), PackageStr::Instance(), PackageUnit::Instance()})
    {
        pPackage->GetDesc();
    }

    // Text representation of values and variables
    {
        float_type real = 2.5;
        const Value matrix(2, 2, 0.);
        for (const auto &[val, sText] : std::vector<std::pair<Value, std::string>>{
                 {Value(1.), "val=1"}, {Value(2.5), "val=2.5"}, {matrix, "val=("}, {Value("abc"), "val=\""}})
        {
            Value copy(val);
            check(val.AsciiDump().find(sText) != std::string::npos, "AsciiDump of a value: " + sText);
            check(Variable(&copy).AsciiDump().find(sText) != std::string::npos, "AsciiDump of a variable: " + sText);
        }
        check(Variable(&real).AsciiDump().find("val=2.5") != std::string::npos, "AsciiDump of a double");
        check(Value().ToString() == "void", "ToString of a void value");
    }

    // The debug output is written to the console
    {
        std::stringstream output;
        std::streambuf *pBuffer = console().rdbuf(output.rdbuf());
        const EErrorCodes code = error([] {
            ParserX p({.indexStyle = idxPARENTHESES, .indexBase = 1});
            p.EnableDebugDump(true, true);
            float_type a = 1;
            p.DefineVar("a", &a);
            Program f = p.Compile("a>0 && true ? sin(a)+[1 2](1) : -a!\n2");
            f.Eval();
            f.DumpRPN();
        });
        const std::string sOutput = output.str();
        ParserX silent;
        Program fSilent = silent.Compile("1+2");
        fSilent.Eval();
        console().rdbuf(pBuffer);
        check(output.str() == sOutput, "debug output of another parser");
        check(code == ecNONE, "expression with debug output");
        for (const char *szText : {"Number of tokens", "MaxStackPos", "Operator stack is empty", "\"sin\""})
            check(output.str().find(szText) != std::string::npos, std::string("debug output: ") + szText);
    }

    // Errors
    {
        ParserX p;
        ParserError err;
        check(err.GetMsg().empty() && err.GetCode() == ecUNDEFINED, "empty error");
        try
        {
            p.Compile("1+undef");
        }
        catch (ParserError &e)
        {
            err = e;
        }
        check(err.GetCode() == ecUNASSIGNABLE_TOKEN && err.GetToken() == "undef" && err.GetExpr() == "1+undef" &&
                  err.GetPos() == 2 && err.GetMsg().find("\"undef\"") != std::string::npos,
              "copied error");
    }

    // Language of the error messages
    {
        const auto message = [](auto fun) {
            try
            {
                fun();
            }
            catch (ParserError &e)
            {
                return e.GetMsg();
            }
            return std::string();
        };
        const auto evalMessage = [&](const ParserX &parser, const char *szExpr) {
            ParserX p(parser);
            return message([&] { p.Compile(szExpr).Eval(); });
        };

        const ParserX en, de({.messages = messagesGerman()});
        check(evalMessage(en, "sin()") == "Too few parameters passed to function \"sin\".", "english message");
        check(evalMessage(de, "sin()") == "Der Funktion \"sin\" wurden nicht genug Argumente \u00fcbergeben.",
              "german message");
        check(evalMessage(en, "sin()") == "Too few parameters passed to function \"sin\".", "two languages");
        check(evalMessage(de, "str2double(\"a\")") ==
                  "Die Funktion bzw. der Operator \"str2double\" kann nicht berechnet "
                  "werden: Die Zeichenkette ist keine Zahl.",
              "nested german message");
        check(evalMessage(de, "") == "Unerwartetes Formelende an Position 0.", "german message of an empty expression");
        check(evalMessage(de, "0b100000000000000000000000000000000") == "Die Bin\u00e4rzahl ist zu gro\u00df.",
              "german message of a value reader");

        ParserX p(de);
        check(message([&] { p.DefineConst("pi", 3.0); }) == "Die Konstante \"pi\" ist bereits definiert.",
              "german message of DefineConst");
        check(message([&] { p.DefineFun(new FunStrLen); }) ==
                  "Ein Element mit der Bezeichnung \"strlength\" ist bereits definiert.",
              "german message of DefineFun");
        check(message([&] { p.GetExprVar("1+"); }) == "Unerwartetes Formelende an Position 2.",
              "german message of GetExprVar");
        Program f = p.Compile("\"a\"");
        check(message([&] { f.EvalFloat(); }).starts_with("Der Wert "), "german message of EvalFloat");
        check(message([] { ParserX q({.indexBase = 2, .messages = messagesGerman()}); }) ==
                  "Der erste Index muss 0 oder 1 sein.",
              "german message of the constructor");

        const ParserX es({.messages = messagesSpanish()});
        check(evalMessage(es, "1+") == "Fin inesperado de la expresi\u00f3n en la posici\u00f3n 2.", "spanish message");
        check(evalMessage(es, "str2double(\"a\")") ==
                  "No se puede evaluar la funci\u00f3n o el operador \"str2double\": "
                  "La cadena de texto no es un n\u00famero.",
              "nested spanish message");

        // Your own table, missing texts are English
        static constexpr ErrorMessage messages[] = {{ecMISSING_PARENS, "Parenth\u00e8se manquante."}};
        static_assert(!IsComplete(messages));
        const ParserX fr({.messages = messages});
        check(evalMessage(fr, "(1") == "Parenth\u00e8se manquante.", "own message");
        check(evalMessage(fr, "sin()") == "Too few parameters passed to function \"sin\".", "missing translation");

        // The operator is named, not its operand
        for (const std::string op : {"&", "|", "<<", ">>"})
        {
            const std::string msg = "of function/operator \"" + op + "\" is of type 'f' whereas type 'i' was expected.";
            check(evalMessage(en, ("2.5" + op + "1").c_str()).find("Argument 1 " + msg) != std::string::npos,
                  "first operand of " + op);
            check(evalMessage(en, ("1" + op + "2.5").c_str()).find("Argument 2 " + msg) != std::string::npos,
                  "second operand of " + op);
        }

        // A message of your own callback is not replaced
        check(ParserError("my text").GetMsg() == "my text", "own text");
    }

    Assessment(iNumErr);
    return iNumErr;
}

//---------------------------------------------------------------------------
/** \brief Test operators, assignments and conversions of values and variables. */
int ParserTester::TestValueOprt()
{
    int iNumErr = 0;
    *m_stream << "testing operators of values and variables...";

    const auto check = [&](bool bOk, const std::string &sWhat) {
        ParserTester::c_iCount++;
        if (!bOk)
        {
            *m_stream << "\n  " << sWhat << " failed";
            iNumErr++;
        }
    };
    const auto fails = [](auto fun) {
        try
        {
            fun();
        }
        catch (ParserError &)
        {
            return true;
        }
        catch (MatrixError &)
        {
            return true;
        }
        return false;
    };

    Value matrix(2, 2, 1.);
    matrix.At(0, 1) = 5.;

    // A copy owns its data and starts with a fresh token identity.
    {
        Value original(cmplx_type(1, 2));
        original.SetIdent("original");
        const Value scalar(original);
        original = "text";
        const Value text(original);
        original = matrix;
        Value copy(original);
        original.At(0, 1) = 7.;
        check(scalar.GetComplex() == cmplx_type(1, 2) && scalar.GetIdent().empty(), "copy of a scalar");
        check(text.GetString() == "text", "copy of a string");
        check(copy.At(0, 1).GetFloat() == 5, "copy of a matrix");
    }

    // Values and variables must behave in the same way
    for (bool bVariable : {false, true})
    {
        const std::string sWhat = bVariable ? "variable: " : "value: ";
        Value value;
        Variable variable(&value);
        IValue &val = bVariable ? static_cast<IValue &>(variable) : value;

        val = (int_type)3;
        check(val.GetType() == 'i' && val.GetInteger() == 3, sWhat + "= integer");
        val = 4;
        check(val.GetType() == 'i' && val.GetInteger() == 4, sWhat + "= int");
        val = 5u;
        check(val.GetType() == 'i' && val.GetInteger() == 5, sWhat + "= unsigned");
        val = 2.5;
        check(val.GetType() == 'f' && val.GetFloat() == 2.5, sWhat + "= double");
        val += Value(0.5);
        check(val.GetType() == 'i' && val.GetFloat() == 3, sWhat + "+= double");
        val -= Value(0.5);
        check(val.GetType() == 'f' && val.GetFloat() == 2.5, sWhat + "-= double");
        val *= Value(2.);
        check(val.GetFloat() == 5, sWhat + "*= double");
        val = cmplx_type(1, 2);
        check(val.GetType() == 'c' && val.GetComplex() == cmplx_type(1, 2), sWhat + "= complex");
        val = true;
        check(val.GetType() == 'b' && val.GetBool(), sWhat + "= bool");
        check(fails([&] { val += Value(1.); }) && fails([&] { val -= Value(1.); }) && fails([&] { val *= Value(1.); }),
              sWhat + "bool and number");
        val = std::string("abc");
        val += Value("def");
        check(val.GetType() == 's' && val.GetString() == "abcdef", sWhat + "+= string");
        check(fails([&] { val -= Value("def"); }), sWhat + "-= string");
        val = std::string("xyz");
        check(val.GetString() == "xyz", sWhat + "= string");

        val = matrix.GetMatrix();
        val += matrix;
        check(val.GetType() == 'm' && val.At(0, 1).GetFloat() == 10, sWhat + "+= matrix");
        val -= matrix;
        check(val == matrix, sWhat + "-= matrix");
        val = matrix.GetMatrix();
        check(val == matrix, sWhat + "= matrix");
        check(fails([&] { val += Value(1.); }) && fails([&] { val += Value(3, 3, 1.); }), sWhat + "+= wrong type");
        check(val.At(Value(0.), Value(1.)).GetFloat() == 5, sWhat + "element");
        check(fails([&] { val.At(Value(0.5), Value(0.)); }) && fails([&] { val.At(Value(0.), Value("a")); }) &&
                  fails([&] { val.At(Value(-1.), Value(0.)); }) && fails([&] { val.At(Value(0.), Value(2.)); }) &&
                  fails([&] { val.At(2, 0); }),
              sWhat + "invalid index");

        val = static_cast<const IValue &>(Value(7.));
        check(val.GetFloat() == 7, sWhat + "= IValue");
        check(val.At(0, 0).GetFloat() == 7 && fails([&] { val.At(0, 1); }), sWhat + "element of a number");
        check(fails([&] { val = static_cast<const IValue &>(Value()); }), sWhat + "= void");
    }

    // Integers of any type, sums and differences
    {
        const Value one = 1, two = (short)2, big = std::uint64_t(1) << 63, a = "a", b = "b";
        check(one.GetType() == 'i' && one.GetInteger() == 1 && two.GetInteger() == 2, "integers");
        check(Value(-3).GetInteger() == -3 && Value(0).GetType() == 'i' && Value('m').GetType() == 'm',
              "more integers");
        check(big.GetFloat() == std::pow((float_type)2, 63), "integer exceeding int_type");
        check(one + two == Value(3) && one - two == Value(-1) && two * two == Value(4), "+, - and * of numbers");
        check((a + b).GetString() == "ab" && fails([&] { a - b; }) && fails([&] { one + a; }), "+ and - of strings");
        check((matrix + matrix).At(0, 1).GetFloat() == 10 && matrix - matrix == Value(2, 2, 0.), "+ and - of matrices");
        check(one.GetInteger() == 1 && matrix.At(0, 1).GetFloat() == 5, "operands are not changed");

        ParserX p;
        p.DefineConst("n", 7);
        Program f = p.Compile("n+1");
        check(f.Eval().GetInteger() == 8, "constant defined by an int");
    }

    // The type of a number depends only on its value
    {
        const float_type inf = std::numeric_limits<float_type>::infinity(),
                         nan = std::numeric_limits<float_type>::quiet_NaN();
        const struct
        {
            float_type val;
            char type;
        } tests[] = {{3, 'i'},    {-0.0, 'i'},   {2.5, 'f'}, {1e18, 'i'},
                     {1e19, 'f'}, {-1e300, 'f'}, {inf, 'f'}, {nan, 'f'}};
        for (const auto &[val, type] : tests)
        {
            float_type real = val;
            Value assigned, sum = val, difference = val, scalar;
            assigned = cmplx_type(val, 0);
            sum += Value(0);
            difference -= Value(0);
            scalar.SetScalar(val, false);
            for (const Value &v :
                 {Value(val), Value(cmplx_type(val, 0)), assigned, sum, difference, scalar, Value(Variable(&real))})
            {
                check(v.GetType() == type && v.IsInteger() == (type == 'i'), "type of " + v.ToString());
                check(fails([&] { (void)v.GetInteger(); }) == (type != 'i'), "GetInteger of " + v.ToString());
            }
        }

        check((Value(1e150) * Value(1e150)).GetType() == 'f' && (Value(1e5) * Value(1e5)).GetType() == 'i',
              "type of products");
        check((Value(inf) * Value(-2)).ToString() == "-inf" && Value(2) * Value(inf) == Value(inf),
              "product with infinity");
        check((Value(nan) * Value(1)).GetType() == 'f', "product with Nan");
        check(Value(cmplx_type(1, 2)) * Value(2) == Value(cmplx_type(2, 4)) &&
                  Value(cmplx_type(0, 1)) * Value(cmplx_type(0, 1)) == Value(-1),
              "product of complex numbers");

        for (bool bOptimize : {false, true})
        {
            ParserX p({.optimize = bOptimize});
            for (const char *szExpr : {"1e300", "1e300+1", "-1e300", "1/0", "[1e300 1][0]"})
            {
                Program f = p.Compile(szExpr);
                check(f.Eval().GetType() == 'f', std::string("type of ") + szExpr);
            }
        }
    }

    // Comparisons
    {
        const Value one(1.), two(2.), a("a"), b("b"), yes(true), no(false), none, i(cmplx_type(1, 1));
        check(one == Value(cmplx_type(1, 0)) && one != two && one < two && two > one && one <= one && two >= one,
              "comparing numbers");
        check(a == Value("a") && a != b && a < b && b > a && a <= a && b >= a, "comparing strings");
        check(yes == Value(true) && yes != no && no < yes && yes > no && yes >= yes && no <= yes, "comparing bool");
        check(matrix == Value(matrix) && !(matrix != Value(matrix)) && matrix != Value(2, 2, 1.), "comparing matrices");
        check(i == Value(cmplx_type(1, 1)) && i != Value(cmplx_type(1, 2)), "comparing complex numbers");
        check(!(none == Value()) && none != Value(), "comparing void");
        check(!(one == a) && one != a && fails([&] { (void)(one < a); }) && fails([&] { (void)(a > one); }),
              "comparing different types");
        check(fails([&] { (void)(matrix < matrix); }), "order of matrices");
    }

    // Matrices
    {
        check(fails([] { Matrix(-1, 2); }) && fails([] { Matrix(2, 2, std::vector<float_type>(3)); }) &&
                  fails([] { Matrix(2, 2, std::vector<cmplx_type>(3)); }),
              "invalid matrix dimensions");

        const Matrix a(2, 2, std::vector<float_type>{1, 2, 3, 4}), i(2, 2, std::vector<cmplx_type>{{0, 1}, 0, 0, 1});
        check(a * Matrix(2, 2, std::vector<float_type>{1, 0, 0, 1}) == a, "product of matrices");
        check(!(a == Matrix(2, 1, 1.)) && !(a == i), "different matrices");

        Matrix b(a), c(i);
        b *= Value(2.);
        check(b == a + a, "matrix and number");
        c *= Value(cmplx_type(0, 1));
        check(c.At(0, 0).GetFloat() == -1 && c.At(1, 1).GetImag() == 1, "matrix and complex number");
        c = i;
        c *= Value(2.);
        check(c.At(0, 0).GetImag() == 2, "complex matrix and number");
        c = Matrix(1, 2, true);
        check(fails([&] { c *= Value(3.); }), "matrix of type bool and number");
        check(fails([&] { b.SetElements({0, 1, 2}, Value(2, 1, 1.)); }), "wrong number of elements");
    }

    // Conversions
    {
        const Value number(3.), text("abc"), yes(true), complex(cmplx_type(1, 2));
        check(static_cast<float_type>(number) == 3 && static_cast<int_type>(number) == 3, "conversion to a number");
        check(static_cast<std::string>(text) == "abc" && static_cast<bool>(yes), "conversion to string and bool");
        check(static_cast<cmplx_type>(complex) == cmplx_type(1, 2), "conversion to a complex number");
    }

    // Variables
    {
        Value value = 1.;
        float_type real = 2;
        Variable var(&real), other(&value);
        check(var.GetRealPtr() == &real && var.GetFloat() == 2 && var.IsVariable(), "variable bound to a double");
        var = 3.;
        check(real == 3, "assigning a number");
        check(fails([&] { var = std::string("a"); }) && fails([&] { var = cmplx_type(0, 1); }) &&
                  fails([&] { var = true; }) && real == 3,
              "assigning another type");
        var += Value(1.);
        check(real == 4, "adding a number");
        other = var;
        check(other.GetRealPtr() == &real, "copying the binding");
        other = *&other;
        check(other.GetFloat() == 4, "assigning a variable to itself");
        other.Bind(&value);
        check(other.GetRealPtr() == nullptr && other.GetFloat() == 1, "Bind");
        check(Variable().GetType() == 'v', "unbound variable");
        other = Value("text");
        check(value.GetString() == "text", "assigning a value");
    }

    Assessment(iNumErr);
    return iNumErr;
}

} // namespace mup
