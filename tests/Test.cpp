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
#include "muparserx/Value.h"
#include "../src/operators/OprtBinShortcut.h"
#include "../src/operators/OprtPostfixCommon.h"
#include "../src/functions/FuncStr.h"
#include "../src/operators/IfThenElse.h"
#include "muparserx/MatrixError.h"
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

#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <complex>
#include <limits>
#include <new>

#define MUP_CONST_PI 3.141592653589793238462643
#define MUP_CONST_E 2.718281828459045235360287

using namespace std;

namespace mup
{

//-----------------------------------------------------------------------------------------------
//
// class OprtStrAdd
//
//-----------------------------------------------------------------------------------------------

class DbgSillyAdd : public IOprtBin
{
public:
    DbgSillyAdd()
        : IOprtBin("++", (int)prADD_SUB, oaLEFT)
    {}

    void Eval(ptr_val_type *stack, [[maybe_unused]] int argc, int /*nret*/) override
    {
        assert(argc == 2);
        float_type a = stack[0]->GetFloat();
        float_type b = stack[1]->GetFloat();
        Return(stack, 0, a + b);
    }

    const char *GetDesc() const override { return "internally used operator without special meaning for unit testing"; }

    IToken *Clone() const override { return new DbgSillyAdd(*this); }
};

class FunTest0 : public ICallback
{
public:
    FunTest0()
        : ICallback(cmFUNC, "test0", 0)
    {}

    void Eval(ptr_val_type *stack, int /*a_iArgc*/, int /*nret*/) override { Return(stack, 0, 0.0); }

    const char *GetDesc() const override { return ""; }

    IToken *Clone() const override { return new FunTest0(*this); }
}; // class FunTest0

class FunReturnFalse : public ICallback
{
public:
    FunReturnFalse()
        : ICallback(cmFUNC, "returnFalse", 0)
    {}

    void Eval(ptr_val_type *stack, int /*a_iArgc*/, int /*nret*/) override { Return(stack, 0, false); }

    const char *GetDesc() const override { return ""; }

    IToken *Clone() const override { return new FunReturnFalse(*this); }
}; // class FunTest0

/** \brief Returns more values than it has arguments. */
class FunTestMultiRet : public ICallback
{
public:
    FunTestMultiRet()
        : ICallback(cmFUNC, "multiret", 1, 4)
    {}

    void Eval(ptr_val_type *stack, int /*argc*/, int /*nret*/) override
    {
        float_type v = stack[0]->GetFloat();
        for (int i = 0; i < GetRetc(); ++i)
            Return(stack, i, v + i);
    }

    const char *GetDesc() const override { return ""; }

    IToken *Clone() const override { return new FunTestMultiRet(*this); }
}; // class FunTestMultiRet

/** \brief The return value refers to the content of the stack position it is written to. */
class FunTestFirst : public ICallback
{
public:
    FunTestFirst()
        : ICallback(cmFUNC, "first", 1)
    {}

    void Eval(ptr_val_type *stack, int /*argc*/, int /*nret*/) override { Return(stack, 0, stack[0]->At(0, 0)); }

    const char *GetDesc() const override { return ""; }

    IToken *Clone() const override { return new FunTestFirst(*this); }
}; // class FunTestFirst

int ParserTester::c_iCount = 0;

ParserTester::ParserTester()
    : m_vTestFun()
    , m_stream(&console())
{
    AddTest(&ParserTester::TestParserValue);
    AddTest(&ParserTester::TestUndefVar);
    AddTest(&ParserTester::TestErrorCodes);
    AddTest(&ParserTester::TestEqn);
    AddTest(&ParserTester::TestIfElse);
    AddTest(&ParserTester::TestStringFun);
    AddTest(&ParserTester::TestMatrix);
    AddTest(&ParserTester::TestComplex);
    AddTest(&ParserTester::TestVector);
    AddTest(&ParserTester::TestBinOp);
    AddTest(&ParserTester::TestPostfix);
    AddTest(&ParserTester::TestInfix);
    AddTest(&ParserTester::TestMultiArg);
    AddTest(&ParserTester::TestMatrixSyntax);
    AddTest(&ParserTester::TestMultiAssign);
    AddTest(&ParserTester::TestRange);
    AddTest(&ParserTester::TestElementwise);
    AddTest(&ParserTester::TestVectorFun);
    AddTest(&ParserTester::TestLogic);
    AddTest(&ParserTester::TestLinAlg);
    AddTest(&ParserTester::TestEmptyMatrix);
    AddTest(&ParserTester::TestMatrixStorage);
    AddTest(&ParserTester::TestIndexStyle);
    AddTest(&ParserTester::TestOptimizer);
    AddTest(&ParserTester::TestRealProgram);
    AddTest(&ParserTester::TestScript);
    AddTest(&ParserTester::TestValReader);
    AddTest(&ParserTester::TestIssueReports);
    AddTest(&ParserTester::TestMuparser);
    AddTest(&ParserTester::TestInterface);
    AddTest(&ParserTester::TestValueOprt);
    AddTest(&ParserTester::TestFunctions);
    AddTest(&ParserTester::TestJit);

    ParserTester::c_iCount = 0;
}

//---------------------------------------------------------------------------
int ParserTester::TestIssueReports()
{
    int iNumErr = 0;
    *m_stream << "testing github issue reports...";

    // Github: Issue 55
    iNumErr += ThrowTest("[0,[0]]*[0,[0]]*[,[0]]*[0,[0]0,[0]]*[0,[0]]*[,[0]]*[0]*[000]", ecUNEXPECTED_COMMA);

    // Github: Issue 56
    iNumErr += ThrowTest("0M(,1)(0/1M(0M)M)", ecUNEXPECTED_PARENS);

    // Github Issue 57:
    iNumErr += ThrowTest("[?[[[[:44", ecUNEXPECTED_CONDITIONAL);

    // Github Issue 60
    iNumErr += ThrowTest("0<01?1=:1", ecMISPLACED_COLON);
    iNumErr += ThrowTest("0<01?1<:1", ecMISPLACED_COLON);
    iNumErr += ThrowTest("0<01?1>:1", ecMISPLACED_COLON);
    iNumErr += ThrowTest("0<01?1-:1", ecMISPLACED_COLON);
    iNumErr += ThrowTest("0<01?1-:1", ecMISPLACED_COLON);
    iNumErr += ThrowTest("0<01?1-:1", ecMISPLACED_COLON);
    iNumErr += ThrowTest("0<01?1-:1", ecMISPLACED_COLON);
    iNumErr += ThrowTest("0<01?1-:1", ecMISPLACED_COLON);
    iNumErr += ThrowTest("0<01?1+:1", ecMISPLACED_COLON);
    iNumErr += ThrowTest("0<01?1*:1", ecMISPLACED_COLON);
    iNumErr += ThrowTest("0<01?1/:1", ecMISPLACED_COLON);
    iNumErr += ThrowTest("0<01?1&:1", ecMISPLACED_COLON);
    iNumErr += ThrowTest("0<01?1<<:1", ecMISPLACED_COLON);
    iNumErr += ThrowTest("0<01?1>>:1", ecMISPLACED_COLON);
    iNumErr += ThrowTest("[ ? 0 : 7m]-[7, -00007m]-[7M]", ecUNEXPECTED_CONDITIONAL);
    iNumErr += ThrowTest("[ [ [ ? 2 ], 7:2 ]*7m ]", ecUNEXPECTED_CONDITIONAL);

    // Not too happy about the undefined code, but better than a crash of an assertion at runtime
    iNumErr += ThrowTest("[0<0?0,0:0<0]", ecUNEXPECTED_COMMA);

    // Github Issue 63
    iNumErr += ThrowTest("0<0-0--eye()", ecINVALID_NUMBER_OF_PARAMETERS);

    // Github Issue 115
    iNumErr += EqnTest("organisation==\"ACME\"", true, true);

    Assessment(iNumErr);
    return iNumErr;
}

//---------------------------------------------------------------------------
int ParserTester::TestUndefVar()
{
    int iNumErr = 0;
    *m_stream << "testing implicit definition of undefined variables...";

    // Test 1: No variables defined, test detection of undefined variables
    {
        ParserX p;
        p.SetExpr("a+b+c+d");
        const mup::var_maptype &expr_var = p.GetExprVar();
        const mup::var_maptype &var = p.GetVar();

        // The expression contains 4 undefined variables
        if (expr_var.size() != 4)
            iNumErr++;

        // There are no variables defined
        if (var.size() != 0)
            iNumErr++;
    }

    // Test 2: Variables were defined explicitely, test detection of variables
    {
        ParserX p;

        // Now define the variables and perform the check again
        Value vVarVal[] = {1.0, 2.0, 3.0, 4.0};
        p.DefineVar("a", Variable(&vVarVal[0]));
        p.DefineVar("b", Variable(&vVarVal[1]));
        p.DefineVar("c", Variable(&vVarVal[2]));
        p.DefineVar("d", Variable(&vVarVal[3]));

        p.SetExpr("a+b+c+d");
        const mup::var_maptype &expr_var = p.GetExprVar();
        const mup::var_maptype &var = p.GetVar();

        // The expression contains 4 undefined variables
        if (expr_var.size() != 4)
            iNumErr++;

        // There are no variables defined
        if (var.size() != 4)
            iNumErr++;
    }

    // Test 3: Variables were defined implicitels, test detection of undefined variables
    {
        ParserX p({.autoCreateVar = true});

        // Now define the variables and perform the check again

        p.SetExpr("a+b+c+d");
        const mup::var_maptype &expr_var = p.GetExprVar();
        const mup::var_maptype &var = p.GetVar();

        // The expression contains 4 undefined variables
        if (expr_var.size() != 4)
            iNumErr++;

        // There are no variables defined
        if (var.size() != 4)
            iNumErr++;
    }

    Assessment(iNumErr);
    return iNumErr;
}

//---------------------------------------------------------------------------
int ParserTester::TestMatrix()
{
    int iNumErr = 0;
    *m_stream << "testing matrix calculations...";
    m_bMatlabIndex = true;

    Value unity(3, 3, 0);
    unity.At(0, 0) = 1.0;
    unity.At(1, 1) = 1.0;
    unity.At(2, 2) = 1.0;

    Value va(3, 0);
    va.At(0) = 1.0;
    va.At(1) = 2.0;
    va.At(2) = 3.0;

    Value m1_plus_m2(3, 3, 0);
    m1_plus_m2.At(0, 0) = 2.0;
    m1_plus_m2.At(0, 1) = 2.0;
    m1_plus_m2.At(0, 2) = 3.0;
    m1_plus_m2.At(1, 0) = 4.0;
    m1_plus_m2.At(1, 1) = 6.0;
    m1_plus_m2.At(1, 2) = 6.0;
    m1_plus_m2.At(2, 0) = 7.0;
    m1_plus_m2.At(2, 1) = 8.0;
    m1_plus_m2.At(2, 2) = 10.0;

    Value m2_minus_m1(3, 3, 0);
    m2_minus_m1.At(0, 0) = 0.0;
    m2_minus_m1.At(0, 1) = 2.0;
    m2_minus_m1.At(0, 2) = 3.0;
    m2_minus_m1.At(1, 0) = 4.0;
    m2_minus_m1.At(1, 1) = 4.0;
    m2_minus_m1.At(1, 2) = 6.0;
    m2_minus_m1.At(2, 0) = 7.0;
    m2_minus_m1.At(2, 1) = 8.0;
    m2_minus_m1.At(2, 2) = 8.0;

    Value m2_times_10(3, 3, 0);
    m2_times_10.At(0, 0) = 10.0;
    m2_times_10.At(0, 1) = 20.0;
    m2_times_10.At(0, 2) = 30.0;
    m2_times_10.At(1, 0) = 40.0;
    m2_times_10.At(1, 1) = 50.0;
    m2_times_10.At(1, 2) = 60.0;
    m2_times_10.At(2, 0) = 70.0;
    m2_times_10.At(2, 1) = 80.0;
    m2_times_10.At(2, 2) = 90.0;

    Value va_times_vb_transp(3, 3, 0);
    va_times_vb_transp.At(0, 0) = 4.0;
    va_times_vb_transp.At(0, 1) = 3.0;
    va_times_vb_transp.At(0, 2) = 2.0;
    va_times_vb_transp.At(1, 0) = 8.0;
    va_times_vb_transp.At(1, 1) = 6.0;
    va_times_vb_transp.At(1, 2) = 4.0;
    va_times_vb_transp.At(2, 0) = 12.0;
    va_times_vb_transp.At(2, 1) = 9.0;
    va_times_vb_transp.At(2, 2) = 6.0;

    Value size_3x6(1, 2, 0);
    size_3x6.At(0, 0) = 3.0;
    size_3x6.At(0, 1) = 6.0;

    Value size_3x3(1, 2, 0);
    size_3x3.At(0, 0) = 3.0;
    size_3x3.At(0, 1) = 3.0;

    Value size_3x1(1, 2, 0);
    size_3x1.At(0, 0) = 3.0;
    size_3x1.At(0, 1) = 1.0;

    Value size_1x3(1, 2, 0);
    size_1x3.At(0, 0) = 1.0;
    size_1x3.At(0, 1) = 3.0;

    // Check matrix dimension mismatch error
    iNumErr += ThrowTest("\"hallo\"+m1", ecEVAL);
    iNumErr += ThrowTest("m1+\"hallo\"", ecEVAL);
    iNumErr += ThrowTest("va+m1", ecMATRIX_DIMENSION_MISMATCH);
    iNumErr += ThrowTest("m1+va", ecMATRIX_DIMENSION_MISMATCH);
    iNumErr += ThrowTest("va-m1", ecMATRIX_DIMENSION_MISMATCH);
    iNumErr += ThrowTest("m1-va", ecMATRIX_DIMENSION_MISMATCH);
    iNumErr += ThrowTest("va*m1", ecMATRIX_DIMENSION_MISMATCH);
    iNumErr += ThrowTest("va+eye(2)", ecMATRIX_DIMENSION_MISMATCH);

    // Issue 63:
    iNumErr += ThrowTest("0-0-eye()", ecINVALID_NUMBER_OF_PARAMETERS);

    iNumErr += ThrowTest("m1(2,3,4)", ecINDEX_DIMENSION);
    iNumErr += ThrowTest(
        "va(2,3)",
        ecINDEX_OUT_OF_BOUNDS); // va has 1 column, 3 rows -> the coulumn index is referencing the third column
    iNumErr += ThrowTest("va(,1)", ecUNEXPECTED_COMMA);
    iNumErr += ThrowTest("va([1)", ecUNEXPECTED_PARENS);
    iNumErr += ThrowTest("[,1]", ecUNEXPECTED_COMMA);

    // sample expressions
    iNumErr += EqnTest("m1", unity, true);
    iNumErr += EqnTest("m1*m1", unity, true);
    iNumErr += EqnTest("m1+m2", m1_plus_m2, true);
    iNumErr += EqnTest("m2-m1", m2_minus_m1, true);
    iNumErr += EqnTest("10*m2", m2_times_10, true);
    iNumErr += EqnTest("m2*10", m2_times_10, true);
    iNumErr += EqnTest("5*m2*b", m2_times_10, true);
    iNumErr += EqnTest("b*m2*5", m2_times_10, true);
    iNumErr += EqnTest("m1*va", va, true);

    // ones
    Value ones_3(3, 1.0);
    Value ones_3x3(3, 3, 1.0);
    iNumErr += ThrowTest("ones(1,2,3)", ecINVALID_NUMBER_OF_PARAMETERS);
    iNumErr += ThrowTest("ones()", ecINVALID_NUMBER_OF_PARAMETERS);
    iNumErr += EqnTest("ones(1,1)", 1.0, true);
    iNumErr += EqnTest("ones(1)", 1.0, true);
    iNumErr += EqnTest("ones(3,3)", ones_3x3, true);
    iNumErr += EqnTest("ones(3,1)", ones_3, true);
    iNumErr += EqnTest("ones(3)", ones_3x3, true);

    iNumErr += EqnTest("size(ones(3,3))", size_3x3, true); // check return value dimension
    iNumErr += EqnTest("size(ones(1,3))", size_1x3, true); // check return value dimension
    iNumErr += EqnTest("size(ones(3,1))", size_3x1, true); // check return value dimension
    iNumErr += EqnTest("size(ones(3))", size_3x3, true);   // check return value dimension

    // zeros
    iNumErr += ThrowTest("zeros()", ecINVALID_NUMBER_OF_PARAMETERS);
    iNumErr += EqnTest("size(zeros(3,3))", size_3x3, true); // check return value dimension
    iNumErr += EqnTest("size(zeros(1,3))", size_1x3, true); // check return value dimension
    iNumErr += EqnTest("size(zeros(3,1))", size_3x1, true); // check return value dimension
    iNumErr += EqnTest("size(zeros(3))", size_3x3, true);   // check return value dimension

    // eye
    iNumErr += ThrowTest("eye()", ecINVALID_NUMBER_OF_PARAMETERS);
    iNumErr += EqnTest("size(eye(3,3))", size_3x3, true); // check return value dimension
    iNumErr += EqnTest("size(eye(1,3))", size_1x3, true); // check return value dimension
    iNumErr += EqnTest("size(eye(3,1))", size_3x1, true); // check return value dimension
    iNumErr += EqnTest("size(eye(3))", size_3x3, true);   // check return value dimension

    iNumErr += EqnTest("size(eye(3,6))", size_3x6, true); // check return value dimension

    // rand
    iNumErr += ThrowTest("rand(1,2,3)", ecINVALID_NUMBER_OF_PARAMETERS);
    iNumErr += ThrowTest("rand(-1)", ecMATRIX_DIMENSION_MISMATCH);
    iNumErr += ThrowTest("rand(1e5,1e5)", ecEVAL);
    iNumErr += ThrowTest("rand(\"a\")", ecEVAL);
    iNumErr += EqnTest("size(rand(3))", size_3x3, true);
    iNumErr += EqnTest("size(rand(1,3))", size_1x3, true);
    iNumErr += EqnTest("size(rand(3,1))", size_3x1, true);
    iNumErr += EqnTest("size(rand(1))", Value(1, 2, 1.0), true);
    iNumErr += EqnTest("a>0 && rand()<1 && rand()>=0", true, true);
    iNumErr += EqnTest("min(rand(1,10000))>=0 && max(rand(10000,1))<1", true, true);
    iNumErr += EqnTest("abs(sum(rand(1,90000))/90000-0.5)<0.02", true, true);
    iNumErr += EqnTest("rand()==rand()", false, true);
    iNumErr += EqnTest("rand()-rand()==0", false, true);
    iNumErr += EqnTest("rand(1)==rand(1)", false, true);
    for (const char *szExpr : {"rand()", "1+rand()*2", "rand(1)", "sum(rand(1,3))", "a+rand()"})
    {
        // Each evaluation returns another number
        ParserTester::c_iCount++;
        Value a = 1.0;
        ParserX p;
        p.DefineVar("a", Variable(&a));
        p.SetExpr(szExpr);
        const float_type r1 = p.EvalFloat(), r2 = p.EvalFloat(), r3 = p.EvalFloat();
        if (r1 == r2 || r2 == r3 || r1 == r3)
        {
            *m_stream << "\n  " << szExpr << " returns the same number again";
            iNumErr++;
        }
    }

    // invalid dimensions and indices
    iNumErr += ThrowTest("zeros(-1)", ecMATRIX_DIMENSION_MISMATCH);
    iNumErr += ThrowTest("eye(65537)", ecEVAL);
    iNumErr += ThrowTest("eye(4294967297)", ecEVAL);
    iNumErr += ThrowTest("zeros(3,3)(4294967297,1)", ecINDEX_OUT_OF_BOUNDS);

    // transposition
    iNumErr += EqnTest("va'*vb", 16.0, true);
    iNumErr += EqnTest("2*va'*vb", 32.0, true);
    iNumErr += EqnTest("va*vb'", va_times_vb_transp, true);

    // index operator
    // erster index: Zeilenindex, zweiter index: Spaltenindex
    iNumErr += EqnTest("va(1)", 1.0, true);
    iNumErr += EqnTest("va(2)", 2.0, true);
    iNumErr += EqnTest("va(3)", 3.0, true);
    // Use two dimensional index operator on a vector
    iNumErr += EqnTest("va(1,1)", 1.0, true);
    iNumErr += EqnTest("va(2,1)", 2.0, true);
    iNumErr += EqnTest("va(3,1)", 3.0, true);

    // Now test the same with a transposed vector:
    iNumErr += EqnTest("va'(1)", 1.0, true);
    iNumErr += EqnTest("va'(2)", 2.0, true);
    iNumErr += EqnTest("va'(3)", 3.0, true);
    // Use two dimensional index operator on a vector
    iNumErr += EqnTest("va'(1,1)", 1.0, true);
    iNumErr += EqnTest("va'(1,2)", 2.0, true);
    iNumErr += EqnTest("va'(1,3)", 3.0, true);
    iNumErr += EqnTest("(va')(1,3)", 3.0, true); // <- Index operator after closing bracket is ok

    // vector creation
    iNumErr += EqnTest("[1,2,3]'", va, true);
    iNumErr += EqnTest("[a,2,3]'", va, true); // that was an actual bug: variable a was overwritten

    // assignment to element:
    iNumErr += ThrowTest("va'(1)=123", ecASSIGNMENT_TO_VALUE);

    // Matrices with a single element are numbers
    iNumErr += EqnTest("zeros(1,1)+zeros(1)", 0., true);
    iNumErr += EqnTest("ones(1,1)+eye(1)", 2., true);
    iNumErr += EqnTest("2\\4", 2., true);
    iNumErr += EqnTest("(1+1i)\\(2+2i)", 2., true);

    // Invalid arguments and mixed types
    iNumErr += ThrowTest("ones(1,2,3)", ecINVALID_NUMBER_OF_PARAMETERS);
    iNumErr += ThrowTest("zeros()", ecINVALID_NUMBER_OF_PARAMETERS);
    iNumErr += ThrowTest("eye(1,2,3)", ecINVALID_NUMBER_OF_PARAMETERS);
    iNumErr += ThrowTest("size(1,2,3)", ecINVALID_NUMBER_OF_PARAMETERS);
    iNumErr += ThrowTest("(float)[1 2]", ecEVAL);
    iNumErr += ThrowTest("(int)\"a\"", ecEVAL);
    iNumErr += ThrowTest("[1 \"a\"]*2", ecEVAL);
    iNumErr += ThrowTest("pol2cart(\"a\",1)", ecEVAL);
    iNumErr += ThrowTest("va(1 end)", ecUNEXPECTED_VAL, 5);
    iNumErr += EqnTest("([1i \"a\"]')(1)", cmplx_type(0, -1), true);
    iNumErr += EqnTest("[1i 2]*[3;4i]", cmplx_type(0, 11), true);
    iNumErr += EqnTest("sum([1 true]*2)", 4., true);
    iNumErr += EqnTest("([1i true]')(1)", cmplx_type(0, -1), true, -1);

    Assessment(iNumErr);
    return iNumErr;
}

//---------------------------------------------------------------------------
int ParserTester::TestComplex()
{
    int iNumErr = 0;
    *m_stream << "testing complex calculations...";

    // complex numbers
    // ca=1+i, cb=2+3i, cc=3+4i
    iNumErr += EqnTest("ca==1+i", true, true);

    // The imaginary part counts on both sides
    iNumErr += EqnTest("1==1+2*i", false, true);
    iNumErr += EqnTest("1+2*i==1", false, true);
    iNumErr += EqnTest("1!=1+2*i", true, true);
    iNumErr += EqnTest("1+2*i!=1", true, true);
    iNumErr += EqnTest("1==1+0*i", true, true);
    iNumErr += EqnTest("1!=1+0*i", false, true);
    iNumErr += EqnTest("1==ca", false, true);
    iNumErr += EqnTest("1!=ca", true, true);
    iNumErr += EqnTest("ca==ca", true, true);
    iNumErr += EqnTest("ca!=1+i", false, true);
    iNumErr += EqnTest("ca!=ca", false, true);
    iNumErr += EqnTest("ca!=cb", true, true);
    iNumErr += EqnTest("ca!=va", matrix_type(3, Value(true)), true);
    iNumErr += EqnTest("ca==va", matrix_type(3, Value(false)), true);

    // When comparing complex number Matlab/Octave compare only the real part
    // I'll do the same...
    iNumErr += EqnTest("ca<10+i", true, true);
    iNumErr += EqnTest("ca>10+i", false, true);
    iNumErr += EqnTest("ca<=10+i", true, true);
    iNumErr += EqnTest("ca>=10+i", false, true);
    iNumErr += EqnTest("ca<=1", true, true);
    iNumErr += EqnTest("ca>=1", true, true);

    // Issue #107 (https://github.com/beltoforion/muparserx/issues/107)
    iNumErr += EqnTest("cb*=cc", cmplx_type(-6, 17), true, 2, true);

    // complex numbers
    iNumErr += EqnTest("i*i", -1.0, true, 0);
    iNumErr += EqnTest("1i", cmplx_type(0, 1), true, 0);
    iNumErr += EqnTest("norm(3+4i)", 5.0, true, 0);
    iNumErr += EqnTest("norm(4i+3)", 5.0, true, 0);
    iNumErr += EqnTest("norm(3i+4)", 5.0, true, 0);
    iNumErr += EqnTest("real(4.1i+3.1)", (float_type)3.1, true, 0);
    iNumErr += EqnTest("imag(3.1i+4.1)", (float_type)3.1, true, 0);
    iNumErr += EqnTest("real(3.1)", (float_type)3.1, true, 0);
    iNumErr += EqnTest("imag(2.1i)", (float_type)2.1, true, 0);
    iNumErr += EqnTest("-(4i+5)", cmplx_type(-5, -4), true, 0);
    iNumErr += EqnTest("sqrt(-1)", cmplx_type(0, 1), true, 0);
    iNumErr += EqnTest("(-1)^0.5", cmplx_type(0, 1), true, 0);
    iNumErr += EqnTest("(-3)^(4/3)", std::pow(cmplx_type(-3, 0), cmplx_type(4.0 / 3, 0)), true, 0);

    // Issue 41:  Complex pow of small numbers zeros out the imaginary part
    // (Issue 41)
    iNumErr += EqnTest("(1e-15 + 1e-15*i) ^ 2", std::pow(cmplx_type(1e-15, 1e-15), 2), true, 0);

    iNumErr += EqnTest("sqrt(i*i)", cmplx_type(0, 1), true, 0);
    iNumErr += EqnTest("sqrt(f)", cmplx_type(0, 1), true, 1);
    iNumErr += EqnTest("sqrt(2-3)", cmplx_type(0, 1), true, 0);
    iNumErr += EqnTest("sqrt(a-b)", cmplx_type(0, 1), true, 2);
    iNumErr += EqnTest("sqrt((2-3))", cmplx_type(0, 1), true, 0);
    iNumErr += EqnTest("sqrt((a-b))", cmplx_type(0, 1), true, 2);
    iNumErr += EqnTest("sqrt(-(1))", cmplx_type(0, 1), true, 0);
    iNumErr += EqnTest("sqrt((-1))", cmplx_type(0, 1), true, 0);
    iNumErr += EqnTest("sqrt(-(-1))", cmplx_type(1, 0), true, 0);
    iNumErr += EqnTest("sqrt(1)", cmplx_type(1, 0), true, 0);
    iNumErr += EqnTest("a=1+2i", cmplx_type(1, 2), true, 1);
    iNumErr += EqnTest("-(1+2i)", cmplx_type(-1, -2), true, 0);
    iNumErr += EqnTest("-(-1-2i)", cmplx_type(1, 2), true, 0);
    iNumErr += EqnTest("a*i", cmplx_type(0, 1), true, 1);
    iNumErr += EqnTest("-(a+b*i)", cmplx_type(-1, -2), true, 2);
    iNumErr += EqnTest("-(-a-b*i)", cmplx_type(1, 2), true, 2);
    iNumErr += EqnTest("(2+4i)*(8-6i)", cmplx_type(40, 20), true, 0);

    // Issue 17:  Wrong result on complex power.
    iNumErr += EqnTest("(-0.27 + 0.66*i)^2", cmplx_type(-0.3627, -0.3564), true, 0);
    iNumErr += EqnTest("(-1+5i)^2", cmplx_type(-24, -10), true, 0);

    iNumErr += EqnTest("c=(a=1+2i)", cmplx_type(1, 2), true, 2);

    // pow returns the exact result for real numbers, like the operator ^
    iNumErr += EqnTest("pow(2,3)==8", true, true, 0);
    iNumErr += EqnTest("pow(-2,3)==-8", true, true, 0);
    iNumErr += EqnTest("pow(0,0)", 1.0, true, 0);
    iNumErr += EqnTest("pow(-1,0.5)", cmplx_type(0, 1), true, 0);
    iNumErr += EqnTest("pow(1+i,2)", cmplx_type(0, 2), true, 0);

    // The imaginary part of a negative number is not a negative zero
    iNumErr += EqnTest("1/imag(-3)>0", true, true, 0);
    iNumErr += EqnTest("1/imag(-a)>0", true, true, 1);

    Assessment(iNumErr);
    return iNumErr;
}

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
int ParserTester::TestErrorCodes()
{
    int iNumErr = 0;
    *m_stream << "testing error codes...";

    iNumErr += ThrowTest("a,b", ecUNEXPECTED_COMMA);
    iNumErr += ThrowTest("(a,b)", ecUNEXPECTED_COMMA);
    iNumErr += ThrowTest("((a,b))", ecUNEXPECTED_COMMA);
    iNumErr += ThrowTest("2*1,2", ecUNEXPECTED_COMMA);
    iNumErr += ThrowTest("sin(1,2)", ecTOO_MANY_PARAMS);

    // Invalid expression
    // Issue 20
    iNumErr += ThrowTest(" ", ecUNEXPECTED_EOF);

    iNumErr += ThrowTest("sin(nonexistent_var)", ecUNASSIGNABLE_TOKEN, 4, "nonexistent_var");

    // Invalid function argument types
    iNumErr += ThrowTest("sin(\"test\")", ecEVAL, 0);
    iNumErr += ThrowTest("max(1, \"test\")", ecEVAL, 0);
    iNumErr += ThrowTest("max(1,sin(8), \"t\")", ecEVAL, 0);
    iNumErr += ThrowTest("str2double(sin(3.14))", ecEVAL, 0);

    // Invalid unary operator argument types
    iNumErr += ThrowTest("\"test\"!", ecEVAL, 6); // (the factorial can only be applied to integers)
    iNumErr += ThrowTest("(1+3i)/(8*9i)+\"hallo\"", ecEVAL);
    iNumErr += ThrowTest("(1+3i)/(8*9i)-\"hallo\"", ecEVAL);
    iNumErr += ThrowTest("(1+3i)/(8*9i)*\"hallo\"", ecEVAL);
    iNumErr += ThrowTest("(1+3i)/(8*9i)/\"hallo\"", ecEVAL);

    // Type conflicts in binary operators
    iNumErr += ThrowTest("\"test\" // 8", ecEVAL, 7);
    iNumErr += ThrowTest("8//\"test\"", ecEVAL, 1);
    iNumErr += ThrowTest("5//8", ecEVAL, 1);
    iNumErr += ThrowTest("\"t\"//sin(8)", ecEVAL, 3);
    iNumErr += ThrowTest("sin(8)//\"t\"", ecEVAL, 6);

    // Unexpected end of expression
    iNumErr += ThrowTest("3+", ecUNEXPECTED_EOF);
    iNumErr += ThrowTest("8*", ecUNEXPECTED_EOF);
    iNumErr += ThrowTest("3+(", ecUNEXPECTED_EOF);
    iNumErr += ThrowTest("3+sin", ecUNEXPECTED_EOF);
    iNumErr += ThrowTest("(2+", ecUNEXPECTED_EOF);

    iNumErr += ThrowTest("3+)", ecUNEXPECTED_PARENS);
    iNumErr += ThrowTest("3)", ecUNEXPECTED_PARENS);
    iNumErr += ThrowTest("(3))", ecUNEXPECTED_PARENS);
    iNumErr += ThrowTest("()", ecUNEXPECTED_PARENS);
    iNumErr += ThrowTest("(2+)", ecUNEXPECTED_PARENS);
    iNumErr += ThrowTest("sin(cos)", ecUNEXPECTED_PARENS);
    iNumErr += ThrowTest("sin(())", ecUNEXPECTED_PARENS);
    iNumErr += ThrowTest("sin()", ecTOO_FEW_PARAMS);
    iNumErr += ThrowTest("sin)", ecUNEXPECTED_PARENS);
    iNumErr += ThrowTest("pi)", ecUNEXPECTED_PARENS);
    iNumErr += ThrowTest("a)", ecUNEXPECTED_PARENS);
    iNumErr += ThrowTest("2(-m)", ecUNEXPECTED_PARENS);
    iNumErr += ThrowTest("2(m)", ecUNEXPECTED_PARENS);

    iNumErr += ThrowTest("(1+2", ecMISSING_PARENS);
    iNumErr += ThrowTest("((3)", ecMISSING_PARENS);
    iNumErr += ThrowTest("(1,2)", ecUNEXPECTED_COMMA, 2);
    iNumErr += ThrowTest("1+(2,3)*max(4,5)", ecUNEXPECTED_COMMA, 4);
    iNumErr += ThrowTest("sin((1,2))", ecUNEXPECTED_COMMA, 6);

    // The second operand of && and || must be boolean too
    iNumErr += ThrowTest("true && 1", ecTYPE_CONFLICT);
    iNumErr += ThrowTest("false || 1", ecTYPE_CONFLICT);
    iNumErr += EqnTest("false && 1", false, true);

    // Strings are not numbers, matrices must not be too large
    for (const char *szExpr :
         {"\"abc\"^2", "2^\"abc\"", "\"abc\"\\2", "sqrt(\"abc\")", "sin(\"abc\")", "exp(\"abc\")", "pow(\"abc\",2)",
          "str2double(\"abc\")", "str2double(\"\")", "ones(1,2e8)", "1:2e9", "(1:20000)'*(1:20000)"})
    {
        for (unsigned package : {pckALL_COMPLEX, pckALL_NON_COMPLEX})
        {
            ParserX p(Options(package));
            p.SetExpr(szExpr);
            ParserTester::c_iCount++;
            try
            {
                Value result = p.Eval();
                *m_stream << "\n  " << szExpr << " must be an error but returned " << result;
                iNumErr++;
            }
            catch (ParserError &)
            {}
        }
    }

    // Error messages must name the operator and the argument that caused the error
    const char *szMsg[][2] = {
        {"true*2", "Argument 1 of function/operator \"*\" is of type 'b' whereas type 'f' was expected."},
        {"2*true", "Argument 2 of function/operator \"*\" is of type 'b' whereas type 'f' was expected."},
        {"7>\"a\"", "Argument 2 of function/operator \">\" is of type 's' whereas type 'i' was expected."},
        {"\"a\"<7", "Argument 1 of function/operator \"<\" is of type 's' whereas type 'i' was expected."},
        {"[true]>=1", "Argument 1 of function/operator \">=\" is of type 'b' whereas type 'i' was expected."},
        {"[true false]+[true false]",
         "Argument 1 of function/operator \"+\" is of type 'b' whereas type 'f' was expected."},
    };

    for (const auto &sz : szMsg)
    {
        ParserX p;
        p.SetExpr(sz[0]);
        ParserTester::c_iCount++;
        std::string sMsg;
        try
        {
            p.Eval();
        }
        catch (ParserError &e)
        {
            sMsg = e.GetMsg();
        }

        if (sMsg.find(sz[1]) == std::string::npos)
        {
            *m_stream << "\n  " << sz[0] << ": unexpected error message: " << sMsg;
            iNumErr++;
        }
    }

    iNumErr += EqnTest("1:1/0:5", (float_type)1.0, true);
    for (const char *szExpr :
         {"1755! == 1/0", "1e10! == 1/0", "1e18! == 1/0", "1e19! == 1/0", "1e300! == 1/0", "(1/0)! == 1/0"})
        iNumErr += EqnTest(szExpr, true, true);

    iNumErr += ThrowTest("2.5!", ecEVAL);
    iNumErr += ThrowTest("(0/0)!", ecEVAL);
    iNumErr += ThrowTest("(-1e19)!", ecDOMAIN_ERROR);
    iNumErr += EqnTest("170! < 1/0", true, true);
    iNumErr += EqnTest("0b11k+0x10k", (float_type)19000.0, true);
    iNumErr += EqnTest("str2double(\"2.5\")", (float_type)2.5, true);

    // The behaviour in the next function depends on whether
    // implicit variable creation is allowed or not. (momentarily its active)
    iNumErr += ThrowTest("5z)", ecUNASSIGNABLE_TOKEN);
    iNumErr += ThrowTest("sin(3)xyz", ecUNASSIGNABLE_TOKEN);
    iNumErr += ThrowTest("5t6", ecUNASSIGNABLE_TOKEN);
    iNumErr += ThrowTest("5 t 6", ecUNASSIGNABLE_TOKEN);
    iNumErr += ThrowTest("ksdfj", ecUNASSIGNABLE_TOKEN);
    iNumErr += ThrowTest("-m", ecUNASSIGNABLE_TOKEN);
    iNumErr += ThrowTest("m4", ecUNASSIGNABLE_TOKEN);
    iNumErr += ThrowTest("sin(m)", ecUNASSIGNABLE_TOKEN);
    iNumErr += ThrowTest("m m", ecUNASSIGNABLE_TOKEN);
    iNumErr += ThrowTest("m(8)", ecUNASSIGNABLE_TOKEN);
    iNumErr += ThrowTest("4 + m", ecUNASSIGNABLE_TOKEN);

    // unexpected operator
    iNumErr += ThrowTest("5+*3)", ecUNEXPECTED_OPERATOR);

    // unexpected comma (used without a function)
    iNumErr += ThrowTest(",3", ecUNEXPECTED_COMMA);
    iNumErr += ThrowTest("sin(,sin(8))", ecUNEXPECTED_COMMA);

    // unexpected variable
    iNumErr += ThrowTest("a _xxx_ b", ecUNASSIGNABLE_TOKEN, 2); // if a variable factory is installed ecUNEXPECTED_VAR

    iNumErr += ThrowTest("sin(3)cos(3)", ecUNEXPECTED_FUN);
    iNumErr += ThrowTest("sin(3)3", ecUNEXPECTED_VAL);
    iNumErr += ThrowTest("sin(3)+", ecUNEXPECTED_EOF);

    // value recognition
    iNumErr += ThrowTest("0x", ecUNASSIGNABLE_TOKEN);   // incomplete hex value
    iNumErr += ThrowTest("1+0x", ecUNASSIGNABLE_TOKEN); // incomplete hex value
    iNumErr += ThrowTest("a+0x", ecUNASSIGNABLE_TOKEN); // incomplete hex value
    iNumErr += ThrowTest("5*0x+2", ecUNASSIGNABLE_TOKEN);
    iNumErr += ThrowTest("0x-1", ecUNASSIGNABLE_TOKEN);
    iNumErr += ThrowTest("0x 5", ecUNASSIGNABLE_TOKEN);
    iNumErr += ThrowTest("0x0x5", ecUNASSIGNABLE_TOKEN);

    // index operator
    iNumErr += ThrowTest(
        "3![1]", ecINDEX_OUT_OF_BOUNDS); // Indexing a scalar is ok, but this index is out of bounds (0 would be ok)
    iNumErr += ThrowTest("min(3,]", ecUNEXPECTED_SQR_BRACKET);
    iNumErr += ThrowTest("sin(]", ecUNEXPECTED_SQR_BRACKET);
    iNumErr += ThrowTest("va()", ecUNEXPECTED_PARENS);
    iNumErr += ThrowTest("3+]", ecUNEXPECTED_SQR_BRACKET);
    iNumErr += ThrowTest("sin[a)", ecUNEXPECTED_SQR_BRACKET);
    iNumErr += ThrowTest("1+[8", ecMISSING_SQR_BRACKET);
    iNumErr += ThrowTest("1[8]", ecUNEXPECTED_SQR_BRACKET);
    iNumErr += ThrowTest("1]", ecUNEXPECTED_SQR_BRACKET);
    iNumErr += ThrowTest("]1", ecUNEXPECTED_SQR_BRACKET);
    iNumErr += ThrowTest("va[3]", ecINDEX_OUT_OF_BOUNDS);
    iNumErr += ThrowTest("va(1)", ecUNEXPECTED_PARENS);

    // test for #117
    iNumErr += ThrowTest("returnFalse()==0", ecEVAL);

    Assessment(iNumErr);
    return iNumErr;
}

//---------------------------------------------------------------------------
int ParserTester::TestStringFun()
{
    int iNumErr = 0;
    *m_stream << "testing string functions...";

    // escape sequences
    iNumErr +=
        EqnTest("\"\\\"quoted_string\\\"\"", "\"quoted_string\"", true); // "\"quoted_string\"" -> "quoted_string"
    iNumErr += EqnTest("\"\\\"\\\"\"", "\"\"", true);                    // "\"\""              -> ""
    iNumErr += EqnTest("\"\\\\\"", "\\", true); // "\\"                -> \     (single backslash)

    // String functions
    iNumErr += EqnTest("strlength(\"12345\")", 5.0, true);

    // Strings are encoded in UTF-8
    iNumErr += EqnTest("strlength(\"Gr\u00f6\u00dfe \u20ac\U0001F600\")", 8.0, true);
    iNumErr += EqnTest("format(\"%3s|%-3s|%.1s|%.0s|\", \"\u00e4\", \"\u00f6\", \"\u00fc\u00fc\", \"\u00fc\")",
                       "  \u00e4|\u00f6  |\u00fc||", true);
    iNumErr += ThrowTest("\u00f6", ecUNASSIGNABLE_TOKEN);
    iNumErr += EqnTest("upper(\"gr\u00f6\u00dfe\")", "GR\u00f6\u00dfE", true);
    iNumErr += EqnTest("\"\u00e4\"//\"b\"==\"\u00e4b\"", true, true);
    iNumErr += EqnTest("strlength(upper(\"abcde\"))", 5.0, true);
    // Numbers beyond 64 bit
    iNumErr += EqnTest("(int)1e300", 1e300, true);
    iNumErr += EqnTest("(int)-1e300", -1e300, true);
    iNumErr += EqnTest("(int)-2.7", -2.0, true);

    iNumErr += EqnTest("sin(0)+(float)strlength(\"12345\")", (float_type)5.0, true);
    iNumErr += EqnTest("10*(float)strlength(upper(\"12345\"))", (float_type)50.0, true);
    iNumErr += EqnTest("\"hello \"//\"world\"", std::string("hello world"), true);
    iNumErr += EqnTest("upper(\"hello \")//\"world\"", std::string("HELLO world"), true);
    iNumErr += EqnTest("\"hello \"//upper(\"world\")//\" !!!\"", std::string("hello WORLD !!!"), true);

    // Formatted output
    const char *szFormat[][2] = {
        {"format(\"abc\")", "abc"},
        {"format(\"\")", ""},
        {"format(\"100%%\")", "100%"},
        {"format(\"%d: %.2f\", 1, 2.5)", "1: 2.50"},
        {"format(\"%5d|%-5d|%05d|%+d\", 42, 42, 42, 42)", "   42|42   |00042|+42"},
        {"format(\"%i %u %x %X %#x %o\", -3, 3, 255, 255, 255, 8)", "-3 3 ff FF 0xff 10"},
        {"format(\"%e %G\", 1500, 0.5)", "1.500000e+03 0.5"},
        {"format(\"%8.3f|%-8.1f|\", pi, 2)", "   3.142|2.0     |"},
        {"format(\"%.f %.0f\", 2.6, 2.6)", "3 3"},
        {"format(\"%#d\", 5)", "5"},
        {"format(\"%s|%5s|%-5s|%.2s\", \"abc\", \"abc\", \"abc\", \"abc\")", "abc|  abc|abc  |ab"},
        {"format(\"%s %s %s %s\", 2.5, true, 1+2i, [1 2;3 4])", "2.5 true 1+2i [1, 2; 3, 4]"},
        {"format(\"%s\", \"%d %n\")", "%d %n"},
        {"format(\"%d\", 2^53)", "9007199254740992"},
        {"format(\"%d\\n\", 5)", "5\n"},
        {"upper(format(\"%x\", 171))//\"h\"", "ABh"},
    };

    for (const auto &sz : szFormat)
        iNumErr += EqnTest(sz[0], std::string(sz[1]), true);

    iNumErr += EqnTest("strlength(format(\"%999.999f\", 1e300))", (float_type)1301.0, true);
    iNumErr += ThrowTest("format()", ecTOO_FEW_PARAMS);
    for (const char *szExpr : {"format(5)",
                               "format(\"%d\")",
                               "format(\"%d\", 1, 2)",
                               "format(\"a\", 1)",
                               "format(\"%d\", 2.5)",
                               "format(\"%d\", 1e19)",
                               "format(\"%d\", \"a\")",
                               "format(\"%f\", 1+2i)",
                               "format(\"%f\", [1 2])",
                               "format(\"%d\", true)",
                               "format(\"%\", 1)",
                               "format(\"%5\", 1)",
                               "format(\"%5.\", 1)",
                               "format(\"%n\", 1)",
                               "format(\"%p\", 1)",
                               "format(\"%c\", 1)",
                               "format(\"%ld\", 1)",
                               "format(\"%*d\", 1, 2)",
                               "format(\"%1000d\", 1)",
                               "format(\"%.99999999999f\", 1)",
                               "format(\"%2$d\", 1, 2)"})
        iNumErr += ThrowTest(szExpr, ecEVAL);

    // Escape sequences and conversion of the case
    iNumErr += EqnTest("lower(\"ABc\")", "abc", true);
    iNumErr += EqnTest(R"("a\tb\r")", "a\tb\r", true);
    iNumErr += ThrowTest(R"("a\xb")", ecUNKNOWN_ESCAPE_SEQUENCE);
    iNumErr += ThrowTest(R"(strlength("abc\"))", ecUNTERMINATED_STRING);
    iNumErr += ThrowTest("\"abc", ecUNTERMINATED_STRING);

    Assessment(iNumErr);

    return iNumErr;
}

//---------------------------------------------------------------------------
/** \brief A user defined postfix operator. */
class OprtScale : public IOprtPostfix
{
public:
    OprtScale(const char *szIdent, float_type factor)
        : IOprtPostfix(szIdent)
        , m_factor(factor)
    {}

