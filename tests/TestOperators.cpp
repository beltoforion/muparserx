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

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstdlib>
#include <limits>
#include <string>

using namespace std;

namespace mup
{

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
            Program f = p.Compile(std::string(szName) + "+1k");
            if (f.Eval().GetFloat() != 1007)
                iNumErr++;

            // Without the package this is just a number followed by a name
            ParserX p2(pckALL_COMPLEX & ~pckUNIT);
            Program fP2 = p2.Compile(std::string("5") + szName);
            fP2.Eval();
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

        Program f = p.Compile("1mm");
        if (f.Eval().GetFloat() != 1000.)
            iNumErr++;

        f = p.Compile("1000m+3mm+5");
        if (f.Eval().GetFloat() != 3006.)
            iNumErr++;

        try
        {
            p.Compile("1mmx");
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
            Program f = p.Compile(szExpr);
            ParserTester::c_iCount++;
            try
            {
                std::string sRes = f.Eval().ToString();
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

} // namespace mup
