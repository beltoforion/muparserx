/*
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
*/

#include <cmath>
#include <functional>
#include <string>

#include "Test.h"

namespace mup
{

namespace
{

/** \brief Returns the number of its calls. */
class FunCount : public ICallback
{
public:
    FunCount(const char *szIdent, int &num)
        : ICallback(cmFUNC, szIdent, 1)
        , m_num(num)
    {}

    void Eval(ptr_val_type *stack, int /*argc*/, int /*nret*/) override { Return(stack, 0, (float_type)++m_num); }
    const char *GetDesc() const override { return ""; }
    IToken *Clone() const override { return new FunCount(*this); }

private:
    int &m_num;
};

/** \brief A package without IsPure. */
class PackageCount : public IPackage
{
public:
    void AddToParser(ParserXBase *pParser) override
    {
        pParser->RemoveFun("sin");
        pParser->DefineFun(new FunCount("sin", num));
    }

    std::string GetDesc() const override { return ""; }
    std::string GetPrefix() const override { return ""; }

    int num = 0;
};

} // namespace

//---------------------------------------------------------------------------
int ParserTester::TestDialect()
{
    int iNumErr = 0;
    *m_stream << "testing dialects...";

    const auto check = [&](const std::string &result, const std::string &expected, const std::string &expr) {
        ParserTester::c_iCount++;
        if (result != expected)
        {
            *m_stream << "\n  " << expr << " : " << result << "; expected=" << expected;
            iNumErr++;
        }
    };

    // Each expression is evaluated the fast way, using the general engine and by a copy of the parser
    const auto eval = [&](const Dialect &dialect, const std::string &expr, bool bOptimize, bool bReal) {
        float_type a = 1, b = 2, c = 3;
        Value va = 1., vb = 2., vc = 3., m(matrix_type(2, 2, std::vector<float_type>{1, 3, 2, 4})),
              v(matrix_type(1, 3, std::vector<float_type>{10, 20, 30})), flag = true;
        ParserX parser({.dialect = dialect, .autoCreateVar = true, .optimize = bOptimize, .jit = m_pJit});
        parser.DefineVar("a", bReal ? Variable(&a) : Variable(&va));
        parser.DefineVar("b", bReal ? Variable(&b) : Variable(&vb));
        parser.DefineVar("c", bReal ? Variable(&c) : Variable(&vc));
        parser.DefineVar("info", bReal ? Variable(&c) : Variable(&vc));
        parser.DefineVar("M", Variable(&m));
        parser.DefineVar("v", Variable(&v));
        parser.DefineVar("flag", Variable(&flag));
        parser.DefineConst("truth", true);

        ParserX p(parser);
        try
        {
            p.SetExpr(expr);
            std::string res;
            for (int i = 0; i < 2; ++i)
            {
                a = 1, b = 2, c = 3;
                va = 1., vb = 2., vc = 3.;
                res = p.Eval().ToString();
            }
            return res;
        }
        catch (ParserError &)
        {
            return std::string("error");
        }
    };

    struct Test
    {
        const char *szExpr;
        const char *szResult;
    };

    // The results are those of muparser 2.3.5
    const Test muparser[] = {
        {"a<b", "1"},
        {"a>b", "0"},
        {"(a<b)+1", "2"},
        {"(a<b)*2+(b<c)*5", "7"},
        {"-(a<b)", "-1"},
        {"3==2<1", "1"},
        {"a<b<c", "1"},
        {"(a<b)==1", "1"},
        {"a && b", "1"},
        {"a || 0", "1"},
        {"0 || 0", "0"},
        {"5 && -3", "1"},
        {"a && 0 || c", "1"},
        {"(a||b)*3", "3"},
        {"a ? b : c", "2"},
        {"0.5 ? 2 : 3", "2"},
        {"0 ? 2 : 3", "3"},
        {"a<b ? a<b : 5", "1"},
        {"a>b ? a<b : 5", "5"},
        {"a=b<c", "1"},
        {"a=(b<c)+1, a*2", "4"},
        {"a=5, b=6, a+b", "11"},
        {"1,2,3", "3"},
        {"a+b,\n\ta*c", "3"},
        {"a\r\n+b\n", "3"},
        {"2^3^2", "512"},
        {"-2^2", "-4"},
        {"log(_e)+ln(_e)", "2"},
        {"rint(2.5)", "3"},
        {"rint(-2.5)", "-2"},
        {"rint(2.4)", "2"},
        {"cot(_pi/4)*coth(1)*tanh(1)", "1"},
        {"avg(1,2,6)", "3"},
        {"avg(a<b,0)", "0.5"},
        {"max(a<b,0.5)", "1"},
        {"info+1", "4"},
        {"mean=5, round=mean, round", "5"}, // names of muparserx, but not of muparser
        {"inf=1, inf+1", "2"},
        {",1", "error"},
        {"1,,2", "error"},
        {"(1,2)", "error"},
        {"1;2", "error"},
        {"1+\n", "error"},
        {"1 # 2", "error"},
        {"0x1F", "error"},
        {"a&b", "error"},
        {"5!", "error"},
        {"2i", "error"},
        // Types
        {"M", "error"},
        {"M+1", "error"},
        {"a ? 1 : M", "1"},
        {"[1,2]", "error"},
        {"[1]", "error"},
        {"1:3", "error"},
        {"a[0]", "error"},
        {"[a,b]=max(b,c)", "error"},
        {"rnd(2)", "error"},
        {"flag", "error"},
        {"flag+1", "error"},
        {"truth", "error"},
        {"truth+1", "error"},
    };

    const Test matlab[] = {
        // The first index is 1
        {"M(2,1)", "3"},
        {"M(end,1)", "3"},
        {"v(2:end)", "[20, 30]"},
        {"[m,pos]=max(v); pos", "3"},
        {"v[1]", "error"},
        // Operators
        {"2^3^2", "64"},
        {"2.^3.^2", "64"},
        {"-2^2", "-4"},
        {"3&5", "1"},
        {"2|0", "1"},
        {"0|0", "0"},
        {"~5", "0"},
        {"~0+~3", "1"},
        {"3==2<1", "1"},
        {"1~=2", "1"},
        {"[1 0 2]&[1 1 0]", "[true, false, false]"},
        {"~[1 0]", "[false, true]"},
        {"5!", "error"},
        // Numbers and boolean values
        {"true", "1"},
        {"true+1", "2"},
        {"(1<2)*3", "3"},
        {"1==true", "1"},
        {"1 && 0", "0"},
        {"a && b", "1"},
        {"b=true; b+1", "2"},
        {"(v>15)*2", "[0, 2, 2]"},
        {"sum(v>15)", "2"},
        {"v(v>15)", "[20, 30]"},
        {"v(~(v>15))", "10"},
        {"v((v>15)&(v<25))", "20"},
        {"v([true false true])", "[10, 30]"},
        {"k=v>15; v(k)", "[20, 30]"},
        {"k=(v>15)'; v(k')", "[20, 30]"},
        // Statements and comments
        {"x=3, y=4; x+y", "7"},
        {"x=3,", "3"},
        {"x=3 % y=4", "3"},
        {"x=3 % text\nx+1", "4"},
        {"max(1,2)", "2"},
        // Strings
        {"'abc'", "\"abc\""},
        {"\"a'b\"", "\"a'b\""},
        {"'it''s'", "\"it's\""},
        {"''", "\"\""},
        {"'a'=='a'", "1"},
        {"upper('abc')", "\"ABC\""},
        {"strlength('a%b')", "3"},
        {"'abc", "error"},
        {"v'", "[10; 20; 30]"},
        {"M(1,:)'", "[1; 2]"},
        {"[1 2]'", "[1; 2]"},
        // Functions
        {"sum(M)", "[4, 6]"},
        {"sum(M,2)", "[3; 7]"},
        {"sum(3,2)", "3"},
        {"sum(v,1)", "[10, 20, 30]"},
        {"sum(v,3)", "error"},
        {"sum(1,2,3)", "error"},
        {"prod(M,1)", "[3, 8]"},
        {"mean(M,2)", "[1.5; 3.5]"},
        {"median(v)", "20"},
        {"any([0 0 1])", "1"},
        {"any(v>50)", "0"},
        {"all(M,2)", "[true; true]"},
        {"all([1 0;1 1])", "[true, false]"},
        {"size(M)", "[2, 2]"},
        {"size(v,1)", "1"},
        {"size(v,2)", "3"},
        {"[r,c]=size(v); c", "3"},
        {"length(v)", "3"},
        {"rem(-5,3)", "-2"},
        {"power(2,3)", "8"},
        {"bitand(6,3)", "2"},
        {"bitor([4 1],2)", "[6, 3]"},
        {"bitand(1.5,1)", "error"},
        {"abs(sqrt(-4)-2i)<1e-9", "1"},
        {"angle(-1)==pi", "1"},
        {"1+eps>1", "1"},
        {"info+1", "4"},
        {"ln=5; ln", "5"}, // not a function in MATLAB
        {"flag+truth", "2"},
    };

    for (bool bOptimize : {true, false})
    {
        for (bool bReal : {true, false})
        {
            for (const Test &test : muparser)
                check(eval(dialectMuparser(), test.szExpr, bOptimize, bReal), test.szResult, test.szExpr);

            for (const Test &test : matlab)
                check(eval(dialectMatlab(), test.szExpr, bOptimize, bReal), test.szResult, test.szExpr);

            // The rules of the other dialects do not apply to the standard
            for (const char *szExpr : {"1,2", "1 && 0", "(1<2)*3", "1 ? 2 : 3", "1 % 2", "'abc'", "_pi/0+length(v)"})
                check(eval(dialectStandard(), szExpr, bOptimize, bReal), "error", szExpr);
            check(eval(dialectStandard(), "a<b # text\na<b", bOptimize, bReal), "true", "a<b");
            check(eval(dialectStandard(), "info+1", bOptimize, bReal), "4", "info+1");
            check(eval(dialectStandard(), "-inf", bOptimize, bReal), "-inf", "-inf");
        }
    }

    // The error names the position and the type
    {
        const auto message = [](const char *szTypes, const char *szExpr) {
            ParserX p({.dialect = {.packages = builtInPackages(pckALL_COMPLEX), .types = szTypes}});
            p.SetExpr(szExpr);
            try
            {
                return p.Eval().ToString();
            }
            catch (ParserError &e)
            {
                return std::to_string(e.GetCode() == ecTYPE_NOT_SUPPORTED) + e.GetContext().Type1 +
                       std::to_string(e.GetPos());
            }
        };
        check(message("fcsb", "1+[1,2]"), "1m2", "1+[1,2]");
        check(message("fcsb", "2 + zeros(2)"), "1m4", "zeros(2)");
        check(message("fsbm", "1+sqrt(-1)"), "1c2", "sqrt(-1)");
        check(message("fsbm", "1+2i"), "1c2", "1+2i");
        check(message("fcbm", "1+\"a\""), "1s2", "a string");
        check(message("fcsm", "3<2"), "1b1", "3<2");
        check(message("fcsm", "1+2"), "3", "1+2");
        check(message("fcsm", "true"), "1b0", "true");
        check(message("fm", "[1,2]"), "[1, 2]", "[1,2]");

        // Numbers can not be excluded
        for (const char *szTypes : {"", "sbm", "i", "fx"})
        {
            EErrorCodes code = ecUNDEFINED;
            try
            {
                ParserX p({.dialect = {.types = szTypes}});
            }
            catch (ParserError &e)
            {
                code = e.GetCode();
            }
            check(std::to_string((int)code), std::to_string((int)ecINVALID_TYPE_LIST), szTypes);
        }
    }

    // A user-defined dialect
    {
        PackageCount package;
        Dialect dialect = dialectMuparser();
        dialect.packages.push_back(&package);
        dialect.comment = '$';
        dialect.separators += ';';
        ParserX p({.dialect = dialect});
        p.SetExpr("sin(1); sin(1)+cos(0) $ comment");
        check(p.Eval().ToString(), "3", p.GetExpr());
        check(p.Eval().ToString(), "5", p.GetExpr()); // not calculated in advance
        check(std::to_string(package.num), "4", "number of calls");
    }

    Assessment(iNumErr);
    return iNumErr;
}

} // namespace mup