    void Eval(ptr_val_type *stack, int, int) override { Return(stack, 0, stack[0]->GetFloat() * m_factor); }
    const char *GetDesc() const override { return ""; }
    IToken *Clone() const override { return new OprtScale(*this); }

private:
    float_type m_factor;
};

//---------------------------------------------------------------------------
int ParserTester::TestPostfix()
{
    int iNumErr = 0;
    *m_stream << "testing postfix operators...";

    // application
    iNumErr += EqnTest("1n", (float_type)1e-9, true);
    iNumErr += EqnTest("8n", (float_type)8e-9, true);
    iNumErr += EqnTest("8n", (float_type)123.0, false);
    iNumErr += EqnTest("3m+5", (float_type)5.003, true);
    iNumErr += EqnTest("1000m", (float_type)1.0, true);
    iNumErr += EqnTest("2.5k", (float_type)2500, true);
    iNumErr += EqnTest(".5M", (float_type)5e5, true);
    iNumErr += EqnTest("1e3G", (float_type)1e12, true);
    iNumErr += EqnTest("3u*1M", (float_type)3.0, true);
    iNumErr += EqnTest("[1k 2k][1]", (float_type)2000, true);
    iNumErr += ThrowTest("1000 m", ecUNASSIGNABLE_TOKEN);
    iNumErr += ThrowTest("(a)m", ecUNASSIGNABLE_TOKEN);
    iNumErr += ThrowTest("pi k", ecUNASSIGNABLE_TOKEN);
    iNumErr += ThrowTest("5k2", ecUNASSIGNABLE_TOKEN);
    iNumErr += ThrowTest("5km", ecUNASSIGNABLE_TOKEN);

    // The prefixes are not reserved
    for (const char *szName : {"n", "u", "m", "k", "M", "G"})
    {
        c_iCount += 2;
        try
        {
            Value val((float_type)7);
            ParserX p;
            p.DefineVar(szName, Variable(&val));
            p.SetExpr(std::string(szName) + "+1k");
            if (p.Eval().GetFloat() != 1007)
                iNumErr++;

            // Without the package this is just a number followed by a name
            ParserX p2(pckALL_COMPLEX & ~pckUNIT);
            p2.SetExpr(std::string("5") + szName);
            p2.Eval();
            iNumErr++;
        }
        catch (ParserError &e)
        {
            if (e.GetCode() != ecUNASSIGNABLE_TOKEN)
                iNumErr++;
        }
    }

    iNumErr += EqnTest("-2m", (float_type)-2e-3, true);
    iNumErr += EqnTest("a++b", 3.0, true);
    iNumErr += EqnTest("a ++ b", 3.0, true);
    iNumErr += EqnTest("1++2", 3.0, true);
    iNumErr += EqnTest("1 ++ 2", 3.0, true);
    // some incorrect results
    iNumErr += EqnTest("1000m", (float_type)0.1, false);
    // Issue #134: overlapping postfix operators in either registration order.
    for (bool longerFirst : {false, true})
    {
        ParserX p(pckCOMMON | pckNON_COMPLEX);
        TokenPtr<IOprtPostfix> m(new OprtScale("m", 1e-3)), mm(new OprtScale("mm", 1e3));
        p.DefinePostfixOprt(longerFirst ? mm : m);
        p.DefinePostfixOprt(longerFirst ? m : mm);

        p.SetExpr("1mm");
        if (p.Eval().GetFloat() != 1000.)
            iNumErr++;

        p.SetExpr("1000m+3mm+5");
        if (p.Eval().GetFloat() != 3006.)
            iNumErr++;

        p.SetExpr("1mmx");
        try
        {
            p.Eval();
            iNumErr++;
        }
        catch (ParserError &e)
        {
            if (e.GetCode() != ecUNASSIGNABLE_TOKEN || e.GetPos() != 3 || e.GetContext().Ident != "x")
                iNumErr++;
        }
        c_iCount += 3;
    }

    // factorial operator
    iNumErr += EqnTest("5!", 120.0, true);
    iNumErr += EqnTest("-5!", -120.0, true);
    iNumErr += ThrowTest("(-5)!", ecDOMAIN_ERROR);

    // Special tests for systems not supporting IEEE 754
    if (!std::numeric_limits<float_type>::is_iec559)
    {
        iNumErr += ThrowTest("123456!", ecOVERFLOW);
    }

    Assessment(iNumErr);
    return iNumErr;
}

//---------------------------------------------------------------------------
int ParserTester::TestInfix()
{
    int iNumErr = 0;
    *m_stream << "testing infix operators...";

    float_type a = 1;
    float_type b = 2;

    iNumErr += EqnTest("-1", (float_type)-1.0, true);
    iNumErr += EqnTest("-(-1)", (float_type)1.0, true);
    iNumErr += EqnTest("-(-1)*2", (float_type)2.0, true);
    iNumErr += EqnTest("-(-2)*sqrt(4)", (float_type)4.0, true);
    iNumErr += EqnTest("-a", -a, true);
    iNumErr += EqnTest("-(a)", -(a), true);
    iNumErr += EqnTest("-(-a)", -(-a), true);
    iNumErr += EqnTest("-(-a)*2", -(-a) * 2, true);
    iNumErr += EqnTest("-(8)", (float_type)-8.0, true);
    iNumErr += EqnTest("-8", (float_type)-8.0, true);
    iNumErr += EqnTest("-(2+1)", (float_type)-3.0, true);
    iNumErr += EqnTest("-sin(8)", (float_type)-0.989358, true);
    iNumErr += EqnTest("-sin(8)", (float_type)0.989358, false);
    iNumErr += EqnTest("3-(-a)", (float_type)4.0, true);
    iNumErr += EqnTest("3--a", (float_type)4.0, true);
    iNumErr += EqnTest("2++4", (float_type)6.0, true);
    iNumErr += EqnTest("--1", (float_type)1.0, true);

    // sign precedence
    // Issue 14
    iNumErr += EqnTest("-3^2", -9.0, true);
    iNumErr += EqnTest("-b^2^3-b^8", -std::pow(b, std::pow(2.0, 3.0)) - std::pow(b, 8), true);

    Assessment(iNumErr);
    return iNumErr;
}

//---------------------------------------------------------------------------
int ParserTester::TestMultiArg()
{
    int iNumErr = 0;
    *m_stream << "testing multiarg functions...";

    // Multiarg functions being called without any parameters
    iNumErr += ThrowTest("min()", ecTOO_FEW_PARAMS);
    iNumErr += ThrowTest("max()", ecTOO_FEW_PARAMS);
    iNumErr += ThrowTest("sum()", ecTOO_FEW_PARAMS);

    // application
    iNumErr += EqnTest("max(1,8,9,(int)6)", (float_type)9.0, true);
    iNumErr += EqnTest("max((int)6, 1+2, 4, -9)", (float_type)6.0, true);
    iNumErr += EqnTest("min((int)6, 1+2, 4, -9)", (float_type)-9.0, true);

    //
    iNumErr += EqnTest("a=test0()", (float_type)0, true);
    iNumErr += EqnTest("b=a+test0()", (float_type)1, true);

    // Functions with more return values than arguments: only the first value is used,
    // a variable used as argument must not be modified
    iNumErr += EqnTest("multiret(a)", (float_type)1.0, true);
    iNumErr += EqnTest("multiret(b)*10+b", (float_type)22.0, true);
    iNumErr += EqnTest("a+b*multiret(c)", (float_type)7.0, true);
    iNumErr += EqnTest("sum(a,b,multiret(multiret(c)),a)", (float_type)7.0, true);
    iNumErr += EqnTest("va[multiret(a)-1]", (float_type)1.0, true);

    // Return value refers to the stack position it is written to
    iNumErr += EqnTest("first(m2)", (float_type)1.0, true);
    iNumErr += EqnTest("first(m2*2)", (float_type)2.0, true);
    iNumErr += EqnTest("first(va[2])+va[2]", (float_type)6.0, true);

    // added as response to this bugreport:
    // (Issue 1)
    // cause of the error: Function tokens were not cloned in the tokenreader when beeing found.
    //                     a pointer to the one and only function onject was returned instead
    //                     consequently the argument counter was overwritten by the second function call
    //                     causing an assertion later on.
    iNumErr += EqnTest("sum(1,2)/sum(3,4)", (float_type)0.428571, true);
    iNumErr += EqnTest("3/sum(3,4,5)", (float_type)0.25, true);
    iNumErr += EqnTest("sum(3)/sum(3,4,5)", (float_type)0.25, true);
    iNumErr += EqnTest("sum(3)+sum(3,4,5)", (float_type)15, true);
    iNumErr += EqnTest("sum(1,2)/sum(3,4,5)", (float_type)0.25, true);

    Assessment(iNumErr);
    return iNumErr;
}

//---------------------------------------------------------------------------
int ParserTester::TestVector()
{
    int iNumErr = 0;
    *m_stream << "testing vector operations...";
    m_bMatlabIndex = true;

    // Vector operations
    iNumErr += ThrowTest("va+vc", ecMATRIX_DIMENSION_MISMATCH);     // fail: vectors of different size
    iNumErr += ThrowTest("va-vc", ecMATRIX_DIMENSION_MISMATCH);     // fail: vectors of different size
    iNumErr += ThrowTest("va*vc", ecMATRIX_DIMENSION_MISMATCH);     // fail: vectors of different size
    iNumErr += ThrowTest("va*vb", ecMATRIX_DIMENSION_MISMATCH);     // fail: matrix dimension mismatch
    iNumErr += ThrowTest("va*va", ecMATRIX_DIMENSION_MISMATCH);     // fail: matrix dimension mismatch
    iNumErr += ThrowTest("(va*vb)*b", ecMATRIX_DIMENSION_MISMATCH); // fail: matrix dimension mismatch
    iNumErr += ThrowTest("va(1.23)", ecTYPE_CONFLICT_IDX, 7);       // fail: float value used as index
    iNumErr += ThrowTest("va(sin(8))", ecTYPE_CONFLICT_IDX, 9);     // fail: float value used as index
    iNumErr += ThrowTest("va(-1)", ecINDEX_OUT_OF_BOUNDS);          // fail: negative value used as an index
    iNumErr += ThrowTest("va(c+1)", ecINDEX_OUT_OF_BOUNDS);
    iNumErr += ThrowTest("va((4))", ecINDEX_OUT_OF_BOUNDS);
    iNumErr += ThrowTest(
        "a(2)", ecINDEX_OUT_OF_BOUNDS); // indexing a scalar is ok, but this index is out of bounds (1 would be ok...)
    iNumErr += ThrowTest("va(1", ecMISSING_PARENS);
    iNumErr += ThrowTest("va(1)]", ecUNEXPECTED_SQR_BRACKET);

    Value v(3, 0);
    v.At(0) = (float_type)5.0;
    v.At(1) = (float_type)5.0;
    v.At(2) = (float_type)5.0;
    iNumErr += EqnTest("va+vb", v, true);

    v.At(0) = (float_type)5.0;
    v.At(1) = (float_type)5.0;
    v.At(2) = (float_type)6.0;
    iNumErr += EqnTest("va+vb", v, false);

    v.At(0) = (float_type)-1.0;
    v.At(1) = (float_type)-2.0;
    v.At(2) = (float_type)-3.0;
    iNumErr += EqnTest("-va", v, true);

    iNumErr += EqnTest("numel(va+vb)", 3.0, true);
    iNumErr += EqnTest("numel(va-vb)", 3.0, true);

    iNumErr += EqnTest("vb(va(1))", 4.0, true);
    iNumErr += EqnTest("m1(1,1)+m1(2,2)+m1(3,3)", 3.0, true);
    iNumErr += EqnTest("vb(m1(1,1))", 4.0, true);

    iNumErr += EqnTest("m1(1,1)=2", 2.0, true);
    iNumErr += EqnTest("m1(2,2)=2", 2.0, true);
    iNumErr += EqnTest("m1(3,3)=2", 2.0, true);
    iNumErr += EqnTest("va(1)=12.3", (float_type)12.3, true);
    iNumErr += EqnTest("va(2)=12.3", (float_type)12.3, true);
    iNumErr += EqnTest("va(3)=12.3", (float_type)12.3, true);

    iNumErr += EqnTest("va(1)", 1.0, true);
    iNumErr += EqnTest("va(2)", 2.0, true);
    iNumErr += EqnTest("va(3)", 3.0, true);
    iNumErr += EqnTest("(va(3))", 3.0, true);
    iNumErr += EqnTest("va(a)", 1.0, true);
    iNumErr += EqnTest("(va(a))", 1.0, true);
    iNumErr += EqnTest("va(b)", 2.0, true);
    iNumErr += EqnTest("va((3))", 3.0, true);
    iNumErr += EqnTest("va(-(-3))", 3.0, true);
    iNumErr += EqnTest("(va((3)))", 3.0, true);
    iNumErr += EqnTest("(va(-(-3)))", 3.0, true);
    iNumErr += EqnTest("va(1+1)", 2.0, true);
    iNumErr += EqnTest("va((int)sin(8)+1)", 1.0, true);

    iNumErr += EqnTest("va(3)+4", 7.0, true);
    iNumErr += EqnTest("4+va(3)", 7.0, true);
    iNumErr += EqnTest("va(3)*4", 12.0, true);
    iNumErr += EqnTest("4*va(3)", 12.0, true);
    iNumErr += EqnTest("va(3)+a", 4.0, true);
    iNumErr += EqnTest("a+va(3)", 4.0, true);
    iNumErr += EqnTest("va(3)*b", 6.0, true);
    iNumErr += EqnTest("b*va(3)", 6.0, true);

    // Issue 68 (and related issues):
    iNumErr += EqnTest("(abs(-3)+2)>=min(6,5)", true, true);
    iNumErr += EqnTest("(abs(-3))>abs(2)", true, true);
    iNumErr += EqnTest("min(1,2,-3)>-4", true, true);
    iNumErr += EqnTest("(abs(-3))>-2", true, true);
    iNumErr += EqnTest("abs(-3)>abs(2)", true, true);

    // Issue 42:
    // (Issue 42)
    v.At(0) = (float_type)1.0;
    v.At(1) = (float_type)0.0;
    v.At(2) = (float_type)0.0;
    iNumErr += EqnTest("[1,0,0]'", v, true);
    iNumErr += EqnTest("[(1),0,0]'", v, true);

    Assessment(iNumErr);
    return iNumErr;
}

//---------------------------------------------------------------------------
int ParserTester::TestMatrixSyntax()
{
    int iNumErr = 0;
    *m_stream << "testing matrix syntax...";
    m_bMatlabIndex = true;

    Value size_1x2(1, 2, 1.0);
    size_1x2.At(0, 1) = (float_type)2.0;

    Value row(1, 3, 0.0), col(3, 0.0), m(2, 2, 0.0), wide(2, 4, 0.0), tall(4, 2, 0.0);
    for (int i = 0; i < 3; ++i)
    {
        row.At(0, i) = (float_type)(i + 1);
        col.At(i) = (float_type)(i + 1);
    }

    for (int y = 0; y < 2; ++y)
    {
        for (int x = 0; x < 2; ++x)
        {
            float_type v = (float_type)(2 * y + x + 1);
            m.At(y, x) = v;
            wide.At(y, x) = v;
            wide.At(y, x + 2) = v;
            tall.At(y, x) = v;
            tall.At(y + 2, x) = v;
        }
    }

    // matrix literals
    iNumErr += EqnTest("[1,2,3]", row, true);
    iNumErr += EqnTest("[1;2;3]", col, true);
    iNumErr += EqnTest("[1;2;3]", row, false);
    iNumErr += EqnTest("[1,2;3,4]", m, true);
    iNumErr += EqnTest("[1,2;3,5]", m, false);
    iNumErr += EqnTest(" [ a , b ; c , 4 ] ", m, true);
    iNumErr += EqnTest("[1,2;3,4]'", m, false);
    iNumErr += EqnTest("[1,3;2,4]'", m, true);
    iNumErr += EqnTest("[a>b ? 5 : 1, max(1,2); sum(1,2), 4]", m, true);

    // concatenation
    iNumErr += EqnTest("[[1,2],3]", row, true);
    iNumErr += EqnTest("[[1,2];[3,4]]", m, true);
    iNumErr += EqnTest("[[1;3],[2;4]]", m, true);
    iNumErr += EqnTest("[[1,2;3,4],[1,2;3,4]]", wide, true);
    iNumErr += EqnTest("[[1,2;3,4];[1,2;3,4]]", tall, true);
    iNumErr += EqnTest("[va]", col, true);
    iNumErr += ThrowTest("[1,2;3]", ecMATRIX_DIMENSION_MISMATCH);
    iNumErr += ThrowTest("[va,1]", ecMATRIX_DIMENSION_MISMATCH);
    iNumErr += ThrowTest("[va;[1,2]]", ecMATRIX_DIMENSION_MISMATCH);

    // matrices with a single element are scalars
    iNumErr += EqnTest("[5]", (float_type)5.0, true);
    iNumErr += EqnTest("[[5]]+1", (float_type)6.0, true);
    iNumErr += EqnTest("[\"abc\"]", "abc", true);
    iNumErr += EqnTest("eye(1)+1", (float_type)2.0, true);
    iNumErr += EqnTest("eye(1)==1", true, true);

    // syntax errors
    iNumErr += ThrowTest("[1,]", ecUNEXPECTED_SQR_BRACKET);
    iNumErr += ThrowTest("[1,2;]", ecUNEXPECTED_SQR_BRACKET);
    iNumErr += ThrowTest("[1,2", ecMISSING_SQR_BRACKET);
    iNumErr += ThrowTest("[1,2\n3,4]", ecMISSING_SQR_BRACKET);
    iNumErr += ThrowTest("[1,2)", ecUNEXPECTED_PARENS);
    iNumErr += ThrowTest("(1,2]", ecUNEXPECTED_SQR_BRACKET);
    iNumErr += ThrowTest("[;1]", ecUNASSIGNABLE_TOKEN);
    iNumErr += ThrowTest("[1;;2]", ecUNASSIGNABLE_TOKEN);
    iNumErr += EqnTest("1;2", 2.0, true);
    iNumErr += ThrowTest("[max(1;2)]", ecMISSING_PARENS);
    iNumErr += ThrowTest("{1,2,3}", ecUNEXPECTED_CURLY_BRACKET);
    iNumErr += ThrowTest("1+{1}", ecUNEXPECTED_CURLY_BRACKET);
    iNumErr += ThrowTest("m1[0,0]", ecUNEXPECTED_SQR_BRACKET);
    iNumErr += ThrowTest("va[0]", ecUNEXPECTED_SQR_BRACKET);
    iNumErr += ThrowTest("va'[0]", ecUNEXPECTED_SQR_BRACKET);
    iNumErr += ThrowTest("(va)[0]", ecUNEXPECTED_SQR_BRACKET);
    iNumErr += ThrowTest("[1,2][0]", ecUNEXPECTED_SQR_BRACKET);

    // whitespace separates elements
    iNumErr += EqnTest("[1 2 3]", row, true);
    iNumErr += EqnTest("[ 1  2   3 ]", row, true);
    iNumErr += EqnTest("[1 2;3 4]", m, true);
    iNumErr += EqnTest("[1 2 ; 3, 4]", m, true);
    iNumErr += EqnTest("[a b c]", row, true);
    iNumErr += EqnTest("[a +b +3]", row, true);
    iNumErr += EqnTest("[a (b) (int)3.1]", row, true);
    iNumErr += EqnTest("[a b' [3]]", row, true);
    iNumErr += EqnTest("[[1 2;3 4] [1 2;3 4]]", wide, true);
    iNumErr += EqnTest("[va(1) va(2) max(1, 3)]", row, true);
    iNumErr += EqnTest("[1 a+1 a + 2]", row, true);
    iNumErr += EqnTest("size([1 -2])", size_1x2, true);
    iNumErr += EqnTest("size([a -b])", size_1x2, true);
    iNumErr += EqnTest("size([a' -b'])", size_1x2, true);
    iNumErr += EqnTest("size([\"x\" \"y\"])", size_1x2, true);
    iNumErr += EqnTest("size([a .5])", size_1x2, true);
    iNumErr += EqnTest("[1 -2](2)", (float_type)-2.0, true);
    iNumErr += EqnTest("[a (1)](2)", (float_type)1.0, true);
    iNumErr += EqnTest("[a == 1]", true, true);
    iNumErr += EqnTest("[a ==1]", true, true);
    iNumErr += EqnTest("[true and false]", false, true);
    iNumErr += EqnTest("[true && false]", false, true);
    iNumErr += EqnTest("[a > b ? 1 : 2]", (float_type)2.0, true);
    iNumErr += EqnTest("[a - -b]", (float_type)3.0, true);
    iNumErr += EqnTest("[va ; 4](4)", (float_type)4.0, true);

    // whitespace not separating elements
    iNumErr += EqnTest("[1-2]", (float_type)-1.0, true);
    iNumErr += EqnTest("[1 - 2]", (float_type)-1.0, true);
    iNumErr += EqnTest("[1- 2]", (float_type)-1.0, true);
    iNumErr += EqnTest("[(1 -2)]", (float_type)-1.0, true);
    iNumErr += EqnTest("[max(1 -2, 0)]", (float_type)0.0, true);
    iNumErr += EqnTest("[1 *2]", (float_type)2.0, true);
    iNumErr += EqnTest("[-1, -2, 0]", Value(1, 3, 0.0), false);
    iNumErr += EqnTest("[ -1, +2, -3]", row, false);
    iNumErr += EqnTest("1 -2", (float_type)-1.0, true);
    iNumErr += EqnTest("va (1)", (float_type)1.0, true);
    iNumErr += ThrowTest("(1 2)", ecUNEXPECTED_VAL);
    iNumErr += ThrowTest("[(1 2)]", ecUNEXPECTED_VAL);
    iNumErr += ThrowTest("[1 2;3]", ecMATRIX_DIMENSION_MISMATCH);
    iNumErr += ThrowTest("[sin (1)]", ecUNEXPECTED_PARENS);
    iNumErr += ThrowTest("[va ']", ecUNEXPECTED_OPERATOR);

    // index operator
    iNumErr += EqnTest("m2(1,1)", (float_type)1.0, true);
    iNumErr += EqnTest("m2(2,3)", (float_type)6.0, true);
    iNumErr += EqnTest("m2'(2,3)", (float_type)8.0, true);
    iNumErr += EqnTest("(m2')(2,3)", (float_type)8.0, true);
    iNumErr += EqnTest("[1,2,3](2)", (float_type)2.0, true);
    iNumErr += EqnTest("[1,2;3,4](2,1)", (float_type)3.0, true);
    iNumErr += EqnTest("a(1)", (float_type)1.0, true);
    iNumErr += EqnTest("m2(1,2)=7", (float_type)7.0, true);
    iNumErr += ThrowTest("m2(0,1)", ecINDEX_OUT_OF_BOUNDS);
    iNumErr += ThrowTest("m2(1,0)", ecINDEX_OUT_OF_BOUNDS);
    iNumErr += ThrowTest("m2(1,4)", ecINDEX_OUT_OF_BOUNDS);
    iNumErr += ThrowTest("m2(1,4)=1", ecINDEX_OUT_OF_BOUNDS);
    iNumErr += ThrowTest("m2(1,1)=[1,2,3]", ecMATRIX_DIMENSION_MISMATCH);
    iNumErr += ThrowTest("5(1)", ecUNEXPECTED_PARENS);

    // reserved name, name conflicts and misspelled functions
    iNumErr += ThrowTest("end", ecUNASSIGNABLE_TOKEN);
    iNumErr += ThrowTest("max(end)", ecUNASSIGNABLE_TOKEN);
    for (int i = 0; i < 6; ++i)
    {
        EErrorCodes expected = ecUNASSIGNABLE_TOKEN;
        ErrorContext err;
        Value v((float_type)1.0);
        ParserX p({.autoCreateVar = true});
        ParserTester::c_iCount++;

        try
        {
            switch (i)
            {
            case 0:
                expected = ecINVALID_NAME;
                p.DefineVar("end", Variable(&v));
                break;
            case 1:
                expected = ecINVALID_NAME;
                p.DefineConst("end", v);
                break;
            case 2:
                p.SetExpr("end=1");
                p.Eval();
                break;
            case 3:
                p.SetExpr("sinn(1)");
                p.Eval();
                break;
            case 4:
                p.SetExpr("sinn(1)");
                p.GetExprVar();
                break;
            case 5:
                expected = ecFUNOPRT_DEFINED;
                p.DefineVar("first", Variable(&v));
                p.DefineFun(new FunTestFirst);
                break;
            }
        }
        catch (ParserError &e)
        {
            err.Errc = e.GetCode();
        }

        if (err.Errc != expected)
        {
            *m_stream << "\n  name check " << i << " failed";
            iNumErr++;
        }
    }

    // The output can be used as input
    const char *szOut[] = {"[1, 2; 3, 4]", "[1, 2, 3]", "[1; 2; 3]", "[true; \"a\"]"};
    for (const char *sz : szOut)
    {
        ParserX p;
        p.SetExpr(sz);
        ParserTester::c_iCount++;
        if (p.Eval().ToString() != sz)
        {
            *m_stream << "\n  " << sz << " is printed as " << p.Eval().ToString();
            iNumErr++;
        }
    }

    Assessment(iNumErr);
    return iNumErr;
}

//---------------------------------------------------------------------------
int ParserTester::TestMultiAssign()
{
    int iNumErr = 0;
    *m_stream << "testing multiple assignment...";

    // The result is the first value
    iNumErr += EqnTest("[a,b]=multiret(5)", (float_type)5.0, true);
    iNumErr += EqnTest("[a]=multiret(5)", (float_type)5.0, true);
    iNumErr += EqnTest("[a b , c  d ]=multiret(5)\na*1000+b*100+c*10+d", (float_type)5678.0, true);
    iNumErr += EqnTest("[a,b,c,d]=multiret(5)\na*1000+b*100+c*10+d", (float_type)5678.0, true);
    iNumErr += EqnTest(" [ a , b ] = multiret( 5 ) \n a*10+b", (float_type)56.0, true);
    iNumErr += EqnTest("[a,b]=(multiret(5))\na*10+b", (float_type)56.0, true);
    iNumErr += EqnTest("[a,a]=multiret(5)\na", (float_type)6.0, true);
    iNumErr += EqnTest("[va,a]=multiret(5)\nva*10+a", (float_type)56.0, true);
    iNumErr += EqnTest("c=1\n[a,b]=multiret(c)\n[c,d]=multiret(b)\na*1000+b*100+c*10+d", (float_type)1223.0, true);
    // arguments are evaluated before the assignment (a=1, b=2)
    iNumErr += EqnTest("[b,a]=multiret(a)\nb*10+a", (float_type)12.0, true, -1, true);

    // size depends on the number of targets
    Value sz(1, 2, 0.0);
    sz.At(0, 0) = (float_type)2.0;
    sz.At(0, 1) = (float_type)3.0;
    iNumErr += EqnTest("size([1,2,3;4,5,6])", sz, true);
    iNumErr += EqnTest("[a]=size([1,2,3;4,5,6])", sz, true);
    iNumErr += EqnTest("[a,b]=size([1,2,3;4,5,6])\na*10+b", (float_type)23.0, true);

    // A matrix literal followed by a comparison
    iNumErr += EqnTest("[1,2][0]==1", true, true);

    iNumErr += ThrowTest("[a,b,c]=size(m1)", ecMULTI_ASSIGN);
    iNumErr += ThrowTest("[a,b]=sin(1)", ecMULTI_ASSIGN);
    iNumErr += ThrowTest("[a,b]=size(m1)+1", ecMULTI_ASSIGN);
    iNumErr += ThrowTest("[a,b]=1+size(m1)", ecMULTI_ASSIGN);
    iNumErr += ThrowTest("[a,b]=-size(m1)", ecMULTI_ASSIGN);
    iNumErr += ThrowTest("[a,b]=true ? size(m1) : size(m2)", ecMULTI_ASSIGN);
    iNumErr += ThrowTest("[a,b]=[1,2]", ecMULTI_ASSIGN);
    iNumErr += ThrowTest("[a,b]=c", ecMULTI_ASSIGN);
    iNumErr += ThrowTest("[a,b]=c=size(m1)", ecMULTI_ASSIGN);
    iNumErr += ThrowTest("[a,b]=", ecUNEXPECTED_EOF);
    iNumErr += ThrowTest("[a,1]=size(m1)", ecASSIGNMENT_TO_VALUE);
    iNumErr += ThrowTest("[a,m1(1,1)]=size(m1)", ecASSIGNMENT_TO_VALUE);
    iNumErr += ThrowTest("[a;b]=size(m1)", ecASSIGNMENT_TO_VALUE);
    iNumErr += ThrowTest("[a,sin]=size(m1)", ecASSIGNMENT_TO_VALUE);
    iNumErr += ThrowTest("[a,x]=size(m1)", ecASSIGNMENT_TO_VALUE);
    iNumErr += ThrowTest("[]=size(m1)", ecASSIGNMENT_TO_VALUE);

    // Unknown targets are created on demand
    ParserX p({.autoCreateVar = true});
    p.SetExpr("[rows,cols]=size([1,2,3])\nrows*10+cols");
    ParserTester::c_iCount++;
    if (p.GetExprVar().size() != 2 || p.Eval().GetFloat() != 13)
    {
        *m_stream << "\n  creation of target variables failed";
        iNumErr++;
    }

    Assessment(iNumErr);
    return iNumErr;
}

//---------------------------------------------------------------------------
/** \brief Check if two expressions yield the same result, both in the complex and the non-complex package. */
int ParserTester::PairTest(const std::string &a_str, const std::string &a_expected)
{
    int iNumErr = 0;
    for (unsigned package : {pckALL_COMPLEX, pckALL_NON_COMPLEX})
    {
        ParserX p(Options(package));
        Value a((float_type)1), b((float_type)2), c((float_type)3), va(3, 0.0), vb(3, 0.0), m2(3, 3, 0.0),
            m3(2, 2, 0.0);
        for (int i = 0; i < 9; ++i)
            m2.At(i / 3, i % 3) = (float_type)(i + 1);
        for (int i = 0; i < 3; ++i)
        {
            va.At(i) = (float_type)(i + 1);
            vb.At(i) = (float_type)(4 - i);
        }
        for (int i = 0; i < 4; ++i)
            m3.At(i / 2, i % 2) = (float_type)(i + 1);

        p.DefineVar("a", Variable(&a));
        p.DefineVar("b", Variable(&b));
        p.DefineVar("c", Variable(&c));
        p.DefineVar("va", Variable(&va));
        p.DefineVar("vb", Variable(&vb));
        p.DefineVar("m2", Variable(&m2));
        p.DefineVar("m3", Variable(&m3));

        ParserTester::c_iCount++;
        try
        {
            // Evaluate twice, the second time from bytecode
            p.SetExpr(a_expected);
            Value expected = p.Eval();
            p.SetExpr(a_str);
            Value v1 = p.Eval(), v2 = p.Eval();
            if (v1 != expected || v2 != expected)
            {
                *m_stream << "\n  " << a_str << " : " << v1.ToString() << "  Expected: " << expected.ToString();
                iNumErr++;
            }
        }
        catch (ParserError &e)
        {
            *m_stream << "\n  " << a_str << " : " << e.GetMsg();
            iNumErr++;
        }
    }

    return iNumErr;
}

//---------------------------------------------------------------------------
int ParserTester::TestElementwise()
{
    int iNumErr = 0;
    *m_stream << "testing element-wise operations...";
    m_bMatlabIndex = true;

    // Expressions yielding the same result. (m3 = [1 2;3 4], va = [1;2;3], vb = [4;3;2])
    const char *szPairs[][2] = {
        // + - * and signs use all columns
        {"-m3", "[-1 -2;-3 -4]"},
        {"+m3", "m3"},
        {"-(1:3)", "[-1 -2 -3]"},
        {"m3+m3", "[2 4;6 8]"},
        {"m3-m3'", "[0 -1;1 0]"},
        {"m3*m3", "[7 10;15 22]"},
        {"m3*[1;2]", "[5;11]"},
        {"[1 2]*m3", "[7 10]"},
        {"va'*vb", "16"},
        {"va*vb'", "[4 3 2;8 6 4;12 9 6]"},
        {"2*m3", "[2 4;6 8]"},
        {"m3*2", "[2 4;6 8]"},
        // matrix and scalar
        {"m3+1", "[2 3;4 5]"},
        {"1+m3", "[2 3;4 5]"},
        {"m3-1", "[0 1;2 3]"},
        {"1-m3", "[0 -1;-2 -3]"},
        {"m3/2", "[0.5 1;1.5 2]"},
        {"10+2*va", "[12;14;16]"},
        {"(1:3)+a", "[2 3 4]"},
        {"(va-b)/b", "[-0.5;0;0.5]"},
        // matrix power
        {"m3^2", "m3*m3"},
        {"m3^1", "m3"},
        {"m3^0", "eye(2)"},
        {"m3^3", "[37 54;81 118]"},
        {"[1 1;1 0]^10", "[89 55;55 34]"},
        {"[1 1;0 1]^1000000", "[1 1000000;0 1]"},
        {"m2^2", "m2*m2"},
        {"m3^2.^2", "m3^4"},
        {"m3^2*2", "[14 20;30 44]"},
        {"-m3^2", "[-7 -10;-15 -22]"},
        {"m3'^2", "(m3^2)'"},
        {"m3", "[1 2;3 4]"},
        // transpose
        {"m3.'", "[1 3;2 4]"},
        {"m3.'*m3", "m3'*m3"},
        {"m3'.*m3", "[1 6;6 16]"},
        {"m3.'.*m3", "[1 6;6 16]"},
        {"m3.^2.'", "m3.^2"},
        {"[va.' 4]", "[1 2 3 4]"},
        {"a.'+a'", "2"},
        // element-wise operators
        {"m3.*m3", "[1 4;9 16]"},
        {"m3 .* m3", "[1 4;9 16]"},
        {"m3./m3", "ones(2,2)"},
        {"m3.^2", "[1 4;9 16]"},
        {"m3.^m3", "[1 4;27 256]"},
        {"m3./2", "[0.5 1;1.5 2]"},
        {"(1:3).*(4:6)", "[4 10 18]"},
        {"va.*vb", "[4;6;6]"},
        {"3.*4", "12"},
        {"a+b.*c", "7"},
        {"b.*c.^2", "18"},
        {"-va.^2", "[-1;-4;-9]"},
        {"va.*[2;2;2](1)", "[2;4;6]"},
        // the dot is part of the operator, not of the number
        {"2.*m3", "[2 4;6 8]"},
        {"12./m3", "[12 6;4 3]"},
        {"2.^m3", "[2 4;8 16]"},
        {"2.0*m3", "[2 4;6 8]"},
        {"2.5.*m3", "[2.5 5;7.5 10]"},
        {"m3*2.*m3", "[2 8;18 32]"},
        {"1./4", "0.25"},
        {"2.+1", "3"},
        {"1.e1.*2", "20"},
        // whitespace in matrix literals
        {"[a .*b]", "2"},
        {"[a .* b]", "2"},
        {"[a .5]", "[1 0.5]"},
        {"[va.*vb va]", "[4 1;6 2;6 3]"},
        // comparison
        {"va==vb", "[false;false;false]"},
        {"va!=vb", "[true;true;true]"},
        {"m3==m3", "[true true;true true]"},
        {"m3==2", "[false true;false false]"},
        {"2==m3", "[false true;false false]"},
        {"va<vb", "[true;true;false]"},
        {"va>vb", "[false;false;true]"},
        {"va<=2", "[true;true;false]"},
        {"va>=2", "[false;true;true]"},
        {"1:3==2", "[false true false]"},
        {"[\"a\" \"b\"]==\"b\"", "[false true]"},
        // functions
        {"sin(m3)", "[sin(1) sin(2);sin(3) sin(4)]"},
        {"cos(va)", "[cos(1);cos(2);cos(3)]"},
        {"tan(va)", "[tan(1);tan(2);tan(3)]"},
        {"sinh(va)", "[sinh(1);sinh(2);sinh(3)]"},
        {"cosh(va)", "[cosh(1);cosh(2);cosh(3)]"},
        {"tanh(va)", "[tanh(1);tanh(2);tanh(3)]"},
        {"exp(0:1)", "[exp(0) exp(1)]"},
        {"ln(va)", "[ln(1);ln(2);ln(3)]"},
        {"log(va)", "[log(1);log(2);log(3)]"},
        {"log2(va)", "[log2(1);log2(2);log2(3)]"},
        {"log10(va)", "[log10(1);log10(2);log10(3)]"},
        {"sqrt([1 4 9])", "[1 2 3]"},
        {"abs([-1 2;3 -4])", "m3"},
        {"sqrt(va.^2)", "va"},
    };

    for (const auto &sz : szPairs)
        iNumErr += PairTest(sz[0], sz[1]);

    // complex numbers
    iNumErr += EqnTest("real([1+2i 3])(1)", (float_type)1.0, true);
    iNumErr += EqnTest("imag([1+2i 3])(1)", (float_type)2.0, true);
    iNumErr += EqnTest("conj([1+2i 3])(1)", cmplx_type(1, -2), true);
    iNumErr += EqnTest("angle([1 1i])(1)", (float_type)0.0, true);
    iNumErr += EqnTest("sqrt([-4 4])(1)", cmplx_type(0, 2), true);
    iNumErr += EqnTest("sqrt(-[4 4])(1)", cmplx_type(0, 2), true);
    iNumErr += EqnTest("([1 2]+1i)(1)", cmplx_type(1, 1), true);
    iNumErr += EqnTest("([2 4]/1i)(1)", cmplx_type(0, -2), true);
    iNumErr += EqnTest("(-[1+2i 3])(1)", cmplx_type(-1, -2), true);

    iNumErr += EqnTest("([1+2i 3]')(1)", cmplx_type(1, -2), true);
    iNumErr += EqnTest("([1+2i 3].')(1)", cmplx_type(1, 2), true);
    iNumErr += EqnTest("size([1+2i 3]')(1)", (float_type)2.0, true);
    iNumErr += EqnTest("[1+2i 3]*[1+2i 3]'", (float_type)14.0, true);
    iNumErr += EqnTest("ca'", cmplx_type(1, -1), true);
    iNumErr += EqnTest("ca.'", cmplx_type(1, 1), true);
    iNumErr += EqnTest("ca'\nca", cmplx_type(1, 1), true);
    iNumErr += EqnTest("sqrt([-4 4]')(1)", cmplx_type(0, 2), true); // no negative zero
    iNumErr += EqnTest("sqrt((-4)')", cmplx_type(0, 2), true);
    iNumErr += ThrowTest("[va .']", ecUNEXPECTED_OPERATOR);
    iNumErr += EqnTest("([0 1i;1i 0]^2)(1)", (float_type)-1.0, true);
    iNumErr += ThrowTest("va^2", ecMATRIX_DIMENSION_MISMATCH);
    iNumErr += ThrowTest("m1^0.5", ecEVAL);

    // The arguments must not be changed
    iNumErr += EqnTest("sin(va)\nva.*va\n-va\nva==va\nva(3)", (float_type)3.0, true);

    iNumErr += ThrowTest("va.*m1", ecMATRIX_DIMENSION_MISMATCH);
    iNumErr += ThrowTest("va==m1", ecMATRIX_DIMENSION_MISMATCH);
    iNumErr += ThrowTest("va.*[1 2 3]", ecMATRIX_DIMENSION_MISMATCH);
    iNumErr += ThrowTest("va.*\"a\"", ecEVAL);
    iNumErr += ThrowTest(".*va", ecUNEXPECTED_OPERATOR);
    iNumErr += ThrowTest("va.*", ecUNEXPECTED_EOF);

    // Only defined for scalars, unlike the element-wise operators.
    for (unsigned package : {pckALL_COMPLEX, pckALL_NON_COMPLEX})
    {
        for (const char *szExpr : {"x^1.5", "x^(-1)", "x^x", "2^x", "(-2)^x", "2/x", "x/x", "x+=x", "x+=1", "x*=2",
                                   "x/=2", "x&1", "x<<1", "x&&true", "x ? 1 : 2", "(int)x", "x!", "norm(x)"})
        {
            ParserX p(Options(package));
            Value x(2, 2, 1.0);
            p.DefineVar("x", Variable(&x));
            p.SetExpr(szExpr);
            ParserTester::c_iCount++;
            try
            {
                std::string sRes = p.Eval().ToString();
                *m_stream << "\n  Expression failed: " << szExpr << " : " << sRes << " (no exception raised)";
                iNumErr++;
            }
            catch (ParserError &)
            {}
        }
    }

    Assessment(iNumErr);
    return iNumErr;
}

//---------------------------------------------------------------------------
int ParserTester::TestVectorFun()
{
    int iNumErr = 0;
    *m_stream << "testing functions with multiple return values...";
    m_bMatlabIndex = true;

    // (va = [1;2;3], vb = [4;3;2])
    const char *szPairs[][2] = {
        {"max(vb)", "4"},
        {"max(vb')", "4"},
        {"min(vb)", "2"},
        {"max(1:3)+1", "4"},
        {"max(-1e31,-1e32)", "-1e31"},
        {"min(1e31,1e32)", "1e31"},
        {"max(5)", "5"},
        {"sum(vb)", "9"},
        {"sum(1:4)", "10"},
        {"sum(va.*vb)", "16"},
        {"sum(5)", "5"},
        {"sum(1,2,3)", "6"},
        {"sort(vb)", "[2;3;4]"},
        {"sort(vb')", "[2 3 4]"},
        {"sort([3 1 2 1])", "[1 1 2 3]"},
        {"sort(5)", "5"},
        {"vb", "[4;3;2]"},
        {"gcd(12,18)", "6"},
        {"gcd(0,0)", "0"},
        {"gcd(0,-5)", "5"},
        {"gcd(-4,6)", "2"},
        {"gcd(7,1)", "1"},
        {"cart2pol(1,0)", "0"},
        {"pol2cart(0,2)", "2"},
        // a matrix is evaluated by columns
        {"max(m3)", "[3 4]"},
        {"min(m3)", "[1 2]"},
        {"sum(m3)", "[4 6]"},
        {"prod(m3)", "[3 8]"},
        {"mean(m3)", "[2 3]"},
        {"median([1 2;5 3;3 9])", "[3 3]"},
        {"var(m3)", "[2 2]"},
        {"std([1 2;1 2])", "[0 0]"},
        {"sort([3 2;1 4;2 0])", "[1 0;2 2;3 4]"},
        {"cumsum([1 2;3 4;5 6])", "[1 2;4 6;9 12]"},
        {"any(m3>3)", "[false true]"},
        {"all(m3>1)", "[false true]"},
        {"sum(m3>1)", "[1 2]"},
        {"sum(sum(m3))", "10"},
        {"max(ones(2,3)*2)", "[2 2 2]"},
        // several arguments are compared element by element
        {"max(va,2)", "[2;2;3]"},
        {"min(2,va')", "[1 2 2]"},
        {"max(va,vb)", "[4;3;3]"},
        {"max(m3,2,3)", "[3 3;3 4]"},
        // further functions
        {"cumsum(va)", "[1;3;6]"},
        {"cumsum(1:4)", "[1 3 6 10]"},
        {"cumsum(5)", "5"},
        {"cumsum(va>1)", "[0;1;2]"},
        {"find([0 3 0 5])", "[2 4]"},
        {"find(va>1)", "[2;3]"},
        {"find([0 1;1 1])", "[2;3;4]"},
        {"find(7)", "1"},
        {"m3(find(m3>2))", "[3;4]"},
        {"linspace(0,1,5)", "[0 0.25 0.5 0.75 1]"},
        {"linspace(3,1,3)", "[3 2 1]"},
        {"linspace(1,2,1)", "2"},
        {"size(linspace(0,1))", "[1 100]"},
        {"linspace(0,0.3,4)(4)==0.3", "true"},
        {"isinf(1/0)", "true"},
        {"isinf([1 -1/0 0/0])", "[false true false]"},
        {"nchoosek(5,2)", "10"},
        {"nchoosek(5,0)", "1"},
        {"nchoosek(5,5)", "1"},
        {"nchoosek(49,6)", "13983816"},
        {"nchoosek(50,25)", "126410606437752"},
        {"isinf(nchoosek(1e6,5e5))", "true"},
        {"lcm(4,6)", "12"},
        {"lcm(-4,6)", "12"},
        {"lcm(0,6)", "0"},
        {"lcm(0,0)", "0"},
        {"lcm([2 3],4)", "[4 12]"},
        {"gamma(5)", "24"},
        {"gamma([1 2 3 4])", "[1 1 2 6]"},
        {"abs(gamma(0.5)^2-pi)<1e-12", "true"},
        // bits
        {"bitxor(6,3)", "5"},
        {"bitxor([6 5],3)", "[5 6]"},
        {"bitxor(0b1100,0b1010)", "0b0110"},
        {"bitcmp(5)", "-6"},
        {"bitcmp(0)", "-1"},
        {"bitcmp(5)&255", "250"},
        {"bitcmp(bitcmp(77))", "77"},
        {"bitcmp([0 1])", "[-1 -2]"},
    };

    for (const auto &sz : szPairs)
        iNumErr += PairTest(sz[0], sz[1]);

    iNumErr += EqnTest("[a,b]=max([3 9 9 1])\na*10+b", (float_type)92.0, true);
    iNumErr += EqnTest("[a,b]=min([3 1 9 1])\na*10+b", (float_type)12.0, true);
    iNumErr += EqnTest("[a,b]=max(3,9,4)\na*10+b", (float_type)92.0, true);
    iNumErr += EqnTest("[a,b]=max(7)\na*10+b", (float_type)71.0, true);
    iNumErr += EqnTest("[a,b]=sort([30 10 20 10])\na(4)+b(1)*1000+b(2)*100", (float_type)2430.0, true);
    iNumErr += EqnTest("[a,b]=sort([3;1])\n[c,d]=size(b)\nc*10+d", (float_type)21.0, true);
    iNumErr += EqnTest("[a,b]=sort(vb)\nvb(1)*10+a(1)", (float_type)42.0, true);
    iNumErr += EqnTest("[a,b,c]=gcd(12,18)\na*100+b*10+c", (float_type)591.0, true);
    iNumErr += EqnTest("[a,b,c]=gcd(240,-46)\na-(240*b-46*c)", (float_type)0.0, true);
    iNumErr += EqnTest("[a,b,c]=gcd(0,-5)\na+5*c", (float_type)0.0, true);
    iNumErr += EqnTest("[a,b]=cart2pol(3,4)\nb", (float_type)5.0, true);
    iNumErr += EqnTest("[a,b]=cart2pol(-1,0)\na", (float_type)MUP_CONST_PI, true);
    iNumErr += EqnTest("[a,b]=pol2cart(pi/2,2)\nb", (float_type)2.0, true);

    iNumErr += EqnTest("[a,b]=max([1 9;7 2])\na(1)*1000+a(2)*100+b(1)*10+b(2)", (float_type)7921.0, true);
    iNumErr += EqnTest("[a,b]=sort([3 1;1 2])\na(1,1)*1000+a(2,1)*100+b(1,1)*10+b(1,2)", (float_type)1321.0, true);
    iNumErr += EqnTest("[a,b]=find([0 1;1 0])\na(1)*1000+a(2)*100+b(1)*10+b(2)", (float_type)2112.0, true);

    iNumErr += ThrowTest("max(va,[1 2])", ecMATRIX_DIMENSION_MISMATCH);
    iNumErr += ThrowTest("[a,b]=max(va,2)", ecEVAL);
    iNumErr += ThrowTest("sum([1 2;3 4i])", ecEVAL);
    iNumErr += ThrowTest("norm(m1)", ecMATRIX_DIMENSION_MISMATCH);
    iNumErr += ThrowTest("cumsum([1 2i])", ecEVAL);
    iNumErr += ThrowTest("find(\"a\")", ecEVAL);
    iNumErr += ThrowTest("linspace(1)", ecINVALID_NUMBER_OF_PARAMETERS);
    iNumErr += ThrowTest("linspace(0,1,-1)", ecMATRIX_DIMENSION_MISMATCH);
    iNumErr += ThrowTest("linspace(0,1,2.5)", ecEVAL);
    iNumErr += ThrowTest("linspace(0,va,3)", ecEVAL);
    iNumErr += ThrowTest("nchoosek(2,3)", ecDOMAIN_ERROR);
    iNumErr += ThrowTest("nchoosek(3,-1)", ecDOMAIN_ERROR);
    iNumErr += ThrowTest("nchoosek(3.5,1)", ecEVAL);
    iNumErr += ThrowTest("nchoosek(va,1)", ecEVAL);
    iNumErr += ThrowTest("lcm(1.5,2)", ecEVAL);
    iNumErr += ThrowTest("bitxor(1.5,2)", ecEVAL);
    iNumErr += ThrowTest("bitxor(1e19,2)", ecEVAL);
    iNumErr += ThrowTest("bitcmp(0.5)", ecEVAL);
    iNumErr += ThrowTest("bitcmp(true)", ecEVAL);
    iNumErr += ThrowTest("sum(va,3)", ecEVAL);
    iNumErr += ThrowTest("sum([1 2i])", ecEVAL);
    iNumErr += ThrowTest("max([1 2i])", ecEVAL);
    iNumErr += ThrowTest("sort([\"a\" \"b\"])", ecEVAL);
    iNumErr += ThrowTest("gcd(1.5,2)", ecEVAL);
    iNumErr += ThrowTest("gcd(va,2)", ecEVAL);
    iNumErr += ThrowTest("cart2pol(va,1)", ecEVAL);
    iNumErr += ThrowTest("[a,b,c]=max(1,2)", ecMULTI_ASSIGN);

    // The error message contains the name of the function
    for (const std::string sFun : {"max", "min", "sum", "prod", "mean", "median", "var", "std"})
    {
        ParserTester::c_iCount++;
        ParserX p;
        p.SetExpr(sFun + "(\"a\")");
        try
        {
            p.Eval();
            iNumErr++;
        }
        catch (ParserError &e)
        {
            if (e.GetMsg().find("operator \"" + sFun + "\" is") == std::string::npos)
            {
                *m_stream << "\n  " << e.GetMsg();
                iNumErr++;
            }
        }
    }

    Assessment(iNumErr);
    return iNumErr;
}

//---------------------------------------------------------------------------
int ParserTester::TestLogic()
{
    int iNumErr = 0;
    *m_stream << "testing logical operations...";
    m_bMatlabIndex = true;

    // (a=1, b=2, c=3, m3 = [1 2;3 4], va = [1;2;3], vb = [4;3;2])
    const char *szPairs[][2] = {
        // not
        {"~true", "false"},
        {"~(a>b)", "true"},
        {"~true==false", "true"},
        {"~(va>1)", "[true;false;false]"},
        {"true && ~false", "true"},
        {"true&~false", "true"},
        {"~(a>b) ? 1 : 2", "1"},
        {"[true ~true]", "[true false]"},
        {"not true", "false"},
        {"not(a>b)", "true"},
        {"not true==false", "true"},
        {"not (va>1)", "[true;false;false]"},
        {"true and not false or false", "true"},
        {"true==not false", "true"},
        {"not (a>b) ? 1 : 2", "1"},
        {"[true,not true]", "[true false]"},
        {"[true not true]", "[true false]"},
        // not equal
        {"a~=b", "true"},
        {"a ~= a", "false"},
        {"[a ~=b]", "true"},
        {"[a ~= b]", "true"},
        {"va~=2", "[true;false;true]"},
        {"(a<b)~=~true", "true"},
        // and, or
        {"true&true", "true"},
        {"true&false", "false"},
        {"false|true", "true"},
        {"false|false", "false"},
        {"a<b & b<c", "true"},
        {"a>b | b<c", "true"},
        {"va>1 & va<3", "[false;true;false]"},
        {"va<2 | va>2", "[true;false;true]"},
        {"va>1 & true", "[false;true;true]"},
        {"6&3", "2"},
        {"6|3", "7"},
        // selecting elements with a condition
        {"va(va>1)", "[2;3]"},
        {"va'(va'>1)", "[2 3]"},
        {"va'(va>1)", "[2 3]"},
        {"va(va>2)", "3"},
        {"vb(va>1 & va<3)", "3"},
        {"m3(m3>1)", "[3;2;4]"},
        {"m3([true true;true true])", "[1;3;2;4]"},
        {"m3([true false true false])", "[1 2]"},
        {"m3([false true],:)", "[3 4]"},
        {"m3(:,[true false])", "[1;3]"},
        {"m3(m3(:,1)>1,2)", "4"},
        {"a(a<2)", "1"},
        // functions
        {"any(va>2)", "true"},
        {"any(va>3)", "false"},
        {"all(va>0)", "true"},
        {"all(va>1)", "false"},
        {"any(a<b)", "true"},
        {"all(a>b)", "false"},
        {"all(va==va) ? 1 : 2", "1"},
        {"sum(va>1)", "2"},
        {"sum(va>3)", "0"},
        {"sum(va(va>1))", "5"},
    };

    for (const auto &sz : szPairs)
        iNumErr += PairTest(sz[0], sz[1]);

    iNumErr += ThrowTest("va([true false])", ecMATRIX_DIMENSION_MISMATCH);
    iNumErr += ThrowTest("va([true;1;false])", ecINDEX_OUT_OF_BOUNDS);
    iNumErr += ThrowTest("va(true)", ecTYPE_CONFLICT_IDX);
    iNumErr += ThrowTest("~1", ecEVAL);
    iNumErr += ThrowTest("not 1", ecEVAL);
    iNumErr += ThrowTest("true not true", ecUNEXPECTED_OPERATOR);
    iNumErr += ThrowTest("nottrue", ecUNASSIGNABLE_TOKEN);
    iNumErr += ThrowTest("remainder(5,3)", ecUNASSIGNABLE_TOKEN);
    iNumErr += ThrowTest("~va", ecEVAL);
    iNumErr += ThrowTest("true&1", ecEVAL);
    iNumErr += ThrowTest("va&va", ecEVAL);
    iNumErr += ThrowTest("va|1", ecEVAL);
    iNumErr += ThrowTest("(va>1)&1", ecEVAL);
    iNumErr += ThrowTest("(va>1)&[true true]", ecMATRIX_DIMENSION_MISMATCH);
    iNumErr += ThrowTest("any(1)", ecEVAL);
    iNumErr += ThrowTest("a~b", ecUNEXPECTED_OPERATOR);
    iNumErr += ThrowTest("~=a", ecUNEXPECTED_OPERATOR);

    // Numbers and boolean values can't be compared, in any order
    for (const char *szOprt : {"==", "!=", "~=", "<", ">", "<=", ">="})
    {
        for (const char *szNum : {"1", "1.5", "a", "va", "[1 0]", "2*a"})
        {
            for (const char *szBool : {"true", "(a<b)", "[true false]"})
            {
                // matrices of different sizes are another error
                if (std::string(szNum) == "va" && szBool[0] == '[')
                    continue;

                iNumErr += ThrowTest(std::string(szNum) + szOprt + szBool, ecEVAL);
                iNumErr += ThrowTest(std::string(szBool) + szOprt + szNum, ecEVAL);
            }
        }
    }
    iNumErr += EqnTest("true==(a<b)", true, true);
    iNumErr += EqnTest("true!=(a<b)", false, true);
    iNumErr += PairTest("[true false]==true", "[true false]");

    Assessment(iNumErr);
    return iNumErr;
}

//---------------------------------------------------------------------------
int ParserTester::TestEmptyMatrix()
{
    int iNumErr = 0;
    *m_stream << "testing empty matrices...";

    // size is the dimension of an empty result
    const struct
    {
        const char *expr;
        const char *result;
        int rows = 1;
        int cols = 1;
    } tests[] = {
        // Creating them
        {"[]", "[]", 0, 0},
        {"[ ]", "[]", 0, 0},
        {"[[]]", "[]", 0, 0},
        {"[[] []]", "[]", 0, 0},
        {"zeros(0)", "[]", 0, 0},
        {"zeros(0,3)", "[]", 0, 3},
        {"ones(2,0)", "[]", 2, 0},
        {"eye(0)", "[]", 0, 0},
        {"rand(0)", "[]", 0, 0},
        {"randn(0,2)", "[]", 0, 2},
        {"randi(5,0)", "[]", 0, 0},
        {"linspace(1,2,0)", "[]", 1, 0},
        {"5:1", "[]", 1, 0},
        {"1:-1:5", "[]", 1, 0},
        {"1:0:5", "[]", 1, 0},
        {"1:-1e300", "[]", 1, 0},
        {"x=[]\nx", "[]", 0, 0},

        // Empty matrices are ignored if there are other elements
        {"[1 2 []]", "[1, 2]", 1, 2},
        {"[[] 1 2]", "[1, 2]", 1, 2},
        {"[[];1 2;[];3 4;5:1]", "[1, 2; 3, 4]", 2, 2},
        {"[[1;2] [] [3;4]]", "[1, 3; 2, 4]", 2, 2},
        {"[true []]", "true"},
        {"[[] \"a\"]", "\"a\""},
        {"[zeros(0,3)]", "[]", 0, 3},
        {"[zeros(0,3);1 2]", "[1, 2]", 1, 2},

        // Selecting nothing
        {"v(v>5)", "[]", 1, 0},
        {"v'(v>5)", "[]", 0, 1},
        {"v'(v'>5)", "[]", 0, 1},
        {"v([])", "[]", 0, 0},
        {"v(5:1)", "[]", 1, 0},
        {"m(m>5)", "[]", 0, 1},
        {"m(5:1)", "[]", 1, 0},
        {"m([],:)", "[]", 0, 2},
        {"m(:,[])", "[]", 2, 0},
        {"m([],[])", "[]", 0, 0},
        {"a(a>5)", "[]", 1, 0},
        {"a([])", "[]", 0, 0},
        {"e0(:)", "[]", 0, 1},
        {"e0([])", "[]", 0, 0},
        {"find(v>5)", "[]", 1, 0},
        {"find(v'>5)", "[]", 0, 1},
        {"v(find(v>5))", "[]", 1, 0},
        {"sum(v(v>5))", "0"},
        {"sum(v(v>1))", "5"},

        // Changing nothing
        {"v(v>5)=1\nv", "[1, 2, 3]", 1, 3},
        {"v(v>5)=v(v>5)\nv", "[1, 2, 3]", 1, 3},
        {"m([],1)=7\nm", "[1, 2; 3, 4]", 2, 2},

        // Functions of vectors
        {"numel([])", "0"},
        {"size([])", "[0, 0]", 1, 2},
        {"size(5:1)", "[1, 0]", 1, 2},
        {"sum([])", "0"},
        {"sum(5:1)", "0"},
        {"sum((5:1)')", "0"},
        {"sum(zeros(0,3))", "[0, 0, 0]", 1, 3},
        {"sum(zeros(3,0))", "[]", 1, 0},
        {"prod([])", "1"},
        {"prod(zeros(0,2))", "[1, 1]", 1, 2},
        {"any([])", "false"},
        {"any(v(v>5)>1)", "false"},
        {"any(zeros(0,2))", "[false, false]", 1, 2},
        {"any(zeros(2,0))", "[]", 1, 0},
        {"all([])", "true"},
        {"all(zeros(0,2))", "[true, true]", 1, 2},
        {"isnan(mean([]))", "true"},
        {"isnan(median([]))", "true"},
        {"isnan(median(5:1))", "true"},
        {"isnan(var([]))", "true"},
        {"isnan(std([]))", "true"},
        {"isnan(mean(zeros(0,2)))", "[true, true]", 1, 2},
        {"isnan(median(zeros(0,2)))", "[true, true]", 1, 2},
        {"isnan(std(zeros(0,2)))", "[true, true]", 1, 2},
        {"max([])", "[]", 0, 0},
        {"min(5:1)", "[]", 1, 0},
        {"max(zeros(0,3))", "[]", 0, 3},
        {"max([],1)", "[]", 0, 0},
        {"[x,y]=max([])\ny", "[]", 0, 0},
        {"[x,y]=min(zeros(0,3))\ny", "[]", 0, 3},
        {"sort([])", "[]", 0, 0},
        {"[x,y]=sort(zeros(0,3))\ny", "[]", 0, 3},
        {"sort(zeros(3,0))", "[]", 3, 0},
        {"cumsum([])", "[]", 0, 0},
        {"cumsum(zeros(0,3))", "[]", 0, 3},
        {"cumsum(zeros(3,0))", "[]", 3, 0},
        {"[x,y]=find([])\nnumel(y)", "0"},
        {"[x,y]=size(zeros(0,3))\n[x y]", "[0, 3]", 1, 2},
        {"norm([])", "0"},
        {"dot([],[])", "0"},

        // Operators and functions of numbers
        {"[]+1", "[]", 0, 0},
        {"2*[]", "[]", 0, 0},
        {"[]/2", "[]", 0, 0},
        {"[]+[]", "[]", 0, 0},
        {"-[]", "[]", 0, 0},
        {"+[]", "[]", 0, 0},
        {"~[]", "[]", 0, 0},
        {"[]==1", "[]", 0, 0},
        {"(5:1).^2", "[]", 1, 0},
        {"sin([])", "[]", 0, 0},
        {"mod(5:1,2)", "[]", 1, 0},
        {"(5:1)'", "[]", 0, 1},
        {"zeros(0,3).'", "[]", 3, 0},
        {"format(\"%s\",[])", "\"[]\""},

        // Linear algebra
        {"zeros(2,0)*zeros(0,2)", "[0, 0; 0, 0]", 2, 2},
        {"zeros(1,0)*zeros(0,1)", "0"},
        {"zeros(0,2)*m", "[]", 0, 2},
        {"[]^2", "[]", 0, 0},
        {"[]^-1", "[]", 0, 0},
        {"det([])", "1"},
        {"inv([])", "[]", 0, 0},
        {"[]\\[]", "[]", 0, 0},
        {"m\\zeros(2,0)", "[]", 2, 0},
        {"zeros(0,2)\\zeros(0,1)", "[0; 0]", 2, 1},
        {"zeros(2,0)\\[1;2]", "[]", 0, 1},
    };

    const struct
    {
        const char *expr;
        EErrorCodes code;
    } errors[] = {
        {"[1 2]+[]", ecMATRIX_DIMENSION_MISMATCH},
        {"zeros(0,2)+zeros(2,0)", ecMATRIX_DIMENSION_MISMATCH},
        {"zeros(-1)", ecMATRIX_DIMENSION_MISMATCH},
        {"zeros(0,2)*zeros(0,2)", ecMATRIX_DIMENSION_MISMATCH},
        {"cross([],[])", ecMATRIX_DIMENSION_MISMATCH},
        {"inv(zeros(0,2))", ecMATRIX_DIMENSION_MISMATCH},
        {"v(1)=[]", ecMATRIX_DIMENSION_MISMATCH},
        {"v(v>5)=[1 2]", ecMATRIX_DIMENSION_MISMATCH},
        {"[](1)", ecINDEX_OUT_OF_BOUNDS},
        {"e0(end)", ecINDEX_OUT_OF_BOUNDS},
        {"[] ? 1 : 2", ecTYPE_CONFLICT},
        {"[] && true", ecTYPE_CONFLICT},
        {"[]=1", ecASSIGNMENT_TO_VALUE},
        {"num=[]", ecEVAL},
        {"v()", ecUNEXPECTED_PARENS},
        {"[,]", ecUNEXPECTED_COMMA},
        {"[;]", ecUNASSIGNABLE_TOKEN},
        {"[1;]", ecUNEXPECTED_SQR_BRACKET},
        {"1 []", ecUNEXPECTED_SQR_BRACKET},
    };

    for (unsigned packages : {pckALL_COMPLEX, pckALL_NON_COMPLEX})
    {
        for (bool bOptimize : {false, true})
        {
            const auto eval = [&](const char *szExpr) {
                ParserX p({.packages = packages, .indexStyle = idxPARENTHESES, .indexBase = 1, .optimize = bOptimize});
                Value v(1, 3, 0.), m(2, 2, 0.), a = 1., e0(0, 0, 0.), x = 0., y = 0.;
                for (int i = 0; i < 3; ++i)
                    v.At(0, i) = (float_type)(i + 1);
                for (int i = 0; i < 4; ++i)
                    m.At(i / 2, i % 2) = (float_type)(i + 1);
                float_type num = 0;
                p.DefineVar("v", &v);
                p.DefineVar("m", &m);
                p.DefineVar("a", &a);
                p.DefineVar("e0", &e0);
                p.DefineVar("x", &x);
                p.DefineVar("y", &y);
                p.DefineVar("num", &num);
                p.SetExpr(szExpr);
                p.Eval();
                return Value(p.Eval()); // the second evaluation uses the bytecode
            };

            for (const auto &test : tests)
            {
                ParserTester::c_iCount++;
                std::string sResult;
                try
                {
                    const Value res = eval(test.expr);
                    sResult = res.ToString();
                    if (sResult == test.result && res.GetRows() == test.rows && res.GetCols() == test.cols)
                        continue;

                    sResult += " (" + std::to_string(res.GetRows()) + "x" + std::to_string(res.GetCols()) + ")";
                }
                catch (ParserError &e)
                {
                    sResult = e.GetMsg();
                }

                *m_stream << "\n  " << test.expr << ": " << sResult << ", expected " << test.result;
                iNumErr++;
            }

            for (const auto &error : errors)
            {
                ParserTester::c_iCount++;
                try
                {
                    const std::string sResult = eval(error.expr).ToString();
                    *m_stream << "\n  " << error.expr << ": " << sResult << ", expected an error";
                    iNumErr++;
                }
                catch (ParserError &e)
                {
                    if (e.GetCode() != error.code)
                    {
                        *m_stream << "\n  " << error.expr << ": wrong error " << (int)e.GetCode() << ": " << e.GetMsg();
                        iNumErr++;
                    }
                }
            }
        }
    }

    // An empty index is an error in both styles
    {
        ParserX p;
        Value v(1, 3, 1.);
        p.DefineVar("v", &v);
        p.SetExpr("v[]");
        ParserTester::c_iCount++;
        try
        {
            p.Eval();
            *m_stream << "\n  v[] is not an error";
            iNumErr++;
        }
        catch (ParserError &e)
        {
            iNumErr += e.GetCode() != ecUNEXPECTED_SQR_BRACKET;
        }
    }

    // All functions accept empty variables of any shape or report an error, they must not crash
    for (const auto &[rows, cols] :
         {std::pair(0, 0), std::pair(0, 1), std::pair(1, 0), std::pair(0, 3), std::pair(3, 0)})
    {
        for (const Value &elem : {Value(0.0), Value(true), Value(cmplx_type(1, 1)), Value("a")})
        {
            ParserX p(pckALL_COMPLEX);
            Value q(matrix_type(rows, cols, elem)), x = 0., y = 0.;
            p.DefineVar("q", &q);
            p.DefineVar("x", &x);
            p.DefineVar("y", &y);

            std::vector<std::string> expressions = {"q'",  "q*q",  "q'*q", "q^2", "q^-1", "q\\q", "q/2",     "q&q",
                                                    "q|q", "q<<1", "q(:)", "q!",  "q//q", "q:1",  "q&&true", "(int)q"};
            for (const auto &[name, fun] : p.GetFun())
            {
                expressions.push_back(name + "(q)");
                expressions.push_back(name + "(q,q)");
                expressions.push_back(name + "(q,1)");
                expressions.push_back("[x,y]=" + name + "(q)");
            }

            for (const std::string &sExpr : expressions)
            {
                ParserTester::c_iCount++;
                try
                {
                    p.SetExpr(sExpr);
                    p.Eval().ToString();
                }
                catch (ParserError &)
                {}
            }
        }
    }

    Assessment(iNumErr);
    return iNumErr;
}

//---------------------------------------------------------------------------
int ParserTester::TestLinAlg()
{
    int iNumErr = 0;
    *m_stream << "testing linear algebra...";
    m_bMatlabIndex = true;

    // (a=1, b=2, c=3, m3 = [1 2;3 4], va = [1;2;3], vb = [4;3;2])
    const char *szPairs[][2] = {
        // square systems
        {"[2 0;0 4]\\[2;8]", "[1;2]"},
        {"[0 1;1 0]\\[5;6]", "[6;5]"},
        {"[-2 0;0 -4]\\[2 0;0 4]", "[-1 0;0 -1]"},
        {"all(abs(m3*(m3\\[5;6])-[5;6])<1e-12)", "true"},
        {"all(abs([0 2 1;1 1 0;3 0 1]*([0 2 1;1 1 0;3 0 1]\\va)-va)<1e-12)", "true"},
        {"all(abs([1e-20 1;1 1]\\[1;2]-[1;1])<1e-12)", "true"},
        {"size(m3\\[1 2 3;4 5 6])", "[2 3]"},
        // least squares, line through three points
        {"all(abs([1 1;1 2;1 3]\\[1;2;3]-[0;1])<1e-12)", "true"},
        {"all(abs([1 1;1 2;1 3]\\[1;2;2]-[2/3;1/2])<1e-12)", "true"},
        {"abs(va\\va-1)<1e-12", "true"},
        // less equations than unknowns
        {"abs([1 2 3]*([1 2 3]\\6)-6)<1e-12", "true"},
        // scalars, precedence
        {"2\\6", "3"},
        {"2\\[2 4]", "[1 2]"},
        {"2\\6+1", "4"},
        {"2\\2*3", "3"},
        {"[b \\ 6]", "3"},
        // inverse
        {"inv([2 0;0 4])", "[0.5 0;0 0.25]"},
        {"inv(2)", "0.5"},
        {"all((abs(inv(m3)-[-2 1;1.5 -0.5])<1e-12)(:))", "true"},
        {"[2 0;0 4]^-1", "[0.5 0;0 0.25]"},
        {"[2 0;0 4]^-2", "[0.25 0;0 0.0625]"},
        // determinant
        {"det([2 0;0 4])", "8"},
        {"det([0 1;1 0])", "-1"},
        {"det([1 2;2 4])", "0"},
        {"det(5)", "5"},
        {"abs(det(m3)+2)<1e-12", "true"},
    };

    for (const auto &sz : szPairs)
        iNumErr += PairTest(sz[0], sz[1]);

    iNumErr += EqnTest("[2i 0;0 1]\\[2;1]", Value(matrix_type(std::vector<Value>{cmplx_type(0, -1), 1.0})), true);
    iNumErr += EqnTest("all(abs([1i 1;1 1]*([1i 1;1 1]\\[1;2i])-[1;2i])<1e-12)", true, true);
    iNumErr += EqnTest("abs([1;1i;2]\\[2i;-2;4i]-2i)<1e-12", true, true);
    iNumErr += EqnTest("abs(det([1i 1;1 1])-(1i-1))<1e-12", true, true);

    iNumErr += ThrowTest("[1 2;2 4]\\[1;2]", ecSINGULAR_MATRIX);
    iNumErr += ThrowTest("inv(m2)", ecSINGULAR_MATRIX);
    iNumErr += ThrowTest("m2^-1", ecSINGULAR_MATRIX);
    iNumErr += ThrowTest("inv(0)", ecSINGULAR_MATRIX);
    iNumErr += ThrowTest("[1 2;2 4;3 6]\\va", ecSINGULAR_MATRIX);
    iNumErr += ThrowTest("[0;0;0]\\va", ecSINGULAR_MATRIX);
    iNumErr += ThrowTest("m2\\[1 2 3]", ecMATRIX_DIMENSION_MISMATCH);
    iNumErr += ThrowTest("inv(va)", ecMATRIX_DIMENSION_MISMATCH);
    iNumErr += ThrowTest("det(va)", ecMATRIX_DIMENSION_MISMATCH);
    iNumErr += ThrowTest("va^-1", ecMATRIX_DIMENSION_MISMATCH);
    iNumErr += ThrowTest("inv(m1==m1)", ecEVAL);
    iNumErr += ThrowTest("inv(\"a\")", ecEVAL);
    iNumErr += ThrowTest("m1\\(va>1)", ecEVAL);

    // Replacing the implementation
    class TestAlg : public ILinAlg
    {
    public:
        virtual void Solve(const DenseMatrix<float_type> &A, const DenseMatrix<float_type> &,
                           DenseMatrix<float_type> &X) const override
        {
            // The data must be stored column by column
            for (int i = 0; i < X.GetRows() * X.GetCols(); ++i)
                X.Data()[i] = A.Data()[1];
        }
        virtual void Solve(const DenseMatrix<cmplx_type> &, const DenseMatrix<cmplx_type> &,
                           DenseMatrix<cmplx_type> &) const override
        {
            throw SingularMatrixError();
        }
        float_type Det(const DenseMatrix<float_type> &) const override { return 42; }
        cmplx_type Det(const DenseMatrix<cmplx_type> &) const override { return 43; }
    };

    auto Check = [&](ParserX &p, const char *szExpr, const Value &expected) {
        ParserTester::c_iCount++;
        try
        {
            if (szExpr)
                p.SetExpr(szExpr);

            Value v1 = p.Eval(), v2 = p.Eval();
            if (v1 == expected && v2 == expected)
                return;

            *m_stream << "\n  " << p.GetExpr() << " : " << v1.ToString() << "  Expected: " << expected.ToString();
        }
        catch (ParserError &e)
        {
            *m_stream << "\n  " << p.GetExpr() << " : " << e.GetMsg();
        }
        iNumErr++;
    };

    std::unique_ptr<ParserX> p1(new ParserX(pckALL_COMPLEX));
    Check(*p1, "det([2 0;0 4])", (float_type)8);
    p1.reset(new ParserX({.packages = pckALL_COMPLEX, .linAlg = std::make_shared<TestAlg>()}));
    Check(*p1, "det([2 0;0 4])", (float_type)42);
    Check(*p1, "det([1i 1;1 1])", (float_type)43);
    Check(*p1, "([1 2;3 4]\\[5;6])[1]", (float_type)3);
    Check(*p1, "inv([1 2;3 4])[0]", (float_type)3);
    Check(*p1, "([1 2;3 4]^-1)[0]", (float_type)3);

    // Copies use the implementation of the original, but are independent of it
    ParserX p2(*p1);
    *p1 = ParserX();
    Check(*p1, "det([2 0;0 4])", (float_type)8);
    p1.reset();
    Check(p2, "det([2 0;0 4])", (float_type)42);

    Assessment(iNumErr);
    return iNumErr;
}

//---------------------------------------------------------------------------
int ParserTester::TestMatrixStorage()
{
    int iNumErr = 0;
    *m_stream << "testing matrix storage and assignments to matrix elements...";
    m_bMatlabIndex = true;

    // (a=1, b=2, c=3, m2 = [1 2 3;4 5 6;7 8 9], m3 = [1 2;3 4], va = [1;2;3], vb = [4;3;2])
    const char *szPairs[][2] = {
        // boolean values become numbers
        {"[true 1]", "[1 1]"},
        {"[2 true]+1", "[3 2]"},
        {"[true false]", "[1 0]==1"},
        {"[[true false] 5]", "[1 0 5]"},
        {"[true;\"a\"]", "[true;\"a\"]"},
        {"[[true;2] [\"a\";3]](2)", "2"},
        // single elements
        {"m3(1,2)=7\nm3", "[1 7;3 4]"},
        {"m3(3)=7\nm3", "[1 7;3 4]"},
        {"m3(end,end)=7\nm3", "[1 2;3 7]"},
        {"a(1)=7\na", "7"},
        {"m3(2,1)=\"x\"\nm3", "[1 2;\"x\" 4]"},
        {"m3(1)=true\nm3", "m3"},
        {"a=[true false]\na(1)=5\na", "[5 0]"},
        {"a=va>1\na(1)=5\na", "[5;1;1]"},
        {"a=1:3\na(2)=true\na", "[1 1 3]"},
        {"a=[1 2;3 4]\na(1,1)=9\nb=a\nb(1,1)=5\na", "[9 2;3 4]"},
        // several elements
        {"m3(1,:)=[7 8]\nm3", "[7 8;3 4]"},
        {"m3(1,:)=[7;8]\nm3", "[7 8;3 4]"},
        {"m3(:,2)=0\nm3", "[1 0;3 0]"},
        {"m3(:)=5:8\nm3", "[5 7;6 8]"},
        {"m2(2:3,2:3)=m3\nm2", "[1 2 3;4 1 2;7 3 4]"},
        {"va([3 1])=[8 9]\nva", "[9;2;8]"},
        {"va([3 1 2])=va\nva", "[2;3;1]"},
        {"m3(1,:)=m3(2,:)\nm3", "[3 4;3 4]"},
        {"m3(1,:)=[7 8]", "[7 8]"},
        // conditions
        {"va(va>1)=0\nva", "[1;0;0]"},
        {"va(va>1)=[8 9]\nva", "[1;8;9]"},
        {"va(va>5)=0\nva", "[1;2;3]"},
        {"m3(m3>2)=0\nm3", "[1 2;0 0]"},
        {"a(a>5)=0\na", "1"},
        {"a(a<5)=0\na", "0"},
    };

    for (const auto &sz : szPairs)
    {
        // The second evaluation must not see the changes of the first one
        const std::string sExpr(sz[0]);
        if (sExpr.find('\n') == std::string::npos)
        {
            iNumErr += PairTest(sExpr, sz[1]);
            continue;
        }

        for (unsigned package : {pckALL_COMPLEX, pckALL_NON_COMPLEX})
        {
            for (bool bPacked : {true, false})
            {
                Value a((float_type)1), b((float_type)2), va(matrix_type(3, 1, std::vector<float_type>{1, 2, 3})),
                    m2(matrix_type(3, 3, std::vector<float_type>{1, 4, 7, 2, 5, 8, 3, 6, 9})),
                    m3(matrix_type(2, 2, std::vector<float_type>{1, 3, 2, 4}));

                // At turns the matrices into arrays of values
                if (!bPacked)
                {
                    va.At(0);
                    m2.At(0, 0);
                    m3.At(0, 0);
                }

                ParserX p(Options(package));
                p.DefineVar("a", Variable(&a));
                p.DefineVar("b", Variable(&b));
                p.DefineVar("va", Variable(&va));
                p.DefineVar("m2", Variable(&m2));
                p.DefineVar("m3", Variable(&m3));

                ParserTester::c_iCount++;
                try
                {
                    p.SetExpr(sz[1]);
                    Value expected = p.Eval();
                    p.SetExpr(sExpr);
                    Value result = p.Eval();
                    if (result != expected)
                    {
                        *m_stream << "\n  " << sExpr << " : " << result.ToString()
                                  << "  Expected: " << expected.ToString();
                        iNumErr++;
                    }
                }
                catch (ParserError &e)
                {
                    *m_stream << "\n  " << sExpr << " : " << e.GetMsg();
                    iNumErr++;
                }
            }
        }
    }

    iNumErr += EqnTest("va(1)+=5\nva(1)", (float_type)6.0, true, -1, true);
    iNumErr += EqnTest("m2(2,2)*=5\nm2(2,2)", (float_type)25.0, true, -1, true);
    iNumErr += EqnTest("va(va>2)-=5\nva(3)", (float_type)-2.0, true, -1, true);
    iNumErr += EqnTest("va(1)=2i\nva(1)+va(2)", cmplx_type(2, 2), true, -1, true);
    iNumErr += ThrowTest("m2(1,:)=[1 2]", ecMATRIX_DIMENSION_MISMATCH);
    iNumErr += ThrowTest("m2(1:2,1:2)=1:4", ecMATRIX_DIMENSION_MISMATCH);
    iNumErr += ThrowTest("va(va>5)=[1 2]", ecMATRIX_DIMENSION_MISMATCH);
    iNumErr += ThrowTest("va(4)=1", ecINDEX_OUT_OF_BOUNDS);
    iNumErr += ThrowTest("va(3)=(va=1)", ecMATRIX_DIMENSION_MISMATCH);
    iNumErr += ThrowTest("(va+1)(1)=2", ecASSIGNMENT_TO_VALUE);
    iNumErr += ThrowTest("va(1)+1=2", ecASSIGNMENT_TO_VALUE);
    iNumErr += ThrowTest("va(1:2)+=1", ecEVAL);

    // The kind of storage
    struct
    {
        const char *szExpr;
        char type;
    } storage[] = {
        {"[1 2;3 4]", 'f'},
        {"1:3", 'f'},
        {"[1 2]>1", 'b'},
        {"[true false]", 'b'},
        {"[1 2i]", 'c'},
        {"[1 2i]*2", 'c'},
        {"[1 2i].*[1 1i]", 'f'},
        {"[1i 1i]'*[1i 1i]", 'f'},
        {"sin([1 2])", 'f'},
        {"sqrt([4 -4])", 'c'},
        {"[true 1]", 'f'},
        {"[\"a\" 1]", 'm'},
        {"[1 2;3 4]*[1 2;3 4]", 'f'},
        {"[1 2i](1)+[1 1]", 'f'},
        {"[1 2i 3]([1 3])", 'f'},
        {"inv([1 2;3 4])", 'f'},
        {"[1 2i]'", 'c'},
    };

    for (const auto &item : storage)
    {
        ParserTester::c_iCount++;
        ParserX p(Options(pckALL_COMPLEX));
        try
        {
            p.SetExpr(item.szExpr);
            const char type = p.Eval().GetMatrix().GetType();
            if (type == item.type)
                continue;

            *m_stream << "\n  " << item.szExpr << " : storage " << type << "  Expected: " << item.type;
        }
        catch (ParserError &e)
        {
            *m_stream << "\n  " << item.szExpr << " : " << e.GetMsg();
        }
        iNumErr++;
    }

    // Access by the host application
    auto Check = [&](bool bOk, const char *szWhat) {
        ParserTester::c_iCount++;
        if (!bOk)
        {
            *m_stream << "\n  " << szWhat;
            iNumErr++;
        }
    };

    Value m(matrix_type(2, 2, std::vector<float_type>{1, 3, 2, 4}));
    const float_type *pData = m.GetMatrix().GetData<float_type>();
    Check(pData && pData[1] == 3 && pData[2] == 2, "elements must be stored column by column");
    Check(m.GetMatrix().GetData<cmplx_type>() == nullptr, "no complex data expected");

    // Expressions do not invalidate references to elements
    Value x;
    ParserX p(Options(pckALL_COMPLEX));
    p.DefineVar("x", Variable(&m.At(0, 0)));
    p.DefineVar("y", Variable(&m));
    p.SetExpr("y=[5 6;7 8]\nx+1");
    Check(p.Eval().GetFloat() == 6, "reference to an element is invalid");
    p.SetExpr("x=9\ny(1,1)");
    Check(p.Eval().GetFloat() == 9, "change of an element is not visible");
    p.SetExpr("y(:)=true\nx");
    Check(p.Eval().GetType() == 'b', "reference is invalid after changing elements");

    matrix_type mat(2, 2);
    mat.Set(0, 1, Value(cmplx_type(0, 1)));
    Check(mat.GetType() == 'c' && mat.At(0, 1).GetImag() == 1 && mat.At(1, 1).GetFloat() == 0,
          "conversion to complex numbers failed");
    mat.Set(1, 1, Value("a"));
    Check(mat.GetType() == 'm' && mat.At(0, 1).GetImag() == 1 && mat.At(1, 1).GetString() == "a",
          "conversion to values failed");

    Assessment(iNumErr);
    return iNumErr;
}

//---------------------------------------------------------------------------
/** \brief Compare the fast evaluation of real numbers with the general parser engine. */
int ParserTester::TestRealProgram()
{
    int iNumErr = 0;
    *m_stream << "testing expressions with real numbers...";

    // Type and value of the result or the error message, followed by the new value of b
    const auto eval = [](ParserX &p, Value &b) {
        std::stringstream ss;
        ss << std::setprecision(12);
        try
        {
            const IValue &val = p.Eval();
            ss << val.GetType() << " " << val;
        }
        catch (ParserError &e)
        {
            ss << "error: " << e.GetMsg();
        }
        ss << " b=" << b;
        return ss.str();
    };

    const char *expressions[] = {
        "a",
        "a+b",
        "-a",
        "+a",
        "a-b-c",
        "a-(b-c)",
        "a/b/c",
        "a/(b/c)",
        "a+b*c-a/b+c",
        "(a+b)*(a-b)*(b+c)*(c-a)",
        "a^2+b^2",
        "(a+b)^2*(a+b)^3",
        "a^4",
        "a^0.5",
        "a^b",
        "2^a",
        "sqrt(a)",
        "ln(a)*b",
        "abs(sin(sqrt(a^2+b^2))*255)",
        // Constants and equal terms are combined
        "2*(a+b)*7",
        "7*(a+b)/4*2/3",
        "a*2*b*3*c",
        "2/a/3",
        "2/(3/a)",
        "a/8",
        "a/10",
        "1*a*1",
        "a+0",
        "0+a",
        "0-a",
        "1+a+2-b-3",
        "a+a+a",
        "2*a-b+3*a-b",
        "2*(a+3)+4*(5-a)",
        "a-a",
        "a*2-2*a",
        "-(a+1)-(2-b)",
        "-a--b",
        "-a*-b*2",
        "3-(a+4)",
        "-a-b-5",
        "sin(a+1+1)+sin(a+2)",
        // Equal instructions, different operands and different callbacks
        "sin(a+2)*sin(a+2)",
        "sin(a+2)*cos(a+2)",
        "sin(a-b)*sin(b-a)",
        "((a+b)*(c-a))/((a+b)*(c-a))",
        "1e300*a*1e300",
        "a+1e308+1e308",
        // Functions with any number of arguments
        "max(a)",
        "max(a,b,c,1,2)",
        "min(a,b)-min(3,c,b)",
        "sum(a,b,c,1,2,3)",
        "atan2(a,b)",
        // Conditions
        "a>b",
        "~(a>b)",
        "not (a>b) and not (b>c)",
        "a>b ? a : b",
        "a>b ? 2*a : b>c ? 3*b : 4*c",
        "(a>b ? a>c : b>c) ? a+b : a-b",
        "a*b+(a<c ? a : b)*2",
        "a>1 && b<3",
        "a>1 || b<3",
        "(a>1 && b<3) || c==1",
        "(a<b || a<c) && ~(b==c)",
        "(a>1 && b<3) ? sqrt(a) : a!=c ? c : 0",
        "a>b ? a : a>b",
        "a>b ? sqrt(b-a) : 1",
        // An intermediate result in a skipped branch must never be reused
        "(a>b ? sin(c+1)*a : sin(c+1)*b)+sin(c+1)",
        "(a>b && sin(c)>0) || sin(c)<0",
        "(a>b || sin(c)>0) && sin(c)<0",
        "a && b",
        "(a>b)+1",
        "(a>b)==(b>c)",
        "true ? a : b",
        "a<b<c",
        // Assignments
        "b=a+1",
        "b=b+a",
        "b=a>c",
        "b=sqrt(a)",
        "b=abs(b+1)*abs(b+1)",
        "b=(a<c ? 1 : sqrt(-1))",
        "(b=a)+1",
        "b+=a",
        "b=a\nb+1",
        // Several statements
        "b=a+1; b*c",
        "b=a+1; c=b*2; b+c",
        "b=a*2; b=b+c; a-b",
        "b=a; b=b+1; b=b*2",
        "b=a+1; c=b+1; b=c+1; a+b+c",
        "b=a+c; b=b+a+c; b",
        "b=a+1\n\nb+a",
        "a+c; b=a-c",
        "b=a+1; c=a>b ? b : a; b+c",
        "b=a<c ? a : c; b*b",
        "b=a+1; b>c ? a : c",
        "b=a+1; (sin(b)+sin(a+1))*sin(b)",
        "b=c+0; c=a*0; b+c+0",
        // A boolean value or a complex number is assigned
        "b=a>c; b ? 1 : 2",
        "b=a>c; b+1",
        "b=sqrt(a); b+c",
        "b=(a<c ? 1 : sqrt(-1)); b+1",
        // The general engine can not start again once a variable was changed
        "b=a+1; sqrt(b-c)",
        "b=a+1; c=2*b; ln(a)+b+c",
        // Not real
        "[a,b]",
        "a+\"a\"",
        "a*2i",
        "sqrt(-1)*a",
        "a!",
        "[a b c][1]",
        "max([a b c])+a",
    };

    for (unsigned ePackages : {pckALL_COMPLEX, pckALL_NON_COMPLEX})
    {
        for (const char *szExpr : expressions)
        {
            Value a, b, c;
            ParserX p(Options(ePackages));
            ParserX pGeneral({.packages = ePackages, .optimize = false});
            for (ParserX *pParser : {&p, &pGeneral})
            {
                pParser->DefineVar("a", Variable(&a));
                pParser->DefineVar("b", Variable(&b));
                pParser->DefineVar("c", Variable(&c));
            }
            p.SetExpr(szExpr);
            pGeneral.SetExpr(szExpr);

            // The types of the variables may change between two evaluations
            const std::vector<Value> values[] = {{1.0, 2.0, 3.0},
                                                 {1.5, -2.5, 3.25},
                                                 {0.0, 0.0, 1.0},
                                                 {-4.0, -4.0, -4.5},
                                                 {true, 2.0, 3.0},
                                                 {2.0, "text", 1.0},
                                                 {2.0, 3.0, Value(2, 2, 1.0)},
                                                 {cmplx_type(1, 2), 2.0, 3.0},
                                                 {7.0, 6.0, 5.0}};
            for (const std::vector<Value> &val : values)
            {
                ParserTester::c_iCount++;
                a = val[0], b = val[1], c = val[2];
                const std::string res = eval(p, b);
                a = val[0], b = val[1], c = val[2];
                const std::string expected = eval(pGeneral, b);
                if (res != expected)
                {
                    *m_stream << "\n  " << szExpr << " (a=" << a << "; c=" << c << ") : " << res
                              << "; expected=" << expected;
                    iNumErr++;
                }

                if (!val[0].IsNonComplexScalar() || !val[1].IsNonComplexScalar() || !val[2].IsNonComplexScalar())
                    continue;

                // Variables bound to a double, once with and once without the fast evaluation
                for (bool bOptimize : {true, false})
                {
                    ParserTester::c_iCount++;
                    float_type fa = val[0].GetFloat(), fb = val[1].GetFloat(), fc = val[2].GetFloat();
                    ParserX pReal({.packages = ePackages, .optimize = bOptimize, .jit = m_pJit});
                    pReal.DefineVar("a", &fa);
                    pReal.DefineVar("b", &fb);
                    pReal.DefineVar("c", &fc);
                    pReal.SetExpr(szExpr);
                    for (int i = 0; i < 2; ++i)
                    {
                        fa = val[0].GetFloat(), fb = val[1].GetFloat(), fc = val[2].GetFloat();
                        bool bError = false;
                        std::string sReal;
                        try
                        {
                            std::stringstream ss;
                            const IValue &ret = pReal.Eval();
                            ss << std::setprecision(12) << ret.GetType() << " " << ret << " b=" << Value(fb);
                            sReal = ss.str();
                        }
                        catch (ParserError &)
                        {
                            bError = true;
                        }

                        // Only real numbers can be stored, the variable keeps its value otherwise
                        const bool bExpectError = !b.IsNonComplexScalar() || expected.starts_with("error");
                        if (bError != bExpectError || (bError ? fb != val[1].GetFloat() : sReal != expected))
                        {
                            *m_stream << "\n  double: " << szExpr << " (a=" << fa << "; c=" << fc << ") : " << sReal
                                      << "; expected=" << expected;
                            iNumErr++;
                        }
                    }
                }
            }
        }
    }

    // Assignments to a double
    struct
    {
        const char *szExpr;
        bool bValid;
        float_type x, y; // x=1.5 and y=2 before the evaluation
    } assignments[] = {{"x=y+1", true, 3, 2},      {"x=x+y", true, 3.5, 2},       {"x+=y", true, 3.5, 2},
                       {"x*=y", true, 3, 2},       {"x=(y=7)+1", true, 8, 7},     {"x[0]=5", true, 5, 2},
                       {"x[0]+=5", true, 6.5, 2},  {"x[0,0]=y", true, 2, 2},      {"[x,y]=size([1 2 3])", true, 1, 3},
                       {"x=[7]", true, 7, 2},      {"x=true", false, 1.5, 2},     {"x=y>1", false, 1.5, 2},
                       {"x=2i", false, 1.5, 2},    {"x=sqrt(-y)", false, 1.5, 2}, {"x=[1 2]", false, 1.5, 2},
                       {"x=\"a\"", false, 1.5, 2}, {"x[0]=2i", false, 1.5, 2},    {"x[0]=\"a\"", false, 1.5, 2},
                       {"x[1]=5", false, 1.5, 2}};
    for (const auto &test : assignments)
    {
        ParserTester::c_iCount++;
        float_type x = 0, y = 0;
        ParserX p(Options(pckALL_COMPLEX));
        p.DefineVar("x", Variable(&x));
        p.DefineVar("y", Variable(&y));
        ParserX pCopy(p);
        for (ParserX *pParser : {&p, &p, &pCopy, &pCopy})
        {
            x = 1.5, y = 2;
            pParser->SetExpr(test.szExpr);
            bool bValid = true;
            try
            {
                pParser->Eval();
            }
            catch (ParserError &)
            {
                bValid = false;
            }

            if (bValid != test.bValid || x != test.x || y != test.y)
            {
                *m_stream << "\n  double: " << test.szExpr << " : x=" << x << "; y=" << y << "; expected x=" << test.x
                          << "; y=" << test.y;
                iNumErr++;
            }
        }
    }

    // A callback with a function for real numbers, Eval must not be called
    static thread_local int nRealCalls;
    class FunTwice : public ICallback
    {
    public:
        explicit FunTwice(bool bCheckNan = true)
            : ICallback(cmFUNC, "twice", 1)
        {
            SetRealForm(
                roFUNCTION,
                [](const float_type *const *args) {
                    ++nRealCalls;
                    return 2 * *args[0];
                },
                bCheckNan);
        }

        void Eval(ptr_val_type * /*stack*/, int /*argc*/, int /*nret*/) override { throw ParserError("general"); }
        const char *GetDesc() const override { return ""; }
        IToken *Clone() const override { return new FunTwice(*this); }
    };

    // Only pure callbacks can be shared, and only within one evaluation.
    for (bool pure : {false, true})
    {
        float_type x = 1;
        ParserX parser;
        parser.DefineVar("x", &x);
        auto *fun = new FunTwice;
        if (pure)
            fun->AddFlags(IToken::flPURE);
        parser.DefineFun(fun);
        for (bool product : {true, false})
        {
            const char *expression = product ? "twice(x+3)*twice(x+3)" : "twice(x+3)+twice(x+3)";
            parser.SetExpr(expression);
            nRealCalls = 0;
            for (int i = 1; i <= 3; ++i)
            {
                x = i;
                ++ParserTester::c_iCount;
                const float_type val = 2 * (x + 3);
                const float_type expected = product ? val * val : val + val;
                if (parser.EvalFloat() != expected || nRealCalls != (pure ? i : 2 * i))
                {
                    *m_stream << "\n  unexpected result or call count for " << expression << ", pure=" << pure;
                    ++iNumErr;
                }
            }
        }
    }

    // Several statements are evaluated the fast way too, Eval of the callback is never called. After an assignment
    // this requires a callback that never needs the general engine. The variable v is bound to a value, the other
    // ones to a double.
    for (const char *szExpr : {"y=twice(x); z=twice(y)+x; z-y", "y=twice(x); z=twice(y)+x",
                               "v=twice(x); y=v; z=twice(v)+x", "y=twice(x); v=y; z=twice(v)+x; v=z-y",
                               "y=x>2 ? twice(x) : x+x; z=y+y+x; z-y", "twice(x); y=twice(x); z=x; z=z+twice(y)"})
    {
        float_type x = 0, y = 0, z = 0;
        Value v = 0.0;
        ParserX parser;
        parser.DefineVar("x", &x);
        parser.DefineVar("y", &y);
        parser.DefineVar("z", &z);
        parser.DefineVar("v", Variable(&v));
        parser.DefineFun(new FunTwice(false));
        parser.SetExpr(szExpr);
        for (int i = 1; i <= 4; ++i)
        {
            ++ParserTester::c_iCount;
            x = i, y = 0, z = 0;
            try
            {
                parser.Eval();
                if (y != 2 * x || z != 5 * x)
                {
                    *m_stream << "\n  " << szExpr << " : y=" << y << "; z=" << z << " for x=" << x;
                    ++iNumErr;
                }
            }
            catch (ParserError &e)
            {
                *m_stream << "\n  " << szExpr << " : " << e.GetMsg();
                ++iNumErr;
            }
        }
    }

    // Equal constants with opposite signs of zero have different effects on atan2.
    {
        float_type x = -1;
        ParserX parser;
        parser.DefineVar("x", &x);
        parser.DefineConst("pos", 0.0);
        parser.DefineConst("neg", -0.0);
        parser.SetExpr("atan2(pos,x)+atan2(neg,x)");
        ++ParserTester::c_iCount;
        if (parser.EvalFloat() != 0)
        {
            *m_stream << "\n  atan2 lost the sign of a zero";
            ++iNumErr;
        }
    }

    // EvalFloat returns numbers, everything else is an error
    struct
    {
        const char *szExpr;
        bool bValid;
        float_type result;
    } tests[] = {{"a", true, 3},           {"a+1", true, 4},        {"twice(a)+1", true, 7},
                 {"a>1 ? 5 : 6", true, 5}, {"[1 2 3][1]", true, 2}, {"sqrt(-a)", false, 0},
                 {"a>1", false, 0},        {"[a a]", false, 0},     {"\"a\"", false, 0}};
    for (const auto &test : tests)
    {
        ParserTester::c_iCount++;
        Value a = 3.0;
        ParserX p(Options(pckALL_COMPLEX));
        p.DefineVar("a", Variable(&a));
        p.DefineFun(new FunTwice);
        p.SetExpr(test.szExpr);
        for (int i = 0; i < 2; ++i)
        {
            bool bValid = true;
            float_type result = 0;
            try
            {
                result = p.EvalFloat();
            }
            catch (ParserError &)
            {
                bValid = false;
            }

            if (bValid != test.bValid || result != test.result)
            {
                *m_stream << "\n  EvalFloat " << test.szExpr << " : " << result << "; expected=" << test.result;
                iNumErr++;
            }
        }
    }

    // Without complex numbers Nan is the result, there is no need for the general engine
    for (const char *szExpr : {"sqrt(-a)", "ln(-a)", "asin(a)", "(-a)^0.5", "pow(-a,0.5)", "max(a,sqrt(-a))"})
    {
        for (unsigned ePackages : {pckALL_NON_COMPLEX, pckALL_COMPLEX})
        {
            ++ParserTester::c_iCount;
            Value a = 3.0;
            ParserX p(Options(ePackages));
            p.DefineVar("a", Variable(&a));
            p.DefineFun(new FunTwice);
            p.SetExpr(std::string("twice(a)+") + szExpr);
            bool bGeneral = false;
            try
            {
                p.EvalFloat();
            }
            catch (ParserError &)
            {
                bGeneral = true;
            }

            if (bGeneral != (ePackages == pckALL_COMPLEX))
            {
                *m_stream << "\n  twice(a)+" << szExpr << (bGeneral ? " used" : " did not use")
                          << " the general engine";
                iNumErr++;
            }
        }
    }

    // Long sums are evaluated by the general parser engine
    ParserTester::c_iCount++;
    Value a = 1.0;
    ParserX p(Options(pckALL_COMPLEX));
    p.DefineVar("a", Variable(&a));
    std::string sExpr = "a";
    for (int i = 1; i < 900; ++i)
        sExpr += "+sin(a)*0+a";
    p.SetExpr(sExpr);
    if (p.EvalFloat() != 900 || p.EvalFloat() != 900)
        iNumErr++;

    // Powers: both engines must return the same result, small rounding errors compared to std::pow are allowed
    for (unsigned ePackages : {pckALL_COMPLEX, pckALL_NON_COMPLEX})
    {
        const float_type inf = std::numeric_limits<float_type>::infinity(),
                         nan = std::numeric_limits<float_type>::quiet_NaN();
        const float_type values[] = {0, -0.0, 1, -1, 1.1, -0.7, 3, 10, -123.456, 1e30, 1e-30, inf, -inf, nan};
        float_type a = 0, b = 0;
        ParserX p(Options(ePackages));
        ParserX pGeneral({.packages = ePackages, .optimize = false});
        for (ParserX *pParser : {&p, &pGeneral})
        {
            pParser->DefineVar("a", &a);
            pParser->DefineVar("b", &b);
        }
        for (int n = -3; n <= 20; ++n)
        {
            b = (float_type)n;
            for (const std::string &sExpr : {"a^(" + std::to_string(n) + ")", std::string("a^b")})
            {
                p.SetExpr(sExpr);
                pGeneral.SetExpr(sExpr);
                for (float_type val : values)
                {
                    a = val;
                    const float_type res = p.EvalFloat(), general = pGeneral.EvalFloat(), expected = std::pow(a, b);
                    const bool bSame = std::isnan(expected)
                                           ? std::isnan(res) && std::isnan(general)
                                           : res == general && std::signbit(res) == std::signbit(expected);
                    const bool bClose =
                        !std::isfinite(expected) || expected == 0
                            ? std::isnan(expected) || res == expected
                            : std::fabs(res / expected - 1) <= 20 * std::numeric_limits<float_type>::epsilon();
                    ++ParserTester::c_iCount;
                    if (!bSame || !bClose)
                    {
                        ++iNumErr;
                        *m_stream << "\n  " << sExpr << " with a=" << a << ", b=" << b << ": " << res
                                  << ", general engine " << general << ", expected " << expected;
                    }
                }
            }
        }
    }

    Assessment(iNumErr);
    return iNumErr;
}

//---------------------------------------------------------------------------
int ParserTester::TestOptimizer()
{
    int iNumErr = 0;
    *m_stream << "testing the optimizer...";

    // A function counting its calls
    static thread_local int nRealCalls;
    class FunCount : public ICallback
    {
    public:
        FunCount(const char *szName, int &count, int flags)
            : ICallback(cmFUNC, szName, 1)
            , m_count(count)
        {
            AddFlags(flags);
        }

        void EnableReal()
        {
            SetRealForm(roFUNCTION, [](const float_type *const *args) {
                ++nRealCalls;
                return *args[0] + 1;
            });
        }

        void Eval(ptr_val_type *stack, int /*argc*/, int /*nret*/) override
        {
            ++m_count;
            Return(stack, 0, stack[0]->GetFloat() + 1);
        }

        const char *GetDesc() const override { return ""; }
        IToken *Clone() const override { return new FunCount(*this); }

    private:
        int &m_count;
    };

    // A complex intermediate needs one fallback. The next call can use real numbers again.
    {
        int nGeneralCalls = 0;
        nRealCalls = 0;
        float_type x = 3;
        ParserX p(pckALL_COMPLEX);
        p.DefineVar("x", &x);
        auto *fun = new FunCount("count", nGeneralCalls, IToken::flNONE);
        fun->EnableReal();
        p.DefineFun(fun);
        p.SetExpr("abs(sqrt(count(x)))");
        const float_type first = p.EvalFloat();
        x = -5;
        const float_type fallback = p.EvalFloat();
        x = 8;
        const float_type last = p.EvalFloat();
        ++ParserTester::c_iCount;
        if (first != 2 || fallback != 2 || last != 3 || nRealCalls != 3 || nGeneralCalls != 1)
        {
            *m_stream << "\n  EvalFloat fallback used " << nRealCalls << " real and " << nGeneralCalls
                      << " general calls";
            ++iNumErr;
        }
    }

    // Number of calls when evaluating the expression three times
    struct
    {
        const char *szExpr;
        bool bOptimize;
        float_type result;
        int nCalls, nPureCalls;
    } tests[] = {
        {"count(1)", true, 2, 3, 0},
        {"pure(1)", true, 2, 0, 1},
        {"pure(1)", false, 2, 0, 3},
        {"pure(2*3)*2", true, 14, 0, 1},
        {"pure(x)", true, 3, 0, 3},
        {"pure(count(1))", true, 3, 3, 3},
        {"count(pure(1))", true, 3, 3, 1},
        {"pure([1 2 3][1])", true, 3, 0, 3},
        {"sum([pure(1) pure(2)])", true, 5, 0, 2},
        {"x>1 ? pure(1) : pure(2)", true, 2, 0, 2},
        {"x>1 ? 1+1+1 : 2+2+2+2", true, 3, 0, 0},
        {"x<1 ? 1+1+1 : 2+2+2+2", true, 8, 0, 0},
        {"(x<1 && 1+1<3) ? 1+1 : (x>1 || 1<2) ? 3*4*5 : 1", true, 60, 0, 0},
        {"y=2*3\ny*2+1+1", true, 14, 0, 0},
        {"[a,b]=max([3 9 4])\na*10+b", true, 91, 0, 0},
    };

    for (const auto &test : tests)
    {
        ParserTester::c_iCount++;
        int nCalls = 0, nPureCalls = 0;
        try
        {
            Value x = 2.0;
            ParserX p({.packages = pckALL_COMPLEX, .autoCreateVar = true, .optimize = test.bOptimize});
            p.DefineVar("x", Variable(&x));
            p.DefineFun(new FunCount("count", nCalls, IToken::flNONE));
            p.DefineFun(new FunCount("pure", nPureCalls, IToken::flPURE));
            p.SetExpr(test.szExpr);
            for (int i = 0; i < 3; ++i)
            {
                float_type result = p.Eval().GetFloat();
                if (result != test.result)
                {
                    *m_stream << "\n  " << test.szExpr << " : " << result << "; expected=" << test.result;
                    iNumErr++;
                }
            }

            if (nCalls != test.nCalls || nPureCalls != test.nPureCalls)
            {
                *m_stream << "\n  " << test.szExpr << " : " << nCalls << " and " << nPureCalls << " calls";
                iNumErr++;
            }
        }
        catch (ParserError &e)
        {
            *m_stream << "\n  " << test.szExpr << " : " << e.GetMsg();
            iNumErr++;
        }
    }

    // Errors in constant parts are raised by every evaluation, but only if this part is needed
    for (const char *szExpr : {"1+sqrt(\"a\")", "1+inv([1 2;2 4])", "[1 2]*[3 4]"})
    {
        ParserTester::c_iCount++;
        std::string sMsg[2];
        for (int i = 0; i < 2; ++i)
        {
            ParserX p({.packages = pckALL_COMPLEX, .optimize = i == 0});
            p.SetExpr(szExpr);
            for (int n = 0; n < 2; ++n)
            {
                try
                {
                    p.Eval();
                    iNumErr++;
                }
                catch (ParserError &e)
                {
                    sMsg[i] += e.GetMsg();
                }
            }
        }

        if (sMsg[0] != sMsg[1])
        {
            *m_stream << "\n  " << szExpr << " : " << sMsg[0] << "; expected=" << sMsg[1];
            iNumErr++;
        }
    }
    iNumErr += EqnTest("true ? 1 : inv([1 2;2 4])", 1.0, true);

    // Several statements are evaluated by the general engine. The results below must stay the same if they are
    // evaluated the fast way one day: it checks the types of the variables only once, starts again with the general
    // engine if a function returns Nan and shares equal constants and intermediate results.
    {
        const auto check = [&](bool bOk, const char *szWhat) {
            ParserTester::c_iCount++;
            if (!bOk)
            {
                *m_stream << "\n  statements: " << szWhat << " failed";
                iNumErr++;
            }
        };
        const auto fails = [](ParserX &p) {
            try
            {
                p.Eval();
            }
            catch (ParserError &)
            {
                return true;
            }
            return false;
        };
        const auto equals = [](const Value &val, float_type re, float_type im) {
            return std::abs(val.GetFloat() - re) < 1e-12 && std::abs(val.GetImag() - im) < 1e-12;
        };

        // The first evaluation translates the expression, only the following ones can be fast
        constexpr int RUNS = 4;

        // A statement changes the type of a variable read by a later statement
        {
            float_type x = 2, y = 0;
            Value b;
            ParserX p;
            p.DefineVar("x", &x);
            p.DefineVar("y", &y);
            p.DefineVar("b", Variable(&b));
            p.SetExpr("b = x>1; y = b+1");
            for (int i = 0; i < RUNS; ++i)
            {
                b = (float_type)5;
                check(fails(p) && y == 0 && b.GetType() == 'b', "adding a number to a variable that became boolean");
            }

            p.SetExpr("b = x>1; y = b ? 10 : 20");
            for (int i = 0; i < RUNS; ++i)
            {
                b = (float_type)5;
                x = (float_type)i;
                p.Eval();
                check(y == (i > 1 ? 10 : 20), "condition with a variable that became boolean");
            }
        }

        // Nan of a function with a complex result: the statements in front of it were executed already.
        // In the last expression the function belongs to the first assignment and reads its target.
        for (const char *szExpr :
             {"n = n+1; y = sqrt(x-n)", "n = n+1; y = x-n; y = sqrt(y)", "n = n+1; y = x-n; y = n>0 ? sqrt(y) : 1"})
        {
            float_type x = 0, n = 0;
            Value y;
            ParserX p(pckALL_COMPLEX);
            p.DefineVar("x", &x);
            p.DefineVar("n", &n);
            p.DefineVar("y", Variable(&y));
            p.SetExpr(szExpr);
            for (int i = 0; i < RUNS; ++i)
            {
                // sqrt(4) and sqrt(-4) in turns
                n = 0;
                x = (i % 2 == 0) ? (float_type)5 : (float_type)-3;
                p.Eval();
                check(n == 1 && (i % 2 == 0 ? equals(y, 2, 0) : equals(y, 0, 2)), szExpr);
            }
        }

        // Nan of an own function: Eval provides the result
        {
            class FunRoot : public ICallback
            {
            public:
                explicit FunRoot(int &count)
                    : ICallback(cmFUNC, "root", 1)
                    , m_count(count)
                {
                    SetRealForm(roFUNCTION, [](const float_type *const *args) {
                        return *args[0] < 0 ? std::numeric_limits<float_type>::quiet_NaN() : std::sqrt(*args[0]);
                    });
                }

                void Eval(ptr_val_type *stack, int /*argc*/, int /*nret*/) override
                {
                    ++m_count;
                    const float_type x = stack[0]->GetFloat();
                    Return(stack, 0, x < 0 ? (float_type)-1 : std::sqrt(x));
                }

                const char *GetDesc() const override { return ""; }
                IToken *Clone() const override { return new FunRoot(*this); }

            private:
                int &m_count;
            };

            int nGeneralCalls = 0;
            float_type x = 0, n = 0, y = 0;
            ParserX p;
            p.DefineVar("x", &x);
            p.DefineVar("n", &n);
            p.DefineVar("y", &y);
            p.DefineFun(new FunRoot(nGeneralCalls));
            p.SetExpr("n = n+1; y = root(x-n)");
            for (int i = 0; i < RUNS; ++i)
            {
                n = 0;
                x = (i % 2 == 0) ? (float_type)5 : (float_type)-3;
                p.Eval();
                check(n == 1 && y == (i % 2 == 0 ? 2 : -1), "Nan of an own function after an assignment");
            }
        }

        // Constants must not share their memory with intermediate results
        {
            float_type x = 0, t = 0, y = 0, z = 0;
            ParserX p;
            p.DefineVar("x", &x);
            p.DefineVar("t", &t);
            p.DefineVar("y", &y);
            p.DefineVar("z", &z);
            p.SetExpr("t = x*2+x; y = t*0+0; z = (t+0)*(x+0)+0*x; t+y+z+0");
            for (int i = 0; i < RUNS; ++i)
            {
                x = (float_type)(3 + 2 * (i % 2));
                const float_type result = p.EvalFloat();
                check(t == 3 * x && y == 0 && z == 3 * x * x && result == t + z, "constants and intermediate results");
            }
        }

        // Two names of the same number
        {
            float_type v = 0, r = 0;
            ParserX p;
            p.DefineVar("a", &v);
            p.DefineVar("b", &v);
            p.DefineVar("r", &r);
            p.SetExpr("r = a+1; a = 10; r = r+(b+1)");
            for (int i = 0; i < RUNS; ++i)
            {
                v = 1;
                check(p.EvalFloat() == 13 && v == 10 && r == 13, "two variables bound to the same number");
            }
        }

        // Equal parts of different statements have different results if a variable changes in between
        {
            float_type x = 0, a = 0, b = 0;
            ParserX p;
            p.DefineVar("x", &x);
            p.DefineVar("a", &a);
            p.DefineVar("b", &b);
            p.SetExpr("a = x+1; x = 2; b = x+1; a*10+b");
            for (int i = 0; i < RUNS; ++i)
            {
                x = 5;
                check(p.EvalFloat() == 63 && a == 6 && b == 3 && x == 2, "equal parts of different statements");
            }
        }
    }

    Assessment(iNumErr);
    return iNumErr;
}

//---------------------------------------------------------------------------
int ParserTester::TestIndexStyle()
{
    int iNumErr = 0;
    *m_stream << "testing index styles...";

    // Expected results are written without using an index, nullptr stands for an error.
    // (v = [10 20 30], mat = [1 2 3;4 5 6])
    struct
    {
        EIndexStyle style;
        int base;
        const char *szExpr;
        const char *szExpected;
    } tests[] = {
        // default, like version 4
        {idxBRACKETS, 0, "v[0]", "10"},
        {idxBRACKETS, 0, "mat[0,1]", "2"},
        {idxBRACKETS, 0, "mat[1,0]", "4"},
        {idxBRACKETS, 0, "mat[1]", "4"},
        {idxBRACKETS, 0, "v[end]", "30"},
        {idxBRACKETS, 0, "mat[end,end]", "6"},
        {idxBRACKETS, 0, "mat[end]", "6"},
        {idxBRACKETS, 0, "mat[1,:]", "[4 5 6]"},
        {idxBRACKETS, 0, "mat[:,end]", "[3;6]"},
        {idxBRACKETS, 0, "v[:]", "[10;20;30]"},
        {idxBRACKETS, 0, "v[0:1]", "[10 20]"},
        {idxBRACKETS, 0, "v[end:-1:0]", "[30 20 10]"},
        {idxBRACKETS, 0, "v[[2 0]]", "[30 10]"},
        {idxBRACKETS, 0, "v[v>10]", "[20 30]"},
        {idxBRACKETS, 0, "v[v[0]/10]", "20"},
        {idxBRACKETS, 0, "v[(1)]*(2)", "40"},
        {idxBRACKETS, 0, "[7 8 9][1]", "8"},
        {idxBRACKETS, 0, "(v+1)[1]", "21"},
        {idxBRACKETS, 0, "v'[2]", "30"},
        {idxBRACKETS, 0, "v[1:2][1]", "30"},
        {idxBRACKETS, 0, "[v[1]]", "20"},
        {idxBRACKETS, 0, "[v [1]]", "[10 20 30 1]"},
        {idxBRACKETS, 0, "[v[0] v[1];1 2]", "[10 20;1 2]"},
        {idxBRACKETS, 0, "[v[0], -v[1]]", "[10 -20]"},
        {idxBRACKETS, 0, "sum(v[0:1])", "30"},
        {idxBRACKETS, 0, "true ? v[0] : v[1]", "10"},
        {idxBRACKETS, 0, "mat[0,1]=9\nmat", "[1 9 3;4 5 6]"},
        {idxBRACKETS, 0, "v[v>10]=0\nv", "[10 0 0]"},
        {idxBRACKETS, 0, "v[0]+=1\nv", "[11 20 30]"},
        {idxBRACKETS, 0, "[a,b]=max(v)\nb", "2"},
        {idxBRACKETS, 0, "[a,b]=max(v)\nv[b]", "30"},
        {idxBRACKETS, 0, "[a,b]=min(v)\nb", "0"},
        {idxBRACKETS, 0, "[a,b]=max(4,9,2)\nb", "1"},
        {idxBRACKETS, 0, "[a,b]=sort([3 1 2])\nb", "[1 2 0]"},
        {idxBRACKETS, 0, "size(mat)", "[2 3]"},
        {idxBRACKETS, 0, "v[3]", nullptr},
        {idxBRACKETS, 0, "v[-1]", nullptr},
        {idxBRACKETS, 0, "mat[2,0]", nullptr},
        {idxBRACKETS, 0, "v(0)", nullptr},
        {idxBRACKETS, 0, "v[0)", nullptr},
        {idxBRACKETS, 0, "(v[0)]", nullptr},
        {idxBRACKETS, 0, "[v[0]", nullptr},
        {idxBRACKETS, 0, "v[0", nullptr},
        {idxBRACKETS, 0, "v[]", nullptr},
        {idxBRACKETS, 0, "v[0;1]", nullptr},
        {idxBRACKETS, 0, "sin[0]", nullptr},
        {idxBRACKETS, 0, "end", nullptr},
        // like MATLAB
        {idxPARENTHESES, 1, "mat(1,2)", "2"},
        {idxPARENTHESES, 1, "v(end)", "30"},
        {idxPARENTHESES, 1, "[a,b]=max(v)\nb", "3"},
        {idxPARENTHESES, 1, "mat[1,2]", nullptr},
        {idxPARENTHESES, 1, "v(0)", nullptr},
        {idxPARENTHESES, 1, "v(:]", nullptr},
        // other combinations
        {idxPARENTHESES, 0, "mat(0,1)", "2"},
        {idxPARENTHESES, 0, "v(0:end)", "[10 20 30]"},
        {idxPARENTHESES, 0, "v(3)", nullptr},
        {idxPARENTHESES, 0, "v[0]", nullptr},
        {idxBRACKETS, 1, "mat[1,2]", "2"},
        {idxBRACKETS, 1, "v[end]", "30"},
        {idxBRACKETS, 1, "v[0]", nullptr},
        {idxBRACKETS, 1, "v(1)", nullptr},
    };

    for (const auto &test : tests)
    {
        for (unsigned package : {pckALL_COMPLEX, pckALL_NON_COMPLEX})
        {
            Value a((float_type)0), b((float_type)0), v(matrix_type(1, 3, std::vector<float_type>{10, 20, 30})),
                mat(matrix_type(2, 3, std::vector<float_type>{1, 4, 2, 5, 3, 6}));

            ParserX parser({.packages = package, .indexStyle = test.style, .indexBase = test.base});
            parser.DefineVar("a", Variable(&a));
            parser.DefineVar("b", Variable(&b));
            parser.DefineVar("v", Variable(&v));
            parser.DefineVar("mat", Variable(&mat));

            // Copies use the same style
            ParserX p(parser);
            ParserTester::c_iCount++;
            std::string sResult;
            bool bOk;
            try
            {
                p.SetExpr(test.szExpr);
                Value result = p.Eval();
                sResult = result.ToString();
                bOk = test.szExpected != nullptr;
                if (bOk)
                {
                    p.SetExpr(test.szExpected);
                    bOk = result == p.Eval();
                }
            }
            catch (ParserError &e)
            {
                sResult = e.GetMsg();
                bOk = test.szExpected == nullptr && e.GetCode() != ecINTERNAL_ERROR && e.GetCode() != ecGENERIC;
            }

            if (!bOk)
            {
                *m_stream << "\n  " << test.szExpr << " (first index " << test.base << "): " << sResult;
                iNumErr++;
            }
        }
    }

    // Only 0 and 1 are valid
    for (int base : {-1, 2})
    {
        ParserTester::c_iCount++;
        try
        {
            ParserX p({.indexBase = base});
            *m_stream << "\n  first index " << base << " accepted";
            iNumErr++;
        }
        catch (ParserError &)
        {}
    }

    Assessment(iNumErr);
    return iNumErr;
}

//---------------------------------------------------------------------------
int ParserTester::TestRange()
{
    int iNumErr = 0;
    *m_stream << "testing ranges...";
    m_bMatlabIndex = true;

    // Expressions yielding the same result. (m2 = [1 2 3;4 5 6;7 8 9], va = [1;2;3])
    const char *szPairs[][2] = {
        // range operator
        {"1:3", "[1 2 3]"},
        {"1 : 3", "[1 2 3]"},
        {"a:c", "[1 2 3]"},
        {"1:2:7", "[1 3 5 7]"},
        {"1:2:8", "[1 3 5 7]"},
        {"3:-1:1", "[3 2 1]"},
        {"-1:1", "[-1 0 1]"},
        {"1:1+2", "[1 2 3]"},
        {"(1:3)'", "[1;2;3]"},
        {"0:0.5:1", "[0 0.5 1]"},
        {"size(0:0.1:0.3)", "[1 4]"},
        {"size(0:0.1:1)", "[1 11]"},
        {"size(1:-0.1:0)", "[1 11]"},
        {"4503599627370497:4503599627370497", "4503599627370497"},
        {"4503599627370496:4503599627370497", "[4503599627370496 4503599627370497]"},
        {"4503599627370497:-1:4503599627370496", "[4503599627370497 4503599627370496]"},
        {"-1125899906842625:-1125899906842624", "[-1125899906842625 -1125899906842624]"},
        {"1125899906842624:1125899906842624.5", "1125899906842624"},
        {"18446744073709551615:18446744073709551615", "18446744073709551615"},
        {"1:1", "1"},
        {"[1:3 5]", "[1 2 3 5]"},
        {"[1:2;3:4]", "[1 2;3 4]"},
        {"sum(1,(1:3)(2))", "3"},
        // conditional operator
        {"a>b ? (1:3) : 5", "5"},
        {"a<b ? (1:3) : 5", "[1 2 3]"},
        {"a<b ? va(2:3) : 5", "[2;3]"},
        {"[a<b ? 1 : 2, 3:4]", "[1 3 4]"},
        // selecting elements
        {"va(2:3)", "[2;3]"},
        {"va'(2:3)", "[2 3]"},
        {"va([3 1])", "[3;1]"},
        {"va([3;1])", "[3;1]"},
        {"va'([3;1])", "[3 1]"},
        {"va([1 2;3 1])", "[1 2;3 1]"},
        {"va(:)", "[1;2;3]"},
        {"va'(:)", "[1;2;3]"},
        {"a([1 1 1])", "[1 1 1]"},
        {"m2(2)", "4"},
        {"m2([1 2])", "[1 4]"},
        {"m2([1;2])", "[1;4]"},
        {"m2(:)", "[1;4;7;2;5;8;3;6;9]"},
        {"m2(1,:)", "[1 2 3]"},
        {"m2(:,1)", "[1;4;7]"},
        {"m2( : , 1 )", "[1;4;7]"},
        {"m2(:,:)", "m2"},
        {"m2(1:2,2:3)", "[2 3;5 6]"},
        {"m2([3 1],[1 3])", "[7 9;1 3]"},
        {"m2(2,2:3)(1)", "5"},
        // end
        {"va(end)", "3"},
        {"va(end-1)", "2"},
        {"va(2:end)", "[2;3]"},
        {"va(end:-1:1)", "[3;2;1]"},
        {"va([1 end])", "[1;3]"},
        {"va(min(end,2))", "2"},
        {"va((end))", "3"},
        {"m2(end)", "9"},
        {"m2(end,1)", "7"},
        {"[1 2 3;4 5 6](end,end)", "6"},
        {"[1 2 3;4 5 6](1,end)", "3"},
        {"m2(2:end,end)", "[6;9]"},
        {"m2(va(end),va(end-1))", "8"},
        {"va(a>b ? 1 : end)", "3"},
        {"va(a<b ? end : 1)", "3"},
        {"a+va(a>b ? 1 : va(end))*2+va(end)", "10"},
    };

    for (const auto &sz : szPairs)
        iNumErr += PairTest(sz[0], sz[1]);

    iNumErr += EqnTest("a=1:3\na(2)=7\na(2)+a(end)", (float_type)10.0, true);
    iNumErr += ThrowTest("1:1e12", ecEVAL);
    iNumErr += ThrowTest("va:3", ecEVAL);
    iNumErr += ThrowTest("1:2:3:4", ecMISPLACED_COLON);
    iNumErr += ThrowTest("1:", ecUNEXPECTED_EOF);
    iNumErr += ThrowTest("1::3", ecMISPLACED_COLON);
    iNumErr += ThrowTest("a>b ? 1:3 : 5", ecMISPLACED_COLON);
    iNumErr += ThrowTest("sin(:)", ecMISPLACED_COLON);
    iNumErr += ThrowTest("[:]", ecMISPLACED_COLON);
    iNumErr += ThrowTest("va(:+1)", ecUNEXPECTED_VAL);
    iNumErr += ThrowTest("va(4)", ecINDEX_OUT_OF_BOUNDS, -1, "va");
    iNumErr += ThrowTest("va(2:4)", ecINDEX_OUT_OF_BOUNDS, -1, "va");
    iNumErr += ThrowTest("va(0:2)", ecINDEX_OUT_OF_BOUNDS);
    iNumErr += ThrowTest("va(end+1)", ecINDEX_OUT_OF_BOUNDS);
    iNumErr += ThrowTest("va(1:0.5:2)", ecTYPE_CONFLICT_IDX);
    iNumErr += ThrowTest("m2(1,2,end)", ecINDEX_DIMENSION);

    Assessment(iNumErr);
    return iNumErr;
}

//---------------------------------------------------------------------------
int ParserTester::TestBinOp()
{
    int iNumErr = 0;
    *m_stream << "testing binary operators...";
    float_type a = 1;

    // standard aperators
    iNumErr += EqnTest("1+7", (float_type)8.0, true);
    iNumErr += EqnTest("10-1", (float_type)9.0, true);
    iNumErr += EqnTest("3*4", (float_type)12.0, true);
    iNumErr += EqnTest("10/2", (float_type)5.0, true);
    // operator associativity
    iNumErr += EqnTest("2^2^3", (float_type)256.0, true);
    iNumErr += EqnTest("3+4*2/(1-5)^2^3", (float_type)3.0001220703125, true);
    iNumErr += EqnTest("1/2/3", (float_type)1.0 / (float_type)6.0, true);

    // operator precedencs
    iNumErr += EqnTest("1+2-3*4/5^6", (float_type)2.99923, true);
    iNumErr += EqnTest("a+b-c*4/5^6", (float_type)2.99923, true);
    iNumErr += EqnTest("1^2/3*4-5+6", (float_type)2.3333, true);
    iNumErr += EqnTest("a^b/c*4-5+6", (float_type)2.3333, true);
    iNumErr += EqnTest("1+2*3", (float_type)7.0, true);
    iNumErr += EqnTest("a+b*c", (float_type)7.0, true);
    iNumErr += EqnTest("(1+2)*3", (float_type)9.0, true);
    iNumErr += EqnTest("(a+b)*c", (float_type)9.0, true);
    iNumErr += EqnTest("(1+2)*(-3)", (float_type)-9.0, true);
    iNumErr += EqnTest("(a+b)*(-c)", (float_type)-9.0, true);
    iNumErr += EqnTest("2/4", (float_type)0.5, true);
    iNumErr += EqnTest("4&4", 4.0, true);
    iNumErr += EqnTest("2+2&(a+b+c)", 4.0, true);
    iNumErr += EqnTest("3&3", 3.0, true);
    iNumErr += EqnTest("c&3", 3.0, true);
    iNumErr += EqnTest("(c)&3", 3.0, true);
    iNumErr += EqnTest("(a+b)&3", 3.0, true);
    iNumErr += EqnTest("(a+b+c)&6", 6.0, true);
    iNumErr += EqnTest("(1+2+3)&6", 6.0, true);
    iNumErr += EqnTest("3&c", 3.0, true);
    iNumErr += EqnTest("(a<<1)+2", 4.0, true);
    iNumErr += EqnTest("(a<<2)+2", 6.0, true);
    iNumErr += EqnTest("(a<<3)+2", 10.0, true);
    iNumErr += EqnTest("(a<<4)+2", 18.0, true);
    iNumErr += EqnTest("(a<<5)+2", 34.0, true);
    iNumErr += EqnTest("1<<31", (float_type)2147483648, true);
    iNumErr += EqnTest("-1<<31", (float_type)-2147483648.0, true);
    iNumErr += EqnTest("1<<45", (float_type)35184372088832.0, true);
    iNumErr += EqnTest("-1<<45", (float_type)-35184372088832.0, true);
    iNumErr += EqnTest("8<<-2", 2.0, true);
    iNumErr += EqnTest("8<<-4", 0.0, true);
    // Issue 25
    iNumErr += ThrowTest("55<<2222222", ecOVERFLOW);
    // Issue 16
    iNumErr += EqnTest("true  == true && false", true == true && false, true);
    iNumErr += EqnTest("false == true && false", false == true && false, true);
    iNumErr += EqnTest("a==1.0 && a==1.0", a == 1.0 && a == 1.0, true);

    // bool operators for comparing values
    iNumErr += EqnTest("a<b", true, true);
    iNumErr += EqnTest("b>a", true, true);
    iNumErr += EqnTest("a>a", false, true);
    iNumErr += EqnTest("a<a", false, true);
    iNumErr += EqnTest("a>a", false, true);
    iNumErr += EqnTest("a<=a", true, true);
    iNumErr += EqnTest("a<=b", true, true);
    iNumErr += EqnTest("b<=a", false, true);
    iNumErr += EqnTest("a>=a", true, true);
    iNumErr += EqnTest("b>=a", true, true);
    iNumErr += EqnTest("a>=b", false, true);
    // The following equations were raising type conflict errors once
    // since the result of sqrt(1) is 1 which is an integer as fas as muParserX
    // is concerned:
    iNumErr += EqnTest("sqrt(a)<sin(8)", false, true);
    iNumErr += EqnTest("sqrt(a)<=sin(8)", false, true);
    iNumErr += EqnTest("sqrt(a)>sin(8)", true, true);
    iNumErr += EqnTest("sqrt(a)>=sin(8)", true, true);
    iNumErr += EqnTest("sqrt(a)==sin(8)", false, true);
    iNumErr += EqnTest("sqrt(a)!=sin(8)", true, true);
    iNumErr += EqnTest("sqrt(a)+1.01", (float_type)2.01, true);
    iNumErr += EqnTest("sqrt(a)-1.01", (float_type)-0.01, true);

    // interaction with sign operator
    iNumErr += EqnTest("3-(-a)", 4.0, true);
    iNumErr += EqnTest("3--a", 4.0, true);

    // Problems with small bogus real/imag values introduced due to limited floating point accuracy
    iNumErr += EqnTest(
        "(-2)^3", -8.0,
        true); // may introduce incorrect imaginary value (When computed with the log/exp formula: -8 + 2.93e-15i)
    iNumErr += EqnTest(
        "imag((-2)^3)==0", true,
        true); // may introduce incorrect imaginary value (When computed with the log/exp formula: -8 + 2.93e-15i)

    // issue #112 (https://github.com/beltoforion/muparserx/issues/122)
    iNumErr += EqnTest(
        "123==\"abc\"", false,
        true); // may introduce incorrect imaginary value (When computed with the log/exp formula: -8 + 2.93e-15i)

    // Bit operators need integers
    for (const std::string sOprt : {"&", "|", "<<", ">>"})
    {
        for (const std::string sArg : {"1.5", "\"a\"", "true"})
        {
            iNumErr += ThrowTest(sArg + sOprt + "2", ecEVAL);
            iNumErr += ThrowTest("2" + sOprt + sArg, ecEVAL);
        }
    }
    iNumErr += ThrowTest("1 << 100", ecOVERFLOW);
    iNumErr += ThrowTest("1 >> -100", ecOVERFLOW);
    iNumErr += EqnTest("(a+1)^5", 32., true);

    Assessment(iNumErr);
    return iNumErr;
}

//---------------------------------------------------------------------------
int ParserTester::TestIfElse()
{
    int iNumErr = 0;
    *m_stream << "testing if-else conditional...";

    float_type a = 1;

    // test case copied from muparser (https://oss-fuzz.com/testcase-detail/4777121158529024)
    iNumErr += ThrowTest("3!=min(false?2>2,2>5,1:6)", ecUNEXPECTED_COMMA);

    // test case copied from muparser (https://bugs.chromium.org/p/oss-fuzz/issues/detail?id=22922#c1)
    iNumErr += ThrowTest("1?2:0?(7:1)", ecMISSING_ELSE_CLAUSE);

    //  test case copied from muparser (https://bugs.chromium.org/p/oss-fuzz/issues/detail?id=23410)
    // with variations
    iNumErr += ThrowTest(R"(false ? 4 : "", ? 4 : "", ? 4 : "")", ecUNEXPECTED_COMMA);
    iNumErr += EqnTest(R"(false ? "four" : 4)", (int_type)4, true);
    iNumErr += EqnTest(R"(true ? "four" : 4)", "four", true);
    iNumErr += EqnTest(R"(true ? "foo" : "bar")", "foo", true);

    // test case and variations copied from muparser https://bugs.chromium.org/p/oss-fuzz/issues/detail?id=22938
    iNumErr += ThrowTest("sum(false?1,0,0:3)", ecUNEXPECTED_COMMA);
    iNumErr += ThrowTest("sum(false?(1,0,0):3)", ecUNEXPECTED_COMMA);
    iNumErr += ThrowTest("sum(2>3?2,4,2:4)", ecUNEXPECTED_COMMA);
    iNumErr += ThrowTest("sum(2>3?2,4,sin(2):4)", ecUNEXPECTED_COMMA);
    iNumErr += ThrowTest("sum(2>3?sin(2),4,2:4)", ecUNEXPECTED_COMMA);
    iNumErr += ThrowTest("sum(2>3?sin(a),4,2:4)", ecUNEXPECTED_COMMA);
    iNumErr += ThrowTest("sum(2>3?sin(2),4,2:4)", ecUNEXPECTED_COMMA);

    // Test error detection
    iNumErr += ThrowTest(": 2", ecMISPLACED_COLON);
    iNumErr += ThrowTest("? 1 : 2", ecUNEXPECTED_CONDITIONAL);
    iNumErr += ThrowTest("(a<b) ? (b<c) ? 1 : 2", ecMISSING_ELSE_CLAUSE);
    iNumErr += ThrowTest("(a<b) ? 1", ecMISSING_ELSE_CLAUSE);
    iNumErr += ThrowTest("(a<b) ? a", ecMISSING_ELSE_CLAUSE);
    iNumErr += ThrowTest("(a<b) ? a+b", ecMISSING_ELSE_CLAUSE);
    iNumErr += ThrowTest("(true) ? 1 : 2 : 3", ecMISPLACED_COLON);

    iNumErr += ThrowTest("1==?", ecUNEXPECTED_CONDITIONAL);
    iNumErr += ThrowTest("1+?", ecUNEXPECTED_CONDITIONAL); // bin oprt + ?
    iNumErr += ThrowTest("1!?", ecUNEXPECTED_CONDITIONAL); // postfix + ?
    iNumErr += ThrowTest("-?", ecUNEXPECTED_CONDITIONAL);  // infix + ?

    iNumErr += EqnTest("(true) ? 128 : 255", 128.0, true);
    iNumErr += EqnTest("(1<2) ? 128 : 255", 128.0, true);
    iNumErr += EqnTest("(a<b) ? 128 : 255", 128.0, true);
    iNumErr += EqnTest("((a>b) ? true : false) ? 1 : 2", 2.0, true);
    iNumErr += EqnTest("((a>b) ? true : false) ? 1 : sum((a>b) ? 1 : 2)", 2.0, true);
    iNumErr += EqnTest("((a>b) ? false : true) ? 1 : sum((a>b) ? 1 : 2)", 1.0, true);
    iNumErr += EqnTest("(true) ? 10 : 11", 10.0, true);
    iNumErr += EqnTest("(true) ? a+b : c+d", 3.0, true);
    iNumErr += EqnTest("(true) ? false : true", false, true);
    iNumErr += EqnTest("(false) ? 10 : 11", 11.0, true);
    iNumErr += EqnTest("(false) ? a+b : c+d", 1.0, true);
    iNumErr += EqnTest("(false) ? false : true", true, true);
    iNumErr += EqnTest("(a<b) ? 10 : 11", 10.0, true);
    iNumErr += EqnTest("(a>b) ? 10 : 11", 11.0, true);
    iNumErr += EqnTest("(a<b) ? c : d", 3.0, true);
    iNumErr += EqnTest("(a>b) ? c : d", -2.0, true);
    iNumErr += EqnTest("(a>b) ? true : false", false, true);

    // With multiarg functions
    iNumErr += EqnTest("sum((a>b) ? 1 : 2)", 2.0, true);
    iNumErr += EqnTest("sum((a>b) ? 1 : 2, 100)", 102.0, true);
    iNumErr += EqnTest("sum((true) ? 1 : 2)", 1.0, true);
    iNumErr += EqnTest("sum((true) ? 1 : 2, 100)", 101.0, true);
    iNumErr += EqnTest("sum(3, (a>b) ? 3 : 10)", 13.0, true);
    iNumErr += EqnTest("sum(3, (a<b) ? 3 : 10)", 6., true);
    iNumErr += EqnTest("sum(3, (a>b) ? 3 : 10)*10", 130.0, true);
    iNumErr += EqnTest("sum(3, (a<b) ? 3 : 10)*10", 60.0, true);
    iNumErr += EqnTest("10*sum(3, (a>b) ? 3 : 10)", 130.0, true);
    iNumErr += EqnTest("10*sum(3, (a<b) ? 3 : 10)", 60.0, true);
    iNumErr += EqnTest("(a<b) ? sum(3, (a<b) ? 3 : 10)*10 : 99", 60.0, true);
    iNumErr += EqnTest("(a>b) ? sum(3, (a<b) ? 3 : 10)*10 : 99", 99.0, true);
    iNumErr += EqnTest("(a<b) ? sum(3, (a<b) ? 3 : 10,10,20)*10 : 99", 360.0, true);
    iNumErr += EqnTest("(a>b) ? sum(3, (a<b) ? 3 : 10,10,20)*10 : 99", 99.0, true);
    iNumErr += EqnTest("(a>b) ? sum(3, (a<b) ? 3 : 10,10,20)*10 : sum(3, (a<b) ? 3 : 10)*10", 60.0, true);

    iNumErr += EqnTest("(a<b)&&(a<b) ? 128 : 255", 128.0, true);
    iNumErr += EqnTest("(a>b)&&(a<b) ? 128 : 255", 255.0, true);
    iNumErr += EqnTest("(1<2)&&(1<2) ? 128 : 255", 128.0, true);
    iNumErr += EqnTest("(1>2)&&(1<2) ? 128 : 255", 255.0, true);
    iNumErr += EqnTest("((1<2)&&(1<2)) ? 128 : 255", 128.0, true);
    iNumErr += EqnTest("((1>2)&&(1<2)) ? 128 : 255", 255.0, true);
    iNumErr += EqnTest("((a<b)&&(a<b)) ? 128 : 255", 128.0, true);
    iNumErr += EqnTest("((a>b)&&(a<b)) ? 128 : 255", 255.0, true);

    // nested conditionals with brackets
    iNumErr += EqnTest("(a<b) ? ((b<c) ? 2*(a+b) : 2) : 3", 6., true);
    iNumErr += EqnTest("(a<b) ? 3 : ((b<c) ? 2*(a+b) : 2)", 3., true);
    iNumErr += EqnTest("(a<b) ? ((b>c) ? 1 : 2) : 3", 2., true);
    iNumErr += EqnTest("(a>b) ? ((b<c) ? 1 : 2) : 3", 3., true);
    iNumErr += EqnTest("(a>b) ? ((b>c) ? 1 : 2) : 3", 3., true);

    // nested conditionals without brackets
    iNumErr += EqnTest("(a<b) ? (b<c) ? 1 : 2 : 3", 1., true);
    iNumErr += EqnTest("(a<b) ? (b>c) ? 1 : 2 : 3", 2., true);
    iNumErr += EqnTest("(a>b) ? (b<c) ? 1 : 2 : 3", 3., true);
    iNumErr += EqnTest("(a>b) ? (b>c) ? 1 : 2 : 3", 3., true);

    // Neue Tests
    iNumErr += EqnTest("(a<b)&&(a<b) ? 128 : 255", 128., true);
    iNumErr += EqnTest("(a>b)&&(a<b) ? 128 : 255", 255., true);
    iNumErr += EqnTest("(1<2)&&(1<2) ? 128 : 255", 128., true);
    iNumErr += EqnTest("(1>2)&&(1<2) ? 128 : 255", 255., true);
    iNumErr += EqnTest("((1<2)&&(1<2)) ? 128 : 255", 128., true);
    iNumErr += EqnTest("((1>2)&&(1<2)) ? 128 : 255", 255., true);
    iNumErr += EqnTest("((a<b)&&(a<b)) ? 128 : 255", 128., true);
    iNumErr += EqnTest("((a>b)&&(a<b)) ? 128 : 255", 255., true);

    iNumErr += EqnTest("1>0 ? 1>2 ? 128 : 255 : 1>0 ? 32 : 64", 255., true);
    iNumErr += EqnTest("1>0 ? 1>2 ? 128 : 255 :(1>0 ? 32 : 64)", 255., true);
    iNumErr += EqnTest("1>0 ? 1>0 ? 128 : 255 : 1>2 ? 32 : 64", 128., true);
    iNumErr += EqnTest("1>0 ? 1>0 ? 128 : 255 :(1>2 ? 32 : 64)", 128., true);
    iNumErr += EqnTest("1>2 ? 1>2 ? 128 : 255 : 1>0 ? 32 : 64", 32., true);
    iNumErr += EqnTest("1>2 ? 1>0 ? 128 : 255 : 1>2 ? 32 : 64", 64., true);
    iNumErr += EqnTest("1>0 ? 50 :  1>0 ? 128 : 255", 50., true);
    iNumErr += EqnTest("1>0 ? 50 : (1>0 ? 128 : 255)", 50., true);
    iNumErr += EqnTest("1>0 ? 1>0 ? 128 : 255 : 50", 128., true);
    iNumErr += EqnTest("1>2 ? 1>2 ? 128 : 255 : 1>0 ? 32 : 1>2 ? 64 : 16", 32., true);
    iNumErr += EqnTest("1>2 ? 1>2 ? 128 : 255 : 1>0 ? 32 :(1>2 ? 64 : 16)", 32., true);
    iNumErr += EqnTest("1>0 ? 1>2 ? 128 : 255 :  1>0 ? 32 :1>2 ? 64 : 16", 255., true);
    iNumErr += EqnTest("1>0 ? 1>2 ? 128 : 255 : (1>0 ? 32 :1>2 ? 64 : 16)", 255., true);
    iNumErr += EqnTest("true ? false ? 128 : 255 : true ? 32 : 64", 255., true);

    // assignment operators
    iNumErr += EqnTest("a= false ? 128 : 255", 255., true);
    iNumErr += EqnTest("a=((a>b)&&(a<b)) ? 128 : 255", 255., true);
    iNumErr += EqnTest("c=(a<b)&&(a<b) ? 128 : 255", 128., true);

    iNumErr += EqnTest("a=true?b=true?3:4:5", 3., true);
    iNumErr += EqnTest("a=false?b=true?3:4:5", 5., true);

    iNumErr += EqnTest("a=true?5:b=true?3:4", 5., true);
    iNumErr += EqnTest("a=false?5:b=true?3:4", 3., true);

    // Issue 42:  	?: operator must be last in expression
    // (Issue 42)
    iNumErr += EqnTest("abs(0.1) < 0.25 ? (-1) : (1) + 1", fabs(0.1) < 0.25 ? (-1.) : (1.) + 1, true);
    iNumErr += EqnTest("abs(a) < 0.25 ? (-1) : (1) + 1", fabs(a) < 0.25 ? (-1.) : (1.) + 1, true);
    iNumErr += EqnTest("(abs(a) < 0.25 ? -1 : 1)", (abs(a) < 0.25 ? -1. : 1.), true);

    Assessment(iNumErr);
    return iNumErr;
}

//---------------------------------------------------------------------------
int ParserTester::TestEqn()
{
    int iNumErr = 0;
    *m_stream << "testing sample equations...";

    // test case copied from muparser: https://oss-fuzz.com/testcase-detail/5106868061208576
    iNumErr +=
        ThrowTest(R"("","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","",8)",
                  ecUNEXPECTED_COMMA);
    iNumErr += ThrowTest(R"("","",9)", ecUNEXPECTED_COMMA);

    // test case copied from muparser: https://bugs.chromium.org/p/oss-fuzz/issues/detail?id=23330#c1
    iNumErr += ThrowTest("6, +, +, +, +, +, +, +, +, +, +, +, +, +, +, 1, +, +, +, +, +, +, +, +, +, +, +, +, +, +, +, "
                         "+, +, +, +, +, +, +, +, +, +, +, +, +, +, +, +, +",
                         ecUNEXPECTED_COMMA);

    ;
    iNumErr += EqnTest("1e5000", std::numeric_limits<float_type>::infinity(), true);
    iNumErr += EqnTest("-1e5000", -std::numeric_limits<float_type>::infinity(), true);

    iNumErr += EqnTest("-2--8", (float_type)6.0, true);
    iNumErr += EqnTest("2*(a=9)*3", 54., true);

    // Functions
    iNumErr += EqnTest("10*strlength(upper(\"12345\"))", 50., true);

    // hex value recognition
    iNumErr += EqnTest("0xff", 255., true);
    iNumErr += EqnTest("10+0xff", 265., true);
    iNumErr += EqnTest("0xff+10", 265., true);
    iNumErr += EqnTest("10*0xff", 2550., true);
    iNumErr += EqnTest("0xff*10", 2550., true);
    iNumErr += EqnTest("10+0xff+1", 266., true);
    iNumErr += EqnTest("1+0xff+10", 266., true);

    // ...
    iNumErr += EqnTest("exp(ln(7))", 7., true);
    iNumErr += EqnTest("e^ln(7)", 7., true);
    iNumErr += EqnTest("e^(ln(7))", 7., true);
    iNumErr += EqnTest("(e^(ln(7)))", 7., true);
    iNumErr += EqnTest("1-(e^(ln(7)))", -6., true);
    iNumErr += EqnTest("2*(e^(ln(7)))", 14., true);
    iNumErr += EqnTest("10^log10(5)", 5., true);
    iNumErr += EqnTest("10^log10(5)", 5., true);
    iNumErr += EqnTest("2^log2(4)", (float_type)4.0, true);
    iNumErr += EqnTest("-(sin(0)+1)", (float_type)-1.0, true);
    iNumErr += EqnTest("-(2^1.1)", (float_type)-2.14354692, true);

    // infix + postfix operator in arguments for binary operators (Reference: Matlab)
    iNumErr += EqnTest("-sin(8)*1m*6", (float_type)-0.00593615, true);
    iNumErr += EqnTest("-sin(8)*1m/6", (float_type)-1.6489e-4, true);
    iNumErr += EqnTest("-sin(8)*1m+6", (float_type)5.99901, true);
    iNumErr += EqnTest("-sin(8)*1m-6", (float_type)-6.000989, true);

    iNumErr += EqnTest("(cos(2.41)/b)", (float_type)-0.372056, true);

    // long formula (Reference: Matlab)
    iNumErr += EqnTest(
        "(((-9))-e/(((((((pi-(((-7)+(-3)/4/e))))/(((-5))-2)-((pi+(-0))*(sqrt((e+e))*(-8))*(((-pi)+(-pi)-(-9)*(6*5))"
        "/(-e)-e))/2)/((((sqrt(2/(-e)+6)-(4-2))+((5/(-2))/(1*(-pi)+3))/8)*pi*((pi/((-2)/(-6)*1*(-1))*(-6)+(-e)))))/"
        "((e+(-2)+(-e)*((((-3)*9+(-e)))+(-9)))))))-((((e-7+(((5/pi-(3/1+pi)))))/e)/(-5))/(sqrt((((((1+(-7))))+((((-"
        "e)*(-e)))-8))*(-5)/((-e)))*(-6)-((((((-2)-(-9)-(-e)-1)/3))))/(sqrt((8+(e-((-6))+(9*(-9))))*(((3+2-8))*(7+6"
        "+(-5))+((0/(-e)*(-pi))+7)))+(((((-e)/e/e)+((-6)*5)*e+(3+(-5)/pi))))+pi))/sqrt((((9))+((((pi))-8+2))+pi))/e"
        "*4)*((-5)/(((-pi))*(sqrt(e)))))-(((((((-e)*(e)-pi))/4+(pi)*(-9)))))))+(-pi)",
        (float_type)-12.23016549, true);

    // long formula (Reference: Matlab)
    iNumErr += EqnTest("1+2-3*4/5^6*(2*(1-5+(3*7^9)*(4+6*7-3)))+12", (float_type)-7995810.09926, true);

    /* <ibg 20100321 atan currently unsupported/>

    // long formula (Reference: Matlab)
    iNumErr += EqnTest(
    "(atan(sin((((((((((((((((pi/cos((a/((((0.53-b)-pi)*e)/b))))+2.51)+a)-0.54)/0.98)+b)*b)+e)/a)+b)+a)+b)+pi)/e"
    ")+a)))*2.77)", -2.16995656, true);
    */

    Assessment(iNumErr);
    return iNumErr;
}

//---------------------------------------------------------------------------
int ParserTester::TestScript()
{
    int iNumErr = 0;
    *m_stream << "testing script features...";

    // Test error detection
    iNumErr += ThrowTest("sin(\n", ecUNEXPECTED_NEWLINE);
    iNumErr += ThrowTest("1+\n", ecUNEXPECTED_NEWLINE);
    iNumErr += ThrowTest("a*\n", ecUNEXPECTED_NEWLINE);
    iNumErr += ThrowTest("va[\n", ecUNEXPECTED_NEWLINE);
    iNumErr += ThrowTest("(true) ? \n", ecUNEXPECTED_NEWLINE);
    iNumErr += ThrowTest("(true) ? 10:\n", ecUNEXPECTED_NEWLINE);
    iNumErr += ThrowTest("1+;2", ecUNEXPECTED_NEWLINE);
    iNumErr += ThrowTest("sin(;1)", ecUNEXPECTED_NEWLINE);
    iNumErr += ThrowTest("sin(1;2)", ecMISSING_PARENS);
    iNumErr += ThrowTest("true ? 1; 2", ecMISSING_ELSE_CLAUSE);
    iNumErr += ThrowTest(";", ecUNEXPECTED_EOF);
    iNumErr += ThrowTest(";\n;", ecUNEXPECTED_EOF);

    // Expressions spanning multiple lines
    iNumErr += EqnTest("a=1\n"
                       "b=2\n"
                       "c=3\n"
                       "a+b+c",
                       6., true);

    // Ending an expression with a newline
    iNumErr += EqnTest("3\n", 3., true);
    iNumErr += EqnTest("1+2\n", 3., true);
    iNumErr += EqnTest("\n1+2\n", 3., true);
    iNumErr += EqnTest("\n1+2\n\na+b", 3., true);

    // Statements separated by a semicolon, the result is the one of the last statement
    iNumErr += EqnTest("a=10;b=20;c=12", 12., true);
    iNumErr += EqnTest("a=10;b=20;c=12;", 12., true);
    iNumErr += EqnTest("a=10; b=20 ;; a+b", 30., true);
    iNumErr += EqnTest("a=10;\nb=20; # a;b\na+b;\n", 30., true);
    iNumErr += EqnTest(";1+2", 3., true);
    iNumErr += EqnTest("1+2;", 3., true);
    iNumErr += EqnTest("[1 2;3 4]; 5", 5., true);
    iNumErr += EqnTest("[a,b]=max([3 9]); a", 9., true);
    iNumErr += EqnTest("\"a;b\"", "a;b", true);

    // Flood model from the documentation of OpenTURNS: several statements, intermediate values and two results
    {
        float_type Q = 1013, Ks = 30, Zv = 50, Zm = 55, Hd = 8, Zb = 55.5, L = 5000, B = 300, H = 0, S = 0;
        ParserX p({.autoCreateVar = true});
        p.DefineVar("Q", &Q);
        p.DefineVar("Ks", &Ks);
        p.DefineVar("Zv", &Zv);
        p.DefineVar("Zm", &Zm);
        p.DefineVar("Hd", &Hd);
        p.DefineVar("Zb", &Zb);
        p.DefineVar("L", &L);
        p.DefineVar("B", &B);
        p.DefineVar("H", &H);
        p.DefineVar("S", &S);
        p.SetExpr("alpha = (Zm - Zv)/L;\n"
                  "H = (Q / (Ks * B * sqrt(alpha)))^(3.0 / 5.0);\n"
                  "Zc = H + Zv;\n"
                  "Zd = Zb + Hd;\n"
                  "S = Zc - Zd");

        for (float_type flow : {1013, 2000, 1013})
        {
            ParserTester::c_iCount++;
            try
            {
                Q = flow;
                const float_type last = p.EvalFloat();
                const float_type h = std::pow(Q / (Ks * B * std::sqrt((Zm - Zv) / L)), (float_type)3 / 5);

                // The documentation lists the results of the first flow rate: 2.142 and -11.358
                if ((Q == 1013 && (std::abs(H - 2.142) > 0.0005 || std::abs(S + 11.358) > 0.0005)) ||
                    std::abs(H / h - 1) > 1e-12 || std::abs(S - (h + Zv - Zb - Hd)) > 1e-12 || last != S)
                {
                    *m_stream << "\n  flood model: H = " << H << " and S = " << S << " for Q = " << Q;
                    iNumErr++;
                }
            }
            catch (ParserError &e)
            {
                *m_stream << "\n  flood model: " << e.GetMsg();
                iNumErr++;
            }
        }
    }

    Assessment(iNumErr);
    return iNumErr;
}

//---------------------------------------------------------------------------
/** \brief Functions of numbers and vectors available in all packages. */
int ParserTester::TestFunctions()
{
    int iNumErr = 0;
    *m_stream << "testing functions...";

    const float_type nan = std::numeric_limits<float_type>::quiet_NaN();
    const struct
    {
        const char *szExpr;
        Value result;
    } tests[] = {
        // Halves are rounded away from zero
        {"round(a)", 3.0},
        {"round(-a)", -3.0},
        {"round(2.4)", 2.0},
        {"floor(a)", 2.0},
        {"floor(-a)", -3.0},
        {"ceil(a)", 3.0},
        {"ceil(-a)", -2.0},
        {"fix(a)", 2.0},
        {"fix(-a)", -2.0},
        // The rounding error of x+0.5 must not change the result
        {"round(0.49999999999999994)", 0.0},
        {"round(-0.49999999999999994)", 0.0},
        {"round(4503599627370497)", 4503599627370497.0},
        {"sign(a)", 1.0},
        {"sign(-a)", -1.0},
        {"sign(a-a)", 0.0},
        {"sign(n)", nan},
        // There is no negative zero
        {"1/round(-0.4)", std::numeric_limits<float_type>::infinity()},
        {"1/ceil(-0.4)", std::numeric_limits<float_type>::infinity()},
        {"1/fix(-0.4)", std::numeric_limits<float_type>::infinity()},
        {"1/mod(-6,3)", std::numeric_limits<float_type>::infinity()},
        {"1/(-1>>1)", std::numeric_limits<float_type>::infinity()},
        {"1/(-1<<-1)", std::numeric_limits<float_type>::infinity()},
        {"1/abs(0*-1)", std::numeric_limits<float_type>::infinity()},
        {"atan2(abs(-0),-1)>0", true},
        // Powers of two are exact
        {"log2(8)", 3.0},
        {"log2(536870912)", 29.0},
        // No overflow or cancellation
        {"abs(asinh(-1e8)+19.113827924512311)<1e-12", true},
        {"abs(asinh(1e200)-461.21016577936911)<1e-12", true},
        {"abs(acosh(1e200)-461.21016577936911)<1e-12", true},
        {"abs(atanh(1e-20)/1e-20-1)<1e-12", true},
        {"abs(atanh(0.5)-0.54930614433405485)<1e-12", true},
        // The sign is the one of the divisor
        {"mod(5,3)", 2.0},
        {"mod(-5,3)", 1.0},
        {"mod(5,-3)", -1.0},
        {"mod(-5,-3)", -2.0},
        {"mod(a,2)", 0.5},
        {"mod(a,0)", 2.5},
        {"rem(-5,3)", -2.0},
        {"sum(mod(1:6,3))", 6.0},
        {"sum(round([1.5 a]))", 5.0},
        {"sum(hypot([3 6],[4 8]))", 15.0},
        {"sum(pow([1 2],2))", 5.0},
        {"cbrt(-8)", -2.0},
        {"atan2(0,1)", 0.0},
        {"prod(2,3,a)", 15.0},
        {"prod(a)", 2.5},
        {"prod(1:5)", 120.0},
        {"mean(1,2,6)", 3.0},
        {"mean(a)", 2.5},
        {"mean([1;2;6])", 3.0},
        {"mean([true true false false])", 0.5},
        {"median(3,1,a)", 2.5},
        {"median([4 1 3 2])", 2.5},
        {"median([4;1;3])", 3.0},
        {"median(a)", 2.5},
        {"median([1 n 2])", nan},
        {"var([1 2 3 4 5])", 2.5},
        {"var(a)", 0.0},
        {"std([2;4;6])", 2.0},
        {"erf(0)", 0.0},
        {"erfc(0)", 1.0},
        {"abs(erf(1)-0.8427007929497149)<1e-15", true},
        {"erf(a)+erfc(a)", 1.0},
        // No cancellation for small numbers
        {"log1p(0)", 0.0},
        {"abs(log1p(1e-20)/1e-20-1)<1e-12", true},
        {"abs(log1p(a)-1.252762968495368)<1e-12", true},
        {"expm1(0)", 0.0},
        {"abs(expm1(1e-20)/1e-20-1)<1e-12", true},
        {"abs(expm1(log1p(a))/a-1)<1e-12", true},
        // No overflow, gamma(1000) is inf
        {"gammaln(1)", 0.0},
        {"abs(gammaln(5)-log(24))<1e-12", true},
        {"abs(gammaln(1000)/5905.220423209181-1)<1e-12", true},
        {"sum(gammaln([1 2]))", 0.0},
        {"abs(normpdf(0)-0.3989422804014327)<1e-15", true},
        {"abs(normpdf(5,3,2)-0.1209853622595717)<1e-15", true},
        {"normcdf(0)", 0.5},
        {"normcdf(a,a)", 0.5},
        {"abs(normcdf(1.96)-0.9750021048517795)<1e-15", true},
        {"abs(normcdf(7,3,2)-0.9772498680518208)<1e-15", true},
        {"abs(normcdf(-10)/7.619853024160527e-24-1)<1e-12", true},
        {"normcdf(1,0,0)", nan},
        {"normpdf(1,0,-1)", nan},
        {"sum(normcdf([0 0],[0 0],1))", 1.0},
        {"dot([1 2 3],[4 5 6])", 32.0},
        {"dot([1;2;3],[4 5 6])", 32.0},
        {"dot(a,2)", 5.0},
        {"dot([1/0 1],[1 0])", std::numeric_limits<float_type>::infinity()},
        {"dot([z 1],[z 2])", 27.0},
        {"dot([z 1],[1 2])", cmplx_type(5, -4)},
        {"all(cross([1 2 3],[4 5 6])==[-3 6 -3])", true},
        {"all(cross([1;2;3],[4 5 6])==[-3;6;-3])", true},
        {"dot(cross([1 2 a],[4 5 6]),[1 2 a])", 0.0},
        {"all(cross([z 0 0],[0 1 0])==[0 0 z])", true},
        {"norm([3 4])", 5.0},
        {"norm([3;4])", 5.0},
        {"norm(-a)", 2.5},
        {"norm(z)", 5.0},
        {"numel(1:4)", 4.0},
        {"numel([1 2;3 4])", 4.0},
        {"numel(a)", 1.0},
        {"isnan(n)", true},
        {"isnan(a)", false},
        {"isnan(z)", false},
        {"isnan(n) ? 1 : 2", 1.0},
        {"any(isnan([1 n]))", true},
    };

    float_type a = 2.5;
    Value n(nan), z(cmplx_type(3, 4));
    const auto define = [&](ParserX &p) {
        p.DefineVar("a", &a);
        p.DefineVar("n", Variable(&n));
        p.DefineVar("z", Variable(&z));
    };

    for (unsigned package : {pckALL_COMPLEX, pckALL_NON_COMPLEX})
    {
        for (const auto &test : tests)
        {
            ParserTester::c_iCount++;
            try
            {
                ParserX p(Options(package)), pGeneral({.packages = package, .optimize = false});
                for (ParserX *pParser : {&p, &pGeneral})
                {
                    define(*pParser);
                    pParser->SetExpr(test.szExpr);
                    for (int i = 0; i < 2; ++i)
                    {
                        const Value res = pParser->Eval();
                        const bool bNan = test.result.GetType() == 'f' && std::isnan(test.result.GetFloat());
                        if (bNan ? !std::isnan(res.GetFloat())
                                 : res != test.result || res.GetType() != test.result.GetType())
                        {
                            *m_stream << "\n  " << test.szExpr << " = " << res << " instead of " << test.result;
                            iNumErr++;
                        }
                    }
                }
            }
            catch (ParserError &e)
            {
                *m_stream << "\n  " << test.szExpr << ": " << e.GetMsg();
                iNumErr++;
            }
        }

        // The imaginary part must not be lost, only vectors are supported
        for (const char *szExpr : {"round(z)",
                                   "floor(z)",
                                   "ceil(z)",
                                   "fix(z)",
                                   "sign(z)",
                                   "mod(z,2)",
                                   "mod(2,z)",
                                   "hypot(z,1)",
                                   "atan2(1,z)",
                                   "cbrt(z)",
                                   "mean(z)",
                                   "prod(z)",
                                   "round(\"a\")",
                                   "isnan(\"a\")",
                                   "norm([1 2;3 4])",
                                   "norm(\"a\")",
                                   "mean()",
                                   "median()",
                                   "median(z)",
                                   "var(z)",
                                   "var(1,2)",
                                   "std(\"a\")",
                                   "erf(z)",
                                   "normcdf(z)",
                                   "normpdf()",
                                   "normpdf(1,2,3,4)",
                                   "randi()",
                                   "dot([1 2],[1 2 3])",
                                   "dot([1 2;3 4],[1 2;3 4])",
                                   "dot([1 2],\"a\")",
                                   "dot([1 2])",
                                   "cross([1 2],[3 4])",
                                   "cross([1 2 3],[1 2])",
                                   "cross(1,2)",
                                   "randi(0)",
                                   "randi(1.5)",
                                   "randi([1 2 3])",
                                   "randi([2 1])",
                                   "randi(3,1,2,3)",
                                   "randn(1,2,3)",
                                   "randn(-1)",
                                   "prod()",
                                   "mod([1 2],[1 2 3])",
                                   "sizeof([1 2])"})
        {
            ParserTester::c_iCount++;
            try
            {
                ParserX p(Options(package));
                define(p);
                p.SetExpr(szExpr);
                const Value res = p.Eval();
                *m_stream << "\n  " << szExpr << " = " << res << " instead of an error";
                iNumErr++;
            }
            catch (ParserError &)
            {}
        }
    }

    // The start value of the random numbers
    for (const char *szExpr : {"rand()", "randn()", "randi(1000000)", "sum(rand(1,3))", "rand()+randn()*randi(9)"})
    {
        ParserTester::c_iCount++;
        const auto values = [szExpr](ParserX p) {
            p.SetExpr(szExpr);
            std::vector<float_type> res(20);
            for (float_type &val : res)
                val = p.Eval().GetFloat();
            return res;
        };

        ParserX p({.seed = 42});
        const std::vector<float_type> res = values(p);
        p.SetExpr("randn(3)+rand(3)");
        p.Eval();
        ParserX pOther;
        const bool bRandom = values(ParserX()) != values(ParserX()) && values(pOther = p) == res;
        if (!bRandom || values(p) != res || values(ParserX({.seed = 42})) != res ||
            values(ParserX({.optimize = false, .seed = 42})) != res || values(ParserX({.seed = 43})) == res ||
            res[0] == res[1])
        {
            *m_stream << "\n  start value of " << szExpr;
            iNumErr++;
        }
    }

    // The same numbers on all platforms
    {
        ParserTester::c_iCount++;
        ParserX p({.seed = 1});
        p.SetExpr("[rand() randi(100) randn()]");
        Value res = p.Eval();
        const double expected[] = {0.13387664401253263, 14, 1.0859449105047105};
        for (int i = 0; i < 3; ++i)
        {
            if (std::abs(res.At(0, i).GetFloat() - expected[i]) > 1e-14)
            {
                *m_stream << "\n  random number " << i << " is " << res.At(0, i) << " instead of " << expected[i];
                iNumErr++;
            }
        }
    }

    // Random numbers. The limits are wide enough for never failing by chance.
    for (const char *szExpr :
         {"v=randn(1,100000); abs(mean(v))<0.05 && abs(std(v)-1)<0.05", "v=randn(1,100000); abs(mean(v.^4)-3)<0.5",
          "v=randi(6,1,10000); min(v)==1 && max(v)==6 && all(v==round(v)) && abs(mean(v)-3.5)<0.3",
          "v=randi([-2 2],1,10000); min(v)==-2 && max(v)==2 && abs(mean(v))<0.3", "randi(1)==1", "randi([5 5])==5",
          "numel(randn(2,3))==6", "numel(randi(3,2))==4", "randn()!=randn()", "randn(1)!=randn(1)",
          "numel(rand(2,3))==6"})
    {
        ParserTester::c_iCount++;
        ParserX p({.autoCreateVar = true});
        p.SetExpr(szExpr);
        for (int i = 0; i < 2; ++i)
        {
            if (!p.Eval().GetBool())
            {
                *m_stream << "\n  " << szExpr << " is false";
                iNumErr++;
            }
        }
    }

    // In the non-complex package this is an error
    ParserTester::c_iCount++;
    try
    {
        ParserX p;
        define(p);
        p.SetExpr("sin(z)");
        p.Eval();
        *m_stream << "\n  sin(z) accepted without complex numbers";
        iNumErr++;
    }
    catch (ParserError &)
    {}

    // Complex results of the inverse functions
    for (const auto &[szExpr, z1] : {std::pair<const char *, const char *>{"sin(asin(2))", "2"},
                                     {"cos(acos(2))", "2"},
                                     {"tan(atan(1+2i))", "1+2i"},
                                     {"sinh(asinh(1+2i))", "1+2i"},
                                     {"cosh(acosh(0.5))", "0.5"},
                                     {"tanh(atanh(2))", "2"}})
    {
        ParserTester::c_iCount++;
        ParserX p(pckALL_COMPLEX);
        p.SetExpr(std::string("abs(") + szExpr + "-(" + z1 + "))");
        if (!(p.Eval().GetFloat() < 1e-12))
        {
            *m_stream << "\n  " << szExpr << " is not " << z1;
            iNumErr++;
        }
    }

    iNumErr += EqnTest("asin(0.5)", std::asin((float_type)0.5), true);
    iNumErr += EqnTest("atan(1)", std::atan((float_type)1), true);

    Assessment(iNumErr);
    return iNumErr;
}

//---------------------------------------------------------------------------
int ParserTester::TestValReader()
{
    int iNumErr = 0;
    *m_stream << "testing value reader...";

    // Hex value reader
    iNumErr += EqnTest("0x1", 1., true);
    iNumErr += EqnTest("0x1+0x2", 3., true);
    iNumErr += EqnTest("0xff", 255., true);

    // Reading of binary values
    iNumErr += EqnTest("0b1", 1., true);
    iNumErr += EqnTest("0b01", 1., true);
    iNumErr += EqnTest("0b11", 3., true);
    iNumErr += EqnTest("0b011", 3., true);
    iNumErr += EqnTest("0b11111111", 255., true);
    iNumErr += EqnTest("b*0b011", 6.0, true);
    iNumErr += EqnTest("0b0000000000000000000000000000000000000001", 1., true);
    iNumErr += EqnTest("0b0011111111111111111111111111111111", 4294967295., true);
    iNumErr += EqnTest("0b0", 0., true);
    iNumErr += EqnTest("0b1111111111111111111111111111111", 2147483647., true);
    iNumErr += EqnTest("0b10000000000000000000000000000000", 2147483648., true);
    iNumErr += EqnTest("0b11111111111111111111111111111111", 4294967295., true);
    iNumErr += EqnTest("0b11111111111111111111111111111111==0xffffffff", true, true);
    iNumErr += ThrowTest("0b100000000000000000000000000000000", ecBINARY_OVERFLOW);

    // string value reader
    iNumErr += EqnTest("\"hallo\"", "hallo", true);

    // boolean value reader
    iNumErr += EqnTest("true", true, true);
    iNumErr += EqnTest("false", false, true);

    // boolean value reader
    iNumErr += EqnTest("true", true, true);
    iNumErr += EqnTest("false", false, true);

    // mixed
    iNumErr += EqnTest("0b011+0xef", 242., true);

    Assessment(iNumErr);
    return iNumErr;
}

//---------------------------------------------------------------------------
/** \brief Expressions taken from the unit tests of muparser.

    All of them are evaluated with and without complex numbers, with and without the optimizer
    and with variables bound to a Value and to a double.
  */
int ParserTester::TestMuparser()
{
    int iNumErr = 0;
    *m_stream << "testing expressions of muparser...";

    const struct
    {
        const char *szExpr;
        float_type result;
    } expressions[] = {
        // Operators and their precedence
        {"a+b*c", 7},
        {"a*b+c", 5},
        {"-2^2", -4},
        {"-(a+b)^2", -9},
        {"(-3)^2", 9},
        {"-(-2^2)", 4},
        {"3+-3^2", -6},
        {"3--a", 4},
        {"3-+a", 2},
        {"-(+2)*sqrt(4)", -4},
        {"-(-a)*2", 2},
        {"2^2^3", 256},
        {"1/2/3", 1.0 / 6.0},
        {"b^-1", 0.5},
        {"b^0", 1},
        {"3+4*2/(1-5)^2^3", 3.0001220703125},
        {"1+2-3*4/5^6", 2.999232},
        {"1^2/3*4-5+6", 7.0 / 3.0},
        {"a+(a<<b)", 5},
        {"a+b<<c", 24},
        {"123 & 456", 72},
        {"12&255", 12},
        {"2*(a|b)", 6},
        {"8 >> 3", 1},
        {"-9 >> 1", -4},
        // Negative numbers are rounded towards zero, muparser rounds down: (-7) >> 1 is -4 there
        {"(-8) >> 1", -4},
        {"(-7) >> 1", -3},
        {"1 << 30", 1073741824},
        {"0 << 31", 0},
        {"0x7fffffff", 2147483647},
        {"0x97 + 0xff", 406},
        {"0xff-1", 254},
        {"2e3", 2000},
        {"2e-3", 0.002},
        {"1.25e+2-2.5e-1+3.75", 128.5},
        {"1+\t\n\v\f\r2", 3},
        {"1+2 # comment", 3},
        {"# comment\n1+2", 3},
        {"1 # first\n+2 # second", 2},
        {"(a+b)^5+strlength(\"a\")", 244},
        // Brackets
        {"(1+ 2*a)", 3},
        {"sqrt((2)+2)", 2},
        {"sqrt(a+(3))", 2},
        {"(1*(2*(3*(4*(5*(6*(7*(a+b))))))))", 15120},
        // Combined constants and variables
        {"2*b*5 + 4*b", 28},
        {"2*a/3", 2.0 / 3.0},
        {"2+b*3+b", 10},
        {"b+2+b*3", 10},
        {"(2*b+1)*4", 20},
        {"4*(2*b+1)", 20},
        // Functions
        {"exp(ln(7))", 7},
        {"1-(e^(ln(7)))", -6},
        {"10^log(5)", 40.68531},
        {"10^log10(5)", 5},
        {"2^log2(4)", 4},
        {"-(2^1.1)", -2.14354692},
        {"(cos(2.41)/b)", -0.372056},
        {"min(4/0,2)", 2},
        {"max(3*a+1, 1)*2", 8},
        {"2*sum(-1,2,-(-a))+2", 6},
        {"sum(1,-max(1,2),3)*2", 4},
        {"sum(1*3, 2*sum(1,2,2), a+2)", 16},
        {"sum(1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,2)", 24},
        {"sum(2000000000,-2000000000,7)", 7},
        // Conditions
        {"a<b ? 128 : 255", 128},
        {"(a>b)&&(a<b) ? 128 : 255", 255},
        {"1>0 ? 1>2 ? 128 : 255 : 1>0 ? 32 : 64", 255},
        {"1>2 ? 1>0 ? 128 : 255 : 1>2 ? 32 : 64", 64},
        {"1>2 ? 1>2 ? 128 : 255 : 1>0 ? 32 : 1>2 ? 64 : 16", 32},
        {"sum(3, (a>b) ? 3 : 10)*10", 130},
        {"(a>b) ? sum(3, (a<b) ? 3 : 10,10,20)*10 : sum(3, (a<b) ? 3 : 10)*10", 60},
        {"((1/0)>1 && (-1/0)<-1 && ~((0/0)==(0/0))) ? 1 : 0", 1},
        // Assignments
        {"a = 1+sin(b)", 1.909297},
        {"2*(a=b+1)", 6},
        {"(a=b+1)*2", 6},
        // Long expressions, reference: MATLAB
        {"1+2-3*4/5^6*(2*(1-5+(3*7^9)*(4+6*7-3)))+12", -7995810.09926},
        {"(a/((((b+(((e*(((((pi*((((3.45*((pi+a)+pi))+b)+b)*a))+0.68)+e)+a)/a))+a)+b))+b)*a)-pi))", 0.00377999},
        {"(((-9))-e/(((((((pi-(((-7)+(-3)/4/e))))/(((-5))-2)-((pi+(-0))*(sqrt((e+e))*(-8))*(((-pi)+(-pi)-(-9)*(6*5))"
         "/(-e)-e))/2)/((((sqrt(2/(-e)+6)-(4-2))+((5/(-2))/(1*(-pi)+3))/8)*pi*((pi/((-2)/(-6)*1*(-1))*(-6)+(-e)))))/"
         "((e+(-2)+(-e)*((((-3)*9+(-e)))+(-9)))))))-((((e-7+(((5/pi-(3/1+pi)))))/e)/(-5))/(sqrt((((((1+(-7))))+((((-"
         "e)*(-e)))-8))*(-5)/((-e)))*(-6)-((((((-2)-(-9)-(-e)-1)/3))))/(sqrt((8+(e-((-6))+(9*(-9))))*(((3+2-8))*(7+6"
         "+(-5))+((0/(-e)*(-pi))+7)))+(((((-e)/e/e)+((-6)*5)*e+(3+(-5)/pi))))+pi))/sqrt((((9))+((((pi))-8+2))+pi))/e"
         "*4)*((-5)/(((-pi))*(sqrt(e)))))-(((((((-e)*(e)-pi))/4+(pi)*(-9)))))))+(-pi)",
         -12.23016549},
    };

    for (const auto &test : expressions)
    {
        for (int mode = 0; mode < 8; ++mode)
        {
            ParserTester::c_iCount++;
            try
            {
                float_type real[] = {1, 2, 3};
                Value value[] = {1., 2., 3.};
                const char *szName[] = {"a", "b", "c"};

                ParserX p({.packages = (unsigned)((mode & 1) ? pckALL_COMPLEX : pckALL_NON_COMPLEX),
                           .optimize = (mode & 2) != 0});
                for (int i = 0; i < 3; ++i)
                    p.DefineVar(szName[i], (mode & 4) ? Variable(&real[i]) : Variable(&value[i]));
                p.SetExpr(test.szExpr);

                // The first evaluation creates the bytecode
                for (float_type result : {p.Eval().GetFloat(), p.Eval().GetFloat(), p.EvalFloat()})
                {
                    if (!(std::fabs(result - test.result) <= 1e-5 * std::fabs(test.result)))
                    {
                        *m_stream << "\n  " << test.szExpr << " : " << result << "; expected=" << test.result
                                  << " (mode " << mode << ")";
                        iNumErr++;
                    }
                }
            }
            catch (ParserError &e)
            {
                *m_stream << "\n  " << test.szExpr << " : " << e.GetMsg() << " (mode " << mode << ")";
                iNumErr++;
            }
        }
    }

    // Invalid expressions
    iNumErr += ThrowTest("1,", ecUNEXPECTED_COMMA, 1);
    iNumErr += ThrowTest("sin(8),", ecUNEXPECTED_COMMA, 6);
    iNumErr += ThrowTest("(1*a,2,3)", ecUNEXPECTED_COMMA);
    iNumErr += ThrowTest("sum(,)", ecUNEXPECTED_COMMA);
    iNumErr += ThrowTest("sum(1,2,)", ecUNEXPECTED_PARENS);
    iNumErr += ThrowTest("sum(a<b?(1,0,0):3)", ecUNEXPECTED_COMMA);
    iNumErr += ThrowTest("6, +, +, 1, +, +", ecUNEXPECTED_COMMA);
    iNumErr += ThrowTest("\"\",\"\",9", ecUNEXPECTED_COMMA);
    iNumErr += ThrowTest("1+++sin(2)", ecUNEXPECTED_OPERATOR);
    iNumErr += ThrowTest("5+()", ecUNEXPECTED_PARENS);
    iNumErr += ThrowTest("2e", ecUNEXPECTED_VAL);
    iNumErr += ThrowTest("2e*3", ecUNEXPECTED_VAL);
    iNumErr += ThrowTest("1+2e-", ecUNEXPECTED_VAL);
    iNumErr += ThrowTest("2E+", ecUNASSIGNABLE_TOKEN);
    iNumErr += ThrowTest("1+\x01 2", ecUNASSIGNABLE_TOKEN);
    iNumErr += ThrowTest(":3", ecMISPLACED_COLON, 0);
    iNumErr += ThrowTest("(a<b) ? 1 : 2 : 3", ecMISPLACED_COLON);
    iNumErr += ThrowTest("(a<b) ? (b<c) ? 1 : 2", ecMISSING_ELSE_CLAUSE);
    iNumErr += ThrowTest("a+b+c=10", ecASSIGNMENT_TO_VALUE);
    iNumErr += ThrowTest("a=b=3", ecASSIGNMENT_TO_VALUE);
    iNumErr += ThrowTest("3=4", ecASSIGNMENT_TO_VALUE);
    iNumErr += ThrowTest("sin(8)=4", ecASSIGNMENT_TO_VALUE);
    iNumErr += ThrowTest("\"abcd\"+100", ecEVAL);

    iNumErr += ThrowTest("1:0/0", ecDOMAIN_ERROR);

    // Values and variables following each other
    iNumErr += ThrowTest("2 a", ecUNEXPECTED_VAR, 2);
    iNumErr += ThrowTest("a b", ecUNEXPECTED_VAR, 2);
    iNumErr += ThrowTest("a pi", ecUNEXPECTED_VAL, 2);
    iNumErr += ThrowTest("1 2", ecUNEXPECTED_VAL, 2);
    iNumErr += ThrowTest("sin sin(1)", ecUNEXPECTED_FUN, 4);
    iNumErr += ThrowTest("a(1)", ecUNEXPECTED_PARENS, 1);
    iNumErr += ThrowTest("&& a", ecUNEXPECTED_OPERATOR, 0);
    iNumErr += ThrowTest("true && && false", ecUNEXPECTED_OPERATOR, 8);
    iNumErr += ThrowTest("a?", ecUNEXPECTED_EOF, 2);
    iNumErr += ThrowTest("{1}", ecUNEXPECTED_CURLY_BRACKET, 0);
    iNumErr += ThrowTest("(a<b ? 1)", ecMISSING_ELSE_CLAUSE);
    iNumErr += ThrowTest("sin(a<b ? 1)", ecMISSING_ELSE_CLAUSE);
    iNumErr += ThrowTest("va[a<b ? 1]", ecMISSING_ELSE_CLAUSE);
    iNumErr += ThrowTest("a<b ? 1\n2", ecMISSING_ELSE_CLAUSE);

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
    const auto eval = [&](const ParserX &p) { return error([&] { p.Eval(); }); };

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
        p.SetExpr("y=x+1");
        check(eval(p) == ecOUT_OF_MEMORY && eval(p) == ecOUT_OF_MEMORY, "allocation failure during Eval");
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
        p.SetExpr(std::string("2*") + szName);
        check(p.EvalFloat() == 4, std::string("variable name ") + szName);
        check(p.IsVarDefined(szName) && !p.IsConstDefined(szName), "IsVarDefined");
    }

