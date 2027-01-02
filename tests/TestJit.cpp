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

#include <algorithm>
#include <cmath>
#include <limits>
#include <memory>
#include <sstream>
#include <string>
#include <type_traits>
#include <vector>

#include "JitPlayback.h"
#include "Test.h"

#ifdef MUP_TEST_SLJIT
#include <thread>
#include "muparserx/jit/JitSljit.h"
#endif
#ifdef MUP_TEST_WASM
#include "muparserx/jit/JitWasm.h"
#endif

// The interpreter may use FMA instructions, the last digits of the results differ then
#if defined(__FMA__) || defined(__AVX2__) || defined(__aarch64__) || defined(_M_ARM64)
#define MUP_FMA 1
#else
#define MUP_FMA 0
#endif

namespace mup
{

namespace
{

/** \brief Result of an evaluation. */
struct Result
{
    char type; ///< 'e' for errors
    float_type val;

    bool operator==(const Result &ref) const
    {
        if (type != ref.type)
            return false;

        if (std::isnan(val) || std::isnan(ref.val))
            return std::isnan(val) && std::isnan(ref.val);

        if (MUP_FMA && std::isfinite(val) && std::isfinite(ref.val))
            return std::abs(val - ref.val) <= 1e-12 * std::abs(ref.val);

        return val == ref.val && std::signbit(val) == std::signbit(ref.val);
    }
};

Result Evaluate(Program &f)
{
    try
    {
        const IValue &val = f.Eval();
        return {val.GetType(), val.GetFloat()};
    }
    catch (ParserError &)
    {
        return {'e', 0};
    }
}

} // namespace

//---------------------------------------------------------------------------
/** \brief Compare the results with and without a just-in-time compiler.
      \param nMinCreated, nMaxCreated Expected number of functions generated for the 16 formulas
  */
int ParserTester::TestJitWith(const std::shared_ptr<const IJit> &pJit, int nMinCreated, int nMaxCreated)
{
    int iNumErr = 0;
    const auto check = [&](bool bOk, const std::string &sWhat) {
        ParserTester::c_iCount++;
        if (!bOk)
        {
            *m_stream << "\n  jit: " << sWhat;
            iNumErr++;
        }
    };

    const auto pCounter = std::make_shared<JitCounter>(pJit);

    // The other tests of expressions with real numbers
    m_pJit = pCounter;
    iNumErr += TestRealProgram();
    m_pJit = nullptr;
    check((pCounter->GetCreated() > 0) == (nMaxCreated > 0), "number of functions in TestRealProgram");
    check(pCounter->GetAlive() == 0, "functions of TestRealProgram are not released");

    // Same results as the interpreter
    const float_type inf = std::numeric_limits<float_type>::infinity();
    const float_type nan = std::numeric_limits<float_type>::quiet_NaN();
    const float_type values[] = {-2.5, -0.0, 0, 1, 3.25, 1e300, inf, -inf, nan};
    const char *formulas[] = {"a+b",
                              "a*x^2+b*x+c",
                              "(a+b)*(c+x)-(a*c)/(b+x)",
                              "a-(b-(c-(x-(y-a*b))))",
                              "(x+1)^4",
                              "(x+y)^3+(x+y)^2",
                              "sin(a*x+b)*exp(-x^2/2)",
                              "sin(x)^2+cos(x)^2",
                              "max(a,b,c,x)-min(a,b,c,x)",
                              "x>y ? x-y : y-x",
                              "x>0 && y>0 ? sqrt(x*y) : a*(b+sin(x))",
                              "(x>y||a<b ? x : y)*2+1",
                              "1+(x>0 ? (y>0 ? 1 : 2) : 3)*a",
                              "x>y",
                              "-x^2",
                              "2^x"};
    float_type a = 1.5, b = -2, c = 0.75, x = 0, y = 0;
    ParserX pBase;
    pBase.DefineVar("a", &a);
    pBase.DefineVar("b", &b);
    pBase.DefineVar("c", &c);
    pBase.DefineVar("x", &x);
    pBase.DefineVar("y", &y);
    const int nBefore = pCounter->GetCreated();
    for (const char *szExpr : formulas)
    {
        Program f = pBase.Compile(szExpr, *pCounter);
        Program fInterpreter = pBase.Compile(szExpr);
        for (float_type vx : values)
        {
            for (float_type vy : values)
            {
                x = vx, y = vy;
                const Result res = Evaluate(f), expected = Evaluate(fInterpreter);
                check(res == expected, std::string(szExpr) + " (x=" + std::to_string(x) + "; y=" + std::to_string(y) +
                                           ") : " + std::to_string(res.val) +
                                           "; expected=" + std::to_string(expected.val));
            }
        }
    }
    const int nCreated = pCounter->GetCreated() - nBefore;
    check(nCreated >= nMinCreated && nCreated <= nMaxCreated,
          "number of generated functions: " + std::to_string(nCreated));

    // Repeated assignments
    {
        x = 1;
        Program f = pBase.Compile("x=x+1", *pCounter);
        for (int i = 0; i < 3; ++i)
            f.Eval();
        check(x == 4, "x=x+1");
    }

    // The general engine is used if the result is not a real number, but only then
    {
        ParserX p(pckALL_COMPLEX);
        p.DefineVar("x", &x);
        Program f = p.Compile("sqrt(x)", *pCounter);
        for (int i = 0; i < 2; ++i)
        {
            x = 4;
            check(Evaluate(f) == Result{'i', 2}, "sqrt(4)");
            x = -1;
            check(f.Eval().GetType() == 'c', "sqrt(-1)");
        }
    }

    // Nan is only a reason to use the general engine if it is the result of a function
    {
        class FunTwice : public ICallback
        {
        public:
            explicit FunTwice(int &count)
                : ICallback(cmFUNC, "twice", 1)
                , m_count(count)
            {
                SetRealForm(roFUNCTION, MUP_REAL_FUNC(2 *));
            }

            void Eval(ptr_val_type *stack, int /*argc*/, int /*nret*/) override
            {
                ++m_count;
                Return(stack, 0, 2 * stack[0]->GetFloat());
            }

            const char *GetDesc() const override { return ""; }
            IToken *Clone() const override { return new FunTwice(*this); }

        private:
            int &m_count;
        };

        int nCalls = 0;
        ParserX p(pBase);
        p.DefineFun(new FunTwice(nCalls));
        Program f = p.Compile("twice(x)+y", *pCounter);
        x = 1, y = nan;
        check(std::isnan(Evaluate(f).val) && nCalls == 0, "twice(1)+nan does not need the general engine");
        x = nan, y = 1;
        check(std::isnan(Evaluate(f).val) && nCalls == 1, "twice(nan)+1 needs the general engine");
        x = 1, y = nan;
        check(std::isnan(Evaluate(f).val) && nCalls == 1, "twice(1)+nan after using the general engine");

        // 5e9*x is infinite, x*0.5*y is zero
        x = 1e300, y = 0;
        if (std::is_same_v<float_type, double>)
        {
            f = p.Compile("x*0.5*y*1e10+abs(a)", *pCounter);
            Program fInterpreter = pBase.Compile("x*0.5*y*1e10+abs(a)");
            check(Evaluate(f) == Evaluate(fInterpreter), "x*0.5*y*1e10+abs(a)");
        }
    }

    // A variable is defined again
    {
        ParserX p(pBase);
        Program f = p.Compile("x*2+1", *pCounter);
        x = 1;
        check(Evaluate(f) == Result{'i', 3}, "x*2+1");
        float_type x2 = 5;
        p.ClearVar();
        p.DefineVar("x", &x2);
        Program f2 = p.Compile("x*2+1", *pCounter);
        check(Evaluate(f2) == Result{'i', 11}, "x*2+1 after defining x again");
        check(Evaluate(f) == Result{'i', 3}, "the first program keeps its variable");
    }

    // Programs own their code and a copy of the compiler
    {
        x = 2;
        const int nCode = nMaxCreated > 0 ? 1 : 0;
        auto pOther = std::make_unique<JitCounter>(pJit);
        const JitCounter counter(*pOther);
        auto pParser = std::make_unique<ParserX>(pBase);
        Program f = pParser->Compile("x*x+1", *pOther);
        check(Evaluate(f) == Result{'i', 5}, "first program");
        Program f2 = pParser->Compile("x*x+1", *pOther);
        pOther.reset();
        pParser.reset();
        check(Evaluate(f2) == Result{'i', 5}, "compiler and parser are deleted before the first evaluation");
        check(counter.GetAlive() == 2 * nCode, "each program has its own function");
        f = std::move(f2);
        check(counter.GetAlive() == nCode, "an assignment releases code");
        check(Evaluate(f) == Result{'i', 5}, "moved program");
    }

    // The code of previous expressions is released
    {
        x = 0.5;
        int nMaxAlive = 0;
        bool bOk = true;
        for (int i = 0; i < 5000; ++i)
        {
            Program f = pBase.Compile("x+" + std::to_string(i), *pCounter);
            bOk &= Evaluate(f) == Result{'f', (float_type)(0.5 + i)};
            nMaxAlive = std::max(nMaxAlive, pCounter->GetAlive());
        }
        check(bOk, "x+i");
        check(nMaxAlive == (nMaxCreated > 0 ? 1 : 0), "code of previous expressions");
    }
    check(pCounter->GetAlive() == 0, "code of deleted programs");

    // No code without the optimizer
    {
        ParserX p({.optimize = false});
        p.DefineVar("x", &x);
        const int nCount = pCounter->GetCreated();
        Program f = p.Compile("x+1", *pCounter);
        check(Evaluate(f) == Result{'f', 1.5}, "x+1 without the optimizer");
        check(pCounter->GetCreated() == nCount, "code without the optimizer");
    }

    // Several statements are a single function. Only the last one can assign to a variable bound to a Value,
    // there is no code otherwise.
    struct
    {
        const char *szExpr;
        bool bCode;
    } statements[] = {{"s=a*x+b; t=s*s-c; s+t", true},
                      {"s=a*x+b; t=s*s-c", true},
                      {"s=x>y ? x-y : y-x; t=s+1; t*2", true},
                      {"s=a+x; s*2; t=s+y", true},
                      {"s=a+x; t=sin(s)*sin(s)+y; v=s*t", true},
                      {"x>y ? a : b; s=x+y; v=s>1", true},
                      {"v=a+x; s=v*2; t=s+y", false},
                      {"s=a+x; v=s*2; t=v+y", false}};
    for (const auto &test : statements)
    {
        float_type s = 0, t = 0;
        Value v;
        ParserX p(pBase);
        p.DefineVar("s", &s);
        p.DefineVar("t", &t);
        p.DefineVar("v", Variable(&v));
        Program f = p.Compile(test.szExpr, *pCounter);
        Program fInterpreter = p.Compile(test.szExpr);

        // Result and variables after an evaluation
        const auto eval = [&](Program &program) {
            s = -1, t = -2, v = (float_type)-3;
            std::stringstream ss;
            const Result res = Evaluate(program);
            ss << res.type << " " << res.val << " s=" << s << " t=" << t << " v=" << v.GetType() << v;
            return ss.str();
        };

        const int nCount = pCounter->GetCreated();
        for (float_type vx : {-2.5, 0.0, 1.0, 3.25})
        {
            for (float_type vy : {-2.5, 1.0})
            {
                x = vx, y = vy;
                const std::string res = eval(f), expected = eval(fInterpreter);
                check(res == expected, std::string(test.szExpr) + " (x=" + std::to_string(x) +
                                           "; y=" + std::to_string(y) + ") : " + res + "; expected=" + expected);
            }
        }
        check(pCounter->GetCreated() - nCount == (test.bCode && nMaxCreated > 0 ? 1 : 0),
              std::string("number of functions for ") + test.szExpr);
    }

    return iNumErr;
}

//---------------------------------------------------------------------------
int ParserTester::TestJit()
{
    int iNumErr = 0;
    *m_stream << "testing just-in-time compilers...";

    const auto check = [&](bool bOk, const char *szWhat) {
        ParserTester::c_iCount++;
        if (!bOk)
        {
            *m_stream << "\n  jit: " << szWhat;
            iNumErr++;
        }
    };

    // A whole-expression JIT receives the optimized bytecode once per expression.
    struct Statistics
    {
        int attempts = 0;
        int evaluations = 0;
        int alive = 0;
        bool reuse = true;
        std::size_t batchTokens = 0;
    };
    struct ExpressionJit : IJit
    {
        Statistics &stat;

        explicit ExpressionJit(Statistics &statistics)
            : stat(statistics)
        {}

        struct Program : IJitProgram
        {
            Statistics &owner;
            const float_type *x;
            Program(Statistics &statistics, const float_type *value)
                : owner(statistics)
                , x(value)
            {
                ++owner.alive;
            }
            ~Program() override { --owner.alive; }
            bool Eval(float_type &result) override
            {
                ++owner.evaluations;
                result = *x + 6;
                return true;
            }
        };

        const char *GetName() const override { return "expression"; }
        std::unique_ptr<IJit> Clone() const override { return std::make_unique<ExpressionJit>(*this); }
        std::unique_ptr<IBatchProgram> CompileBatch(const RPN &rpn, bool, bool) const override
        {
            stat.batchTokens = rpn.GetSize();
            return nullptr;
        }

        std::unique_ptr<IJitProgram> CompileExpression(const RPN &rpn, bool cse) const override
        {
            ++stat.attempts;
            stat.reuse = cse;
            if (rpn.GetSize() != 3 || rpn.GetData().back()->GetIdent() != "+")
                return nullptr;
            const auto *var = dynamic_cast<const Variable *>(rpn.GetData().front().Get());
            if (!var || !var->GetRealPtr())
                return nullptr;
            return std::make_unique<Program>(stat, var->GetRealPtr());
        }
    };
    {
        Statistics stat;
        const ExpressionJit jit(stat);
        float_type x = 1;
        ParserX parser({.cse = false});
        parser.DefineVar("x", &x);
        Program f = parser.Compile("x+2*3", jit);
        check(stat.attempts == 0, "lazy expression JIT");
        check(f.EvalFloat() == 7, "first expression evaluation");
        x = 2;
        check(f.Eval().GetFloat() == 8 && f.EvalFloat() == 8, "bound expression input");
        check(stat.attempts == 1 && stat.evaluations == 3 && !stat.reuse, "cached expression and CSE setting");
        {
            Program second = parser.Compile("x+2*3", jit);
            check(second.EvalFloat() == 8 && stat.alive == 2, "independent programs");
        }
        f = parser.Compile("x*3", jit);
        check(stat.alive == 0, "programs release their code");
        check(f.EvalFloat() == 6 && f.EvalFloat() == 6 && stat.attempts == 3, "declined expression");
        ParserX unoptimized({.optimize = false});
        unoptimized.DefineVar("x", &x);
        Program fUnoptimized = unoptimized.Compile("x+6", jit);
        check(fUnoptimized.EvalFloat() == 8 && stat.attempts == 3, "expression JIT without optimization");
    }

    // Backends for batches receive the optimized bytecode, even in builds without a GPU.
    for (bool optimize : {false, true})
    {
        float_type x = 1;
        ParserX parser({.optimize = optimize});
        parser.DefineVar("x", &x);
        Statistics stat;
        Program f = parser.Compile("x=x+(2*3)", ExpressionJit(stat));
        check(stat.batchTokens == (optimize ? 5 : 7), "batch constant folding");
        check(x == 1, "batch compilation must not assign to variables");
        check(f.EvalFloat() == 7, "scalar evaluation after batch compilation");
    }

    // Errors of a batch have the messages of the parser
    struct BatchError : IJit
    {
        const char *GetName() const override { return "error"; }
        std::unique_ptr<IJit> Clone() const override { return std::make_unique<BatchError>(*this); }
        std::unique_ptr<IBatchProgram> CompileBatch(const RPN &, bool, bool) const override
        {
            struct Batch : IBatchProgram
            {
                void Eval(std::span<const BatchInput>, std::span<float_type>, std::span<const BatchOutput>) override
                {
                    throw ParserError(ErrorContext(ecINTERNAL_ERROR));
                }
            };
            return std::make_unique<Batch>();
        }
    };
    {
        const ErrorMessage messages[] = {{ecINTERNAL_ERROR, "batch translation"}};
        Program f = ParserX({.messages = messages}).Compile("1", BatchError());
        std::string message;
        try
        {
            f.Eval({}, {});
        }
        catch (ParserError &e)
        {
            message = e.GetMsg();
        }
        check(message == "batch translation", "batch error messages");
    }

    // At depth 500 the normal optimizer can combine 499 copies of x. Adding
    // them individually, as in the deeper iterative path, rounds each one away.
    const auto testDepth = [&](const std::shared_ptr<const IJit> &jit) {
        auto counter = jit ? std::make_shared<JitCounter>(jit) : nullptr;
        ParserX parser;
        const auto compile = [&](const std::string &expr) {
            return counter ? parser.Compile(expr, *counter) : parser.Compile(expr);
        };
        float_type x = 1, y = std::ldexp(float_type(1), std::numeric_limits<float_type>::digits);
        parser.DefineVar("x", &x);
        parser.DefineVar("y", &y);
        std::string expression = "y";
        for (int i = 0; i < 499; ++i)
            expression += "+x";
        Program f = compile(expression);
        check(f.EvalFloat() == y + 499, "combine terms at the depth limit");
        check(!counter || counter->GetAlive() == 1, "JIT at the depth limit");
        f = compile(expression + "+x");
        check(f.Eval().GetFloat() == y, "preserve order beyond the depth limit");
        check(!counter || counter->GetAlive() == 1, "JIT beyond the depth limit");
    };
    testDepth(nullptr);
    testDepth(std::make_shared<JitPlayback>(2));
#ifdef MUP_TEST_SLJIT
    testDepth(std::make_shared<JitSljit>());
#endif
#ifdef MUP_TEST_WASM
    testDepth(std::make_shared<JitWasm>());
#endif

    // A long product has a small evaluation stack. It must use the requested compiler.
    const auto testLongProduct = [&](const std::shared_ptr<const IJit> &jit, bool cse) {
        const auto counter = std::make_shared<JitCounter>(jit);
        float_type x = 0, y = 2;
        ParserX parser({.maxExpressionLength = 100000, .cse = cse});
        parser.DefineVar("x", &x);
        parser.DefineVar("y", &y);
        std::string expression = "y";
        for (int i = 0; i < 9000; ++i)
            expression += "*cos(x)";
        Program f = parser.Compile("y*y+" + expression + "+sin(x)", *counter);
        check(f.EvalFloat() == 6, "long product");
        check(counter->GetAlive() > 1, "long product did not generate multiple functions");
        y = 3;
        x = 1;
        check(f.Eval().GetFloat() == 9 + std::sin(x), "long product after changing variables");
        f = parser.Compile("x", *counter);
        check(counter->GetAlive() == 0, "long product did not release its code");

        // A genuine nested chain still goes through the iterative interpreter.
        expression = "x";
        for (int i = 0; i < 550; ++i)
            expression = "sin(" + expression + ")";
        x = 0;
        f = parser.Compile(expression, *counter);
        check(f.EvalFloat() == 0 && !counter->GetAlive(), "nested depth limit");
    };
    for (bool cse : {false, true})
    {
        testLongProduct(std::make_shared<JitPlayback>(2), cse);
#ifdef MUP_TEST_SLJIT
        testLongProduct(std::make_shared<JitSljit>(), cse);
#endif
#ifdef MUP_TEST_WASM
        testLongProduct(std::make_shared<JitWasm>(), cse);
#endif
    }

    // Count calls to the real form. Equal numeric inputs bound to different variables must stay distinct.
    static thread_local int calls = 0;
    class Probe : public ICallback
    {
    public:
        explicit Probe(bool pure = true)
            : ICallback(cmFUNC, "probe", 1)
        {
            if (pure)
                AddFlags(flPURE);
            SetRealForm(
                roFUNCTION,
                [](const float_type *const *args) {
                    ++calls;
                    return *args[0];
                },
                false);
        }
        void Eval(ptr_val_type *stack, int, int) override { Return(stack, 0, stack[0]->GetFloat()); }
        const char *GetDesc() const override { return ""; }
        IToken *Clone() const override { return new Probe(*this); }
    };
    for (bool cse : {false, true})
    {
        for (bool useJit : {false, true})
        {
            ParserX p({.cse = cse});
            const auto compile = [&](const std::string &expr) {
                return useJit ? p.Compile(expr, JitPlayback()) : p.Compile(expr);
            };
            float_type x = 1, y = 1;
            p.DefineVar("x", &x);
            p.DefineVar("y", &y);
            p.DefineFun(new Probe());
            for (int n : {2, 600})
            {
                std::string expression = "probe(y)";
                for (int i = 0; i < n; ++i)
                    expression += "+probe(x)";
                Program f = compile(expression);
                x = 1;
                calls = 0;
                check(f.EvalFloat() == n + 1 && calls == (cse ? 2 : n + 1), "CSE call count");
                x = 2;
                calls = 0;
                check(f.EvalFloat() == 2 * n + 1 && calls == (cse ? 2 : n + 1), "CSE after changing x");
            }

            // These terms are all different but have one common function call.
            std::vector<float_type> factors(300, 1);
            std::string sum;
            for (std::size_t i = 0; i < factors.size(); ++i)
            {
                const auto name = "v" + std::to_string(i);
                p.DefineVar(name, &factors[i]);
                if (i)
                    sum += "+";
                sum += name + "*probe(x)";
            }
            Program f = compile(sum);
            calls = 0;
            check(f.EvalFloat() == 600 && calls == (cse ? 1 : 300), "shared call across different terms");
            x = 1;
            factors.back() = 3;
            calls = 0;
            check(f.Eval().GetFloat() == 302 && calls == (cse ? 1 : 300), "shared call after changing inputs");
            f = compile("x>0 ? x : (" + sum + ")");
            calls = 0;
            check(f.EvalFloat() == 1 && calls == 0, "no shared call from an untaken branch");

            // A callback without flPURE must run twice. It does not prevent the
            // optimizer from combining the four x terms, which individually round away.
            p.RemoveFun("probe");
            p.DefineFun(new Probe(false));
            x = 1;
            y = std::ldexp(float_type(1), std::numeric_limits<float_type>::digits);
            f = compile("x+probe(y)+x+x+x+probe(y)");
            calls = 0;
            check(f.EvalFloat() == 2 * y + (cse ? 4 : 0), "independent terms beside an impure callback");
            check(calls == 2, "impure calls must not be shared");
        }
    }

    // The implementation used for testing: (a+b)*b, returns c if the result is not a number
    for (bool bFail : {false, true})
    {
        float_type a = 1, b = 2;
        const float_type c = 7;
        auto pComp = JitPlayback(8, bFail).CreateCompiler();
        pComp->Load(0, &a);
        pComp->Calc(roADD, 0, &b);
        pComp->Load(1, &b);
        pComp->Calc(roMUL, 0, 1);
        const int jump = pComp->Jump(IJitCompiler::jcNAN);
        pComp->Return();
        pComp->SetJumpTarget(jump);
        pComp->Load(0, &c);
        pComp->Return();
        auto pFun = pComp->Finish();
        check((pFun == nullptr) == bFail, "Finish must fail if this is requested");
        if (!pFun)
            continue;

        check(pFun.get()(nullptr) == 6, "(a+b)*b");
        a = std::numeric_limits<float_type>::quiet_NaN();
        check(pFun.get()(nullptr) == 7, "jump if the result is not a number");
    }

    iNumErr += TestJitWith(std::make_shared<JitPlayback>(), 16, 16);
    iNumErr += TestJitWith(std::make_shared<JitPlayback>(2), 1, 15);
    iNumErr += TestJitWith(std::make_shared<JitPlayback>(8, true), 0, 0);

    // The compiler is not available at all
    class JitUnavailable : public IJit
    {
    public:
        const char *GetName() const override { return "unavailable"; }
        std::unique_ptr<IJit> Clone() const override { return std::make_unique<JitUnavailable>(); }
    };
    iNumErr += TestJitWith(std::make_shared<JitUnavailable>(), 0, 0);

#ifdef MUP_TEST_WASM
    iNumErr += TestJitWith(std::make_shared<JitWasm>(), 16, 16);
#endif

#ifdef MUP_TEST_SLJIT
    // One formula needs 6 registers, there are only 5 on Windows with x64
    iNumErr += TestJitWith(std::make_shared<JitSljit>(), 15, 16);

    // Many parsers in several threads share the compiler
    {
        const auto pJit = std::make_shared<JitCounter>(std::make_shared<JitSljit>());
        constexpr int NUM_THREADS = 8, NUM_PARSERS = 200;
        std::vector<Program> programs(NUM_THREADS * NUM_PARSERS);
        std::vector<int> errors(NUM_THREADS);
        float_type x = 0.7;
        const auto run = [&](int nThread) {
            for (int i = nThread * NUM_PARSERS; i < (nThread + 1) * NUM_PARSERS; ++i)
            {
                ParserX p;
                p.DefineVar("x", &x);
                programs[i] = p.Compile("sin(x)*" + std::to_string(i) + "+x^2", *pJit);
                programs[i].EvalFloat();
            }

            for (int i = nThread * NUM_PARSERS; i < (nThread + 1) * NUM_PARSERS; ++i)
            {
                const float_type expected = std::sin(x) * i + x * x;
                errors[nThread] += std::abs(programs[i].EvalFloat() - expected) > 1e-12 * expected;
            }
        };

        std::vector<std::thread> threads;
        for (int i = 0; i < NUM_THREADS; ++i)
            threads.emplace_back(run, i);
        for (std::thread &thread : threads)
            thread.join();

        check(std::count(errors.begin(), errors.end(), 0) == NUM_THREADS, "results in several threads");
        check(pJit->GetAlive() == NUM_THREADS * NUM_PARSERS, "number of functions in several threads");
        programs.clear();
        check(pJit->GetAlive() == 0, "functions of several threads are not released");
    }
#endif

    *m_stream << "testing just-in-time compilers, all tests...";
    Assessment(iNumErr);
    return iNumErr;
}

} // namespace mup
