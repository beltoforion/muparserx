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

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstdlib>
#include <memory>
#include <string>
#include <vector>

using namespace std;

namespace mup
{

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

} // namespace mup