    // Options
    {
        const ParserX p;
        const ParserOptions &opt = p.GetOptions();
        check(opt.packages == pckALL_NON_COMPLEX && p.IsFunDefined("atan2") && !p.IsConstDefined("i"),
              "real numbers are the default");
        check(opt.indexStyle == idxBRACKETS && opt.indexBase == 0, "default of the index operator");
        check(!opt.autoCreateVar && opt.optimize && opt.linAlg && !opt.jit, "other defaults");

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
            p.SetExpr(std::string("-") + szName + "+2*" + szName);
            check(eval(p) == ecNONE && p.EvalFloat() == 3, szName);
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
            p.SetExpr(std::string("-") + szName + "+2*" + szName);
            check(eval(p) == ecNONE && p.EvalFloat() == 3, szName);
        }

        p.DefineConst("trueconst", 7);
        p.SetExpr("false ? 1 : trueconst");
        check(eval(p) == ecNONE && p.EvalFloat() == 7, "trueconst");

        p.DefineVar("trueandfalse", &val);
        p.SetExpr("trueandfalse+1");
        check(eval(p) == ecNONE && p.EvalFloat() == 4, "trueandfalse");

        ptr_cal_type fun(new FunTest0);
        fun->SetIdent("false_f");
        p.DefineFun(fun);
        p.SetExpr("false_f()");
        check(eval(p) == ecNONE && p.EvalFloat() == 0, "false_f()");
    }

    // Removing definitions affects expressions that have already been evaluated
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
                p.SetExpr(test.szExpr);
                check(eval(p) == ecNONE && eval(p) == ecNONE, test.szExpr);

                if (bClear)
                    (p.*test.clear)();
                else
                    (p.*test.remove)(test.szIdent);
                check(eval(p) != ecNONE, std::string(bClear ? "clearing " : "removing ") + test.szIdent);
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
            p.SetExpr("a+b");
            check(p.EvalFloat() == 3 && p.EvalFloat() == 3, "a+b");
            p.SetExpr(szExpr);
            const EErrorCodes code = eval(p);
            check(code != ecNONE && eval(p) == code && error([&] { p.EvalFloat(); }) == code, szExpr);
        }
    }

    // Queries
    {
        ParserX p;
        float_type a = 1;
        p.DefineVar("a", &a);
        p.SetExpr("a+undef1!+undef2");
        check(p.GetExprVar().size() == 3 && p.GetVar().size() == 1, "GetExprVar");
        check(p.GetExpr() == "a+undef1!+undef2", "GetExpr");
        check(p.GetConst().count("pi") == 1 && p.GetFun().count("sin") == 1, "GetConst and GetFun");
        check(ParserXBase::GetVersion().substr(0, 2) == "5.", "GetVersion");

        p.SetExpr("parserid()");
        check(p.Eval().GetString().find(ParserXBase::GetVersion()) != std::string::npos, "parserid");
    }

    // An undefined variable at the wrong position is an error, even if it is created automatically
    {
        ParserX p({.autoCreateVar = true});
        p.SetExpr("1 undef");
        check(eval(p) == ecUNEXPECTED_VAR, "unexpected undefined variable");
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
            p.SetExpr(szExpr);
            check(eval(p) == ecVARIABLE_WITHOUT_VALUE && eval(p) == ecVARIABLE_WITHOUT_VALUE,
                  std::string("variable without a value in ") + szExpr);
        }

        try
        {
            p.SetExpr("alpha=x*2; alhpa+1");
            p.Eval();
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
            p.SetExpr(szExpr);
            check(p.EvalFloat() == 5 && p.EvalFloat() == 5, std::string("variable with a value in ") + szExpr);
        }

        // The application provides the value
        p.SetExpr("later+1");
        p.GetExprVar();
        *p.GetVar().at("later").Get()->AsIValue() = 4;
        check(p.EvalFloat() == 5, "value assigned by the application");
    }

    // String constants can be redefined after deleting them
    {
        ParserX p;
        p.DefineConst("s1", "hello");
        p.SetExpr("strlength(s1)");
        check(p.EvalFloat() == 5, "string constant");
        p.ClearConst();
        p.DefineConst("s1", "hi");
        check(p.EvalFloat() == 2, "redefined string constant");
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
        p.SetExpr(szExpr);
        check(p.EvalFloat() == result && p.Eval().GetFloat() == result, std::string("precision of ") + szExpr);
    }

    // Expressions rejected by SetExpr
    {
        ParserX p;
        check(error([&] { p.SetExpr(""); }) == ecUNEXPECTED_EOF, "empty expression");
        check(error([&] { p.SetExpr("\t\n"); }) == ecNOT_PRINTABLE, "expression without printable characters");
        check(error([&] { p.SetExpr(std::string(10000, '1')); }) == ecEXPRESSION_TOO_LONG, "too long expression");
        check(error([&] { p.SetExpr("1+" + std::string(9000, ' ') + "1"); }) == ecNONE && p.EvalFloat() == 2,
              "long expression");
        check(eval(ParserX()) == ecUNEXPECTED_EOF, "Eval without an expression");

        ParserX small({.maxExpressionLength = 3});
        small.SetExpr("1+2");
        check(small.EvalFloat() == 3, "expression at configured length limit");
        try
        {
            small.SetExpr("1+23");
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
        p.SetExpr(sum);
        check(p.EvalFloat() == 96, "short products");
        values[0] = std::ldexp(float_type(1), std::numeric_limits<float_type>::digits);
        check(p.EvalFloat() == values[0] * 2, "short product addition order");
        values[0] = 3;
        x = "bad";
        check(eval(p) != ecNONE, "short products with a string");
        x = 3;
        check(p.Eval().GetFloat() == 300, "short products after a type change");
        p.SetExpr("out=" + sum);
        check(p.EvalFloat() == 300 && out == 300, "assignment of a sum");
        p.SetExpr("out=out+y");
        check(p.EvalFloat() == 302 && out == 302 && p.Eval().GetFloat() == 304 && out == 304, "direct store");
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
            p.SetExpr(expr);
            check(p.EvalFloat() == 6000.5, "long sum");
            x = "text";
            check(eval(p) != ecNONE, "long sum with a string");
            x = 2;
            check(p.Eval().GetFloat() == 12000.5, "long sum after a type change");
        }
    }

    // An operator name longer than the rest of the expression
    for (int i = 0; i < 40; ++i)
    {
        ParserX p;
        float_type a = 1;
        p.DefineVar("a", &a);
        p.SetExpr(std::string(i, ' ') + "a");
        check(p.EvalFloat() == 1, "operator name longer than the expression");
    }

    // Operators that are not part of a package
    {
        ParserX p;
        p.DefinePostfixOprt(new OprtPercentage);
        p.DefineOprt(TokenPtr<IOprtBin>(new OprtLogicAnd("land")));
        p.DefineOprt(TokenPtr<IOprtBin>(new OprtLogicOr("lor")));
        p.SetExpr("50%+1");
        check(p.EvalFloat() == 1.5, "50%");
        p.SetExpr("\"a\"%");
        check(eval(p) == ecEVAL, "\"a\"%");
        p.SetExpr("true land false");
        check(!p.Eval().GetBool(), "land");
        p.SetExpr("true lor false");
        check(p.Eval().GetBool(), "lor");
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
            p.SetExpr("a>0 && true ? sin(a)+[1 2](1) : -a!\n2");
            p.Eval();
            p.DumpRPN();
        });
        const std::string sOutput = output.str();
        ParserX silent;
        silent.SetExpr("1+2");
        silent.Eval();
        console().rdbuf(pBuffer);
        check(output.str() == sOutput, "debug output of another parser");
        check(code == ecNONE, "expression with debug output");
        for (const char *szText : {"Number of tokens", "MaxStackPos", "Operator stack is empty", "\"sin\""})
            check(output.str().find(szText) != std::string::npos, std::string("debug output: ") + szText);
    }

    // Errors
    {
        ParserX p;
        p.SetExpr("1+undef");
        ParserError err;
        check(err.GetMsg().empty() && err.GetCode() == ecUNDEFINED, "empty error");
        try
        {
            p.Eval();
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
            return message([&] {
                p.SetExpr(szExpr);
                p.Eval();
            });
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
        check(evalMessage(de, "") == "Unerwartetes Formelende an Position 0.", "german message of SetExpr");
        check(evalMessage(de, "0b100000000000000000000000000000000") == "Die Bin\u00e4rzahl ist zu gro\u00df.",
              "german message of a value reader");

        ParserX p(de);
        check(message([&] { p.DefineConst("pi", 3.0); }) == "Die Konstante \"pi\" ist bereits definiert.",
              "german message of DefineConst");
        check(message([&] { p.DefineFun(new FunStrLen); }) ==
                  "Ein Element mit der Bezeichnung \"strlength\" ist bereits definiert.",
              "german message of DefineFun");
        p.SetExpr("1+");
        check(message([&] { p.GetExprVar(); }) == "Unerwartetes Formelende an Position 2.",
              "german message of GetExprVar");
        p.SetExpr("\"a\"");
        check(message([&] { p.EvalFloat(); }).starts_with("Der Wert "), "german message of EvalFloat");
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
        p.SetExpr("n+1");
        check(p.Eval().GetInteger() == 8, "constant defined by an int");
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
                p.SetExpr(szExpr);
                check(p.Eval().GetType() == 'f', std::string("type of ") + szExpr);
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

//---------------------------------------------------------------------------
void ParserTester::AddTest(testfun_type a_pFun) { m_vTestFun.push_back(a_pFun); }

//---------------------------------------------------------------------------
int ParserTester::Run()
{
    int iStat = 0;
    try
    {
        for (int i = 0; i < (int)m_vTestFun.size(); ++i)
        {
            m_bMatlabIndex = false;
            iStat += (this->*m_vTestFun[i])();
        }
    }
    catch (ParserError &e)
    {
        *m_stream << e.GetMsg() << endl;
        *m_stream << e.GetToken() << endl;
        Abort();
    }
    catch (std::exception &e)
    {
        *m_stream << e.what() << endl;
        Abort();
    }
    catch (...)
    {
        *m_stream << "Internal error";
        Abort();
    }

    if (iStat == 0)
    {
        *m_stream << "Test passed (" << ParserTester::c_iCount << " expressions)" << endl;
    }
    else
    {
        *m_stream << "Test failed with " << iStat << " errors (" << ParserTester::c_iCount << " expressions)" << endl;
    }
    ParserTester::c_iCount = 0;

    return iStat;
}

//---------------------------------------------------------------------------
/** \brief Options of the parsers used by the tests. */
ParserOptions ParserTester::Options(unsigned packages) const
{
    if (m_bMatlabIndex)
        return {.packages = packages, .indexStyle = idxPARENTHESES, .indexBase = 1, .jit = m_pJit};

    return {.packages = packages, .jit = m_pJit};
}

//---------------------------------------------------------------------------
int ParserTester::ThrowTest(const std::string &a_sExpr, EErrorCodes a_nErrc, int a_nPos, std::string a_sIdent)
{
    ParserTester::c_iCount++;

    try
    {
        ParserX p(Options(pckALL_COMPLEX));

        // Add variables
        Value vVarVal[] = {1., 2., 3., -2.};
        p.DefineVar("a", Variable(&vVarVal[0]));
        p.DefineVar("b", Variable(&vVarVal[1]));
        p.DefineVar("c", Variable(&vVarVal[2]));
        p.DefineVar("d", Variable(&vVarVal[3]));

        // Add functions
        p.DefineFun(new FunReturnFalse);

        // array variables
        Value aVal1(3, 0);
        aVal1.At(0) = (float_type)1.0;
        aVal1.At(1) = (float_type)2.0;
        aVal1.At(2) = (float_type)3.0;

        Value aVal2(3, 0);
        aVal2.At(0) = (float_type)4.0;
        aVal2.At(1) = (float_type)3.0;
        aVal2.At(2) = (float_type)2.0;

        Value aVal3(4, 0);
        aVal3.At(0) = (float_type)4.0;
        aVal3.At(1) = (float_type)3.0;
        aVal3.At(2) = (float_type)2.0;
        aVal3.At(3) = (float_type)5.0;

        Value aVal4(4, 0);
        aVal4.At(0) = (float_type)4.0;
        aVal4.At(1) = false;
        aVal4.At(2) = "hallo";

        // Matrix variables
        Value m1(3, 3, 0);
        m1.At(0, 0) = 1.;
        m1.At(1, 1) = 1.;
        m1.At(2, 2) = 1.;

        Value m2(3, 3, 0);
        m2.At(0, 0) = 1.;
        m2.At(0, 1) = 2.;
        m2.At(0, 2) = 3.;
        m2.At(1, 0) = 4.;
        m2.At(1, 1) = 5.;
        m2.At(1, 2) = 6.;
        m2.At(2, 0) = 7.;
        m2.At(2, 1) = 8.;
        m2.At(2, 2) = 9.;

        p.DefineVar("m1", Variable(&m1));
        p.DefineVar("m2", Variable(&m2));
        p.DefineVar("va", Variable(&aVal1));
        p.DefineVar("vb", Variable(&aVal2));
        p.DefineVar("vc", Variable(&aVal3));
        p.DefineVar("vd", Variable(&aVal4));

        p.SetExpr(a_sExpr);
        Value fRes = p.Eval();
    }
    catch (ParserError &e)
    {
        // output the formula in case of an failed test
        if (a_nErrc != e.GetCode())
        {
            *m_stream << "\n  " << "Expression: \"" << a_sExpr << "\"  Code:" << (int)e.GetCode()
                      << "  Expected:" << (int)a_nErrc;
        }

        // Check whether the error is reported at the correct expression position
        if (a_nPos != -1 && a_nPos != e.GetPos())
        {
            *m_stream << "\n  " << "Invalid error position: \"" << a_sExpr << "\"  Pos:" << e.GetPos()
                      << "  Expected:" << a_nPos;
        }

        if (a_sIdent.length() && a_sIdent != e.GetContext().Ident)
        {
            *m_stream << "\n  " << "Invalid identifier: \"" << a_sExpr << "\"  Ident:" << e.GetContext().Ident
                      << "  Expected:" << a_sIdent;
        }

        return (a_nErrc == e.GetCode() && (a_nPos == -1 || a_nPos == e.GetPos())) ? 0 : 1;
    }

    *m_stream << "\n  " << "Expression failed: \"" << a_sExpr << "\"  (no exception raised).";

    return 1;
}

//---------------------------------------------------------------------------
int ParserTester::EqnTest(const std::string &a_str, Value a_val, bool a_fPass, int nExprVar, bool evaluateOnce)
{
    ParserTester::c_iCount++;
    int iRet(1);
    Value fVal[5];

    try
    {
        // p1 is a pointer since I'm going to delete it in order to test if
        // parsers after copy construction still refer to members of the deleted object.
        // !! If this is the case this function will crash !!
        std::unique_ptr<ParserX> p1(new ParserX(Options(pckALL_COMPLEX)));

        // Add variables
        Value vVarVal[] = {1., 2., 3., -2., -1.};

        // m1 is the identity matrix
        Value m1(3, 3, 0);
        m1.At(0, 0) = 1.;
        m1.At(1, 1) = 1.;
        m1.At(2, 2) = 1.;

        // m2 is the identity matrix
        Value m2(3, 3, 0);
        m2.At(0, 0) = 1.;
        m2.At(0, 1) = 2.;
        m2.At(0, 2) = 3.;
        m2.At(1, 0) = 4.;
        m2.At(1, 1) = 5.;
        m2.At(1, 2) = 6.;
        m2.At(2, 0) = 7.;
        m2.At(2, 1) = 8.;
        m2.At(2, 2) = 9.;

        p1->DefineOprt(new DbgSillyAdd);
        p1->DefineFun(new FunTest0);
        p1->DefineFun(new FunReturnFalse);
        p1->DefineFun(new FunTestMultiRet);
        p1->DefineFun(new FunTestFirst);

        p1->DefineVar("a", Variable(&vVarVal[0]));
        p1->DefineVar("b", Variable(&vVarVal[1]));
        p1->DefineVar("c", Variable(&vVarVal[2]));
        p1->DefineVar("d", Variable(&vVarVal[3]));
        p1->DefineVar("f", Variable(&vVarVal[4]));
        p1->DefineVar("m1", Variable(&m1));
        p1->DefineVar("m2", Variable(&m2));

        // Add constants
        p1->DefineConst("const", 1.);
        p1->DefineConst("const1", 2.);
        p1->DefineConst("const2", 3.);
        p1->DefineConst("organisation", "ACME"); // #115

        // some vector variables
        Value aVal1(3, 0);
        aVal1.At(0) = (float_type)1.0;
        aVal1.At(1) = (float_type)2.0;
        aVal1.At(2) = (float_type)3.0;

        Value aVal2(3, 0);
        aVal2.At(0) = (float_type)4.0;
        aVal2.At(1) = (float_type)3.0;
        aVal2.At(2) = (float_type)2.0;
        p1->DefineVar("va", Variable(&aVal1));
        p1->DefineVar("vb", Variable(&aVal2));

        // complex variables
        Value cVal[3];
        cVal[0] = mup::cmplx_type(1, 1);
        cVal[1] = mup::cmplx_type(2, 3);
        cVal[2] = mup::cmplx_type(3, 4);
        p1->DefineVar("ca", Variable(&cVal[0]));
        p1->DefineVar("cb", Variable(&cVal[1]));
        p1->DefineVar("cc", Variable(&cVal[2]));

        p1->SetExpr(a_str);

        fVal[0] = p1->Eval();

        if (evaluateOnce)
        {
            // Equations with assignments will have differen results each time
            fVal[1] = fVal[0];
            fVal[2] = fVal[0];
            fVal[3] = fVal[0];
            fVal[4] = fVal[0];
        }
        else
        {
            // Test copy and assignement operators
            std::vector<ParserX> vParser;
            vParser.push_back(*p1);  // Push p1 into the vector
            ParserX p2 = vParser[0]; // take parser from vector

            // destroy the originals from p2
            vParser.clear(); // delete the vector
            p1.reset(0);     // delete the original

            fVal[1] = p2.Eval(); // If copy constructions does not work
            // we may see a crash here

            // Test assignement operator
            // additionally  disable Optimizer this time
            ParserX p3;
            p3 = p2;
            fVal[2] = p3.Eval(); // If assignment does not work
            // we may see a crash here

            // Calculating a second time will parse from rpn rather than from
            // string. The result must be the same...
            fVal[3] = p3.Eval();

            // Calculate yet another time. There is the possibility of
            // changing variables as a side effect of expression
            // evaluation. So there are really bugs that could make this fail...
            fVal[4] = p3.Eval();

            // Check i number of used variables is correct
            if (nExprVar != -1)
            {
                std::size_t n2 = p2.GetExprVar().size();
                std::size_t n3 = p3.GetExprVar().size();

                if (n2 + n3 != 2 * n2 || int(n2) != nExprVar)
                {
                    *m_stream << "  Number of expression variables is incorrect. (expected: " << nExprVar
                              << "; detected: " << n2 << ")";
                }
            }
        }

        // Check the three results
        // 1.) computed results must have identic type
        char cType = fVal[0].GetType();
        bool bStat = cType == fVal[1].GetType() && cType == fVal[2].GetType() && cType == fVal[3].GetType() &&
                     cType == fVal[4].GetType();
        if (!bStat)
        {
            *m_stream << "\n  " << a_str << " :  inconsistent result type (" << fVal[0].GetType() << ", "
                      << fVal[1].GetType() << ", " << fVal[2].GetType() << ", " << fVal[3].GetType() << ", "
                      << fVal[4].GetType() << ")";
            return 1;
        }

        if ((cType == 'c' || a_val.GetType() == 'c') && cType != a_val.GetType())
        {
            *m_stream << "\n  " << a_str << " :  Complex value sliced!";
            return 1;
        }

        // Compare the results
        switch (cType)
        {
        case 'i':
        case 'b':
        case 's':
            bStat = (a_val == fVal[0] && a_val == fVal[1] && a_val == fVal[2] && a_val == fVal[3] && a_val == fVal[4]);
            break;

            // We need more attention for comaring float values due to floating point
            // inaccuracies.
        case 'f':
        {
            bStat = true;
            int num = sizeof(fVal) / sizeof(Value);
            for (int i = 0; i < num; ++i)
                bStat &= a_val.GetFloat() == fVal[i].GetFloat() || // also true for infinity
                         fabs(a_val.GetFloat() - fVal[i].GetFloat()) <= fabs(fVal[i].GetFloat() * 0.0001);
        }
        break;

        case 'c':
        {
            bStat = true;
            int num = sizeof(fVal) / sizeof(Value);
            for (int i = 0; i < num; ++i)
            {
                bStat &= (fabs(a_val.GetFloat() - fVal[i].GetFloat()) <=
                          std::max((float_type)1e-15, fabs(fVal[i].GetFloat() * (float_type)0.0000001)));
                bStat &= (fabs(a_val.GetImag() - fVal[i].GetImag()) <=
                          std::max((float_type)1e-15, fabs(fVal[i].GetImag() * (float_type)0.0000001)));
            }
        }
        break;

        case 'm':
        {
            bStat = true;
            int num = sizeof(fVal) / sizeof(Value);

            for (int i = 0; i < num; ++i)
            {
                struct CheckArray
                {
                    CheckArray() {}

                    bool Check(IValue &v1, IValue &v2)
                    {
                        if (v1.GetType() != v2.GetType())
                            return false;

                        if (v1.GetRows() != v2.GetRows() || v1.GetCols() != v2.GetCols())
                            return false;

                        if (v1.IsMatrix())
                        {
                            for (int i = 0; i < v1.GetRows(); ++i)
                            {
                                for (int j = 0; j < v1.GetCols(); ++j)
                                {
                                    if (!Check(v1.At(i, j), v2.At(i, j)))
                                        return false;
                                }
                            }

                            return true;
                        }
                        else if (!v1.IsScalar())
                        {
                            return v1 == v2;
                        }
                        else
                        {
                            return (fabs(v1.GetImag() - v2.GetImag()) <=
                                    std::max((float_type)1e-15, fabs(v1.GetImag() * (float_type)0.0000001))) &&
                                   (fabs(v1.GetFloat() - v2.GetFloat()) <=
                                    std::max((float_type)1e-15, fabs(v1.GetFloat() * (float_type)0.0000001)));
                        }
                    }
                } checker;

                bStat = checker.Check(a_val, fVal[i]);
                if (!bStat)
                    break;
            }
        }
        break;

        default: throw std::runtime_error("Parser return value has an unexpected typecode.");
        }

        iRet = (bStat == a_fPass) ? 0 : 1;
    }
    catch (ParserError &e)
    {
        *m_stream << "\n  " << a_str << " : " << e.GetMsg();
        return 1;
    }
    catch (std::exception &e)
    {
        *m_stream << "\n  " << a_str << " : " << e.what() << "\n";
        return 1;
    }
    catch (...)
    {
        *m_stream << "\n  \"" << a_str << "\" : " << "Unexpected Eception";
        return 1;
    }

    if (iRet)
    {
        *m_stream << "\n  " << a_str << " : " << "(at least one incorrect result " << fVal[0] << ", " << fVal[1] << ", "
                  << fVal[2] << ", " << fVal[3] << ", " << fVal[4] << "; expected=" << a_val << ")";
    }

    return iRet;
}

//---------------------------------------------------------------------------
/** \brief Internal error in test class Test is going to be aborted. */
void ParserTester::Abort() const
{
    *m_stream << "\nTest failed (internal error in test class)" << endl;
    exit(1);
}

//---------------------------------------------------------------------------
void ParserTester::Assessment(int a_iNumErr) const
{
    if (a_iNumErr == 0)
        *m_stream << "passed" << endl;
    else
        *m_stream << "\n  failed with " << a_iNumErr << " errors" << endl;
}
} // namespace mup
