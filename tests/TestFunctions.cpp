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
#include <vector>

#define MUP_CONST_PI 3.141592653589793238462643

using namespace std;

namespace mup
{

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
        Program f = p.Compile(sFun + "(\"a\")");
        try
        {
            f.Eval();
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
                    Program f = pParser->Compile(test.szExpr);
                    for (int i = 0; i < 2; ++i)
                    {
                        const Value res = f.Eval();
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
                Program f = p.Compile(szExpr);
                const Value res = f.Eval();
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
            Program f = p.Compile(szExpr);
            std::vector<float_type> res(20);
            for (float_type &val : res)
                val = f.Eval().GetFloat();
            return res;
        };

        ParserX p({.seed = 42});
        const std::vector<float_type> res = values(p);
        Program f = p.Compile("randn(3)+rand(3)");
        f.Eval();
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
        Program f = p.Compile("[rand() randi(100) randn()]");
        Value res = f.Eval();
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
        Program f = p.Compile(szExpr);
        for (int i = 0; i < 2; ++i)
        {
            if (!f.Eval().GetBool())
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
        Program f = p.Compile("sin(z)");
        f.Eval();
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
        Program f = p.Compile(std::string("abs(") + szExpr + "-(" + z1 + "))");
        if (!(f.Eval().GetFloat() < 1e-12))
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

} // namespace mup
