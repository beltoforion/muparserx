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
#include <iomanip>
#include <limits>
#include <sstream>
#include <string>
#include <vector>

using namespace std;

namespace mup
{

//---------------------------------------------------------------------------
/** \brief Compare the fast evaluation of real numbers with the general parser engine. */
int ParserTester::TestRealProgram()
{
    int iNumErr = 0;
    *m_stream << "testing expressions with real numbers...";

    // Type and value of the result or the error message, followed by the new value of b
    const auto eval = [](Program &f, Value &b) {
        std::stringstream ss;
        ss << std::setprecision(12);
        try
        {
            const IValue &val = f.Eval();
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
            Program f = Compile(p, szExpr);
            Program fGeneral = pGeneral.Compile(szExpr);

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
                const std::string res = eval(f, b);
                a = val[0], b = val[1], c = val[2];
                const std::string expected = eval(fGeneral, b);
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
                    ParserX pReal({.packages = ePackages, .optimize = bOptimize});
                    pReal.DefineVar("a", &fa);
                    pReal.DefineVar("b", &fb);
                    pReal.DefineVar("c", &fc);
                    Program fReal = Compile(pReal, szExpr);
                    for (int i = 0; i < 2; ++i)
                    {
                        fa = val[0].GetFloat(), fb = val[1].GetFloat(), fc = val[2].GetFloat();
                        bool bError = false;
                        std::string sReal;
                        try
                        {
                            std::stringstream ss;
                            const IValue &ret = fReal.Eval();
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
            Program f = Compile(*pParser, test.szExpr);
            bool bValid = true;
            try
            {
                f.Eval();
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
            Program f = parser.Compile(expression);
            nRealCalls = 0;
            for (int i = 1; i <= 3; ++i)
            {
                x = i;
                ++ParserTester::c_iCount;
                const float_type val = 2 * (x + 3);
                const float_type expected = product ? val * val : val + val;
                if (f.EvalFloat() != expected || nRealCalls != (pure ? i : 2 * i))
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
        Program f = parser.Compile(szExpr);
        for (int i = 1; i <= 4; ++i)
        {
            ++ParserTester::c_iCount;
            x = i, y = 0, z = 0;
            try
            {
                f.Eval();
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
        Program f = parser.Compile("atan2(pos,x)+atan2(neg,x)");
        ++ParserTester::c_iCount;
        if (f.EvalFloat() != 0)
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
        Program f = p.Compile(test.szExpr);
        for (int i = 0; i < 2; ++i)
        {
            bool bValid = true;
            float_type result = 0;
            try
            {
                result = f.EvalFloat();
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
            Program f = p.Compile(std::string("twice(a)+") + szExpr);
            bool bGeneral = false;
            try
            {
                f.EvalFloat();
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
    Program f = p.Compile(sExpr);
    if (f.EvalFloat() != 900 || f.EvalFloat() != 900)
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
                f = p.Compile(sExpr);
                Program fGeneral = pGeneral.Compile(sExpr);
                for (float_type val : values)
                {
                    a = val;
                    const float_type res = f.EvalFloat(), general = fGeneral.EvalFloat(), expected = std::pow(a, b);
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
        Program f = p.Compile("abs(sqrt(count(x)))");
        const float_type first = f.EvalFloat();
        x = -5;
        const float_type fallback = f.EvalFloat();
        x = 8;
        const float_type last = f.EvalFloat();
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
            Program f = p.Compile(test.szExpr);
            for (int i = 0; i < 3; ++i)
            {
                float_type result = f.Eval().GetFloat();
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
            Program f = p.Compile(szExpr);
            for (int n = 0; n < 2; ++n)
            {
                try
                {
                    f.Eval();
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
        const auto fails = [](Program &f) {
            try
            {
                f.Eval();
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
            Program f = p.Compile("b = x>1; y = b+1");
            for (int i = 0; i < RUNS; ++i)
            {
                b = (float_type)5;
                check(fails(f) && y == 0 && b.GetType() == 'b', "adding a number to a variable that became boolean");
            }

            f = p.Compile("b = x>1; y = b ? 10 : 20");
            for (int i = 0; i < RUNS; ++i)
            {
                b = (float_type)5;
                x = (float_type)i;
                f.Eval();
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
            Program f = p.Compile(szExpr);
            for (int i = 0; i < RUNS; ++i)
            {
                // sqrt(4) and sqrt(-4) in turns
                n = 0;
                x = (i % 2 == 0) ? (float_type)5 : (float_type)-3;
                f.Eval();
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
            Program f = p.Compile("n = n+1; y = root(x-n)");
            for (int i = 0; i < RUNS; ++i)
            {
                n = 0;
                x = (i % 2 == 0) ? (float_type)5 : (float_type)-3;
                f.Eval();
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
            Program f = p.Compile("t = x*2+x; y = t*0+0; z = (t+0)*(x+0)+0*x; t+y+z+0");
            for (int i = 0; i < RUNS; ++i)
            {
                x = (float_type)(3 + 2 * (i % 2));
                const float_type result = f.EvalFloat();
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
            Program f = p.Compile("r = a+1; a = 10; r = r+(b+1)");
            for (int i = 0; i < RUNS; ++i)
            {
                v = 1;
                check(f.EvalFloat() == 13 && v == 10 && r == 13, "two variables bound to the same number");
            }
        }

        // Equal parts of different statements have different results if a variable changes in between
        {
            float_type x = 0, a = 0, b = 0;
            ParserX p;
            p.DefineVar("x", &x);
            p.DefineVar("a", &a);
            p.DefineVar("b", &b);
            Program f = p.Compile("a = x+1; x = 2; b = x+1; a*10+b");
            for (int i = 0; i < RUNS; ++i)
            {
                x = 5;
                check(f.EvalFloat() == 63 && a == 6 && b == 3 && x == 2, "equal parts of different statements");
            }
        }
    }

    Assessment(iNumErr);
    return iNumErr;
}

} // namespace mup
