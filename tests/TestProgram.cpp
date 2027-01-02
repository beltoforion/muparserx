#include "JitPlayback.h"
#include "Test.h"

#include <cmath>
#include <functional>
#include <limits>
#include <memory>
#include <string>
#include <vector>

#ifdef MUP_TEST_SLJIT
#include "muparserx/jit/JitSljit.h"
#endif
#ifdef MUP_TEST_WASM
#include "muparserx/jit/JitWasm.h"
#endif

namespace mup
{

namespace
{

/** \brief Without the function rand it calculates x+1, like the GPU backends only for batches. */
class JitBatch : public IJit
{
public:
    const char *GetName() const override { return "batch"; }
    std::unique_ptr<IJit> Clone() const override { return std::make_unique<JitBatch>(*this); }
    std::unique_ptr<IBatchProgram> CompileBatch(const RPN &rpn, bool, bool) const override
    {
        struct Batch : IBatchProgram
        {
            void Eval(std::span<const BatchInput> inputs, std::span<float_type> results,
                      std::span<const BatchOutput>) override
            {
                for (std::size_t i = 0; i < results.size(); ++i)
                    results[i] = inputs[0].values[i] + 1;
            }
        };
        for (const auto &token : rpn.GetData())
            if (token->GetIdent() == "rand")
                throw ParserError(ErrorContext(ecBACKEND_UNSUPPORTED, -1, "rand"));
        return std::make_unique<Batch>();
    }
};

} // namespace

//---------------------------------------------------------------------------
/** \brief Programs created by ParserX::Compile. */
int ParserTester::TestProgram()
{
    int iNumErr = 0;
    *m_stream << "testing programs...";

    const auto check = [&](bool bOk, const std::string &sWhat) {
        ParserTester::c_iCount++;
        if (!bOk)
        {
            *m_stream << "\n  program: " << sWhat;
            iNumErr++;
        }
    };
    const auto error = [](const std::function<void()> &fun) {
        try
        {
            fun();
        }
        catch (ParserError &e)
        {
            return e.GetCode();
        }
        return ecUNDEFINED;
    };
    using Column = std::vector<float_type>;
    const float_type nan = std::numeric_limits<float_type>::quiet_NaN();

    // Several programs of one parser, they do not depend on it
    {
        float_type x = 2;
        Program f, g, copied;
        {
            ParserX p({.packages = pckALL_COMPLEX, .autoCreateVar = true, .seed = 1});
            p.DefineVar("x", &x);
            f = p.Compile("x+1");
            g = p.Compile("y=x*2; z=[3,4,5]; y+z[1]+det([2,0;0,3])+max(z)+(rand()<1 ? 1 : 0)");
            check(f.EvalFloat() == 3 && g.EvalFloat() == 20, "two programs");
            p.ClearVar();
            p.ClearFun();
            check(f.EvalFloat() == 3 && g.EvalFloat() == 20, "programs after changing the parser");

            p = ParserX();
            p.DefineVar("x", &x);
            copied = ParserX(p).Compile("sin(x)");
        }
        x = 3;
        check(f.EvalFloat() == 4 && g.EvalFloat() == 22 && copied.EvalFloat() == std::sin(x),
              "programs without parser");
        check(f.GetExpr() == "x+1", "GetExpr");

        Program moved = std::move(g);
        check(moved.EvalFloat() == 22 && moved.Eval().GetFloat() == 22, "moved program");
        check(error([&] { g.EvalFloat(); }) == ecEMPTY_PROGRAM && error([&] { g.Eval(); }) == ecEMPTY_PROGRAM &&
                  error([&] { Program().GetExpr(); }) == ecEMPTY_PROGRAM,
              "empty program");
    }

    // Errors in the formula are reported by Compile, missing values by Eval
    {
        ParserX p({.autoCreateVar = true});
        check(error([&] { p.Compile("1+"); }) == ecUNEXPECTED_EOF, "syntax error");
        check(error([&] { p.Compile("# nothing"); }) == ecUNEXPECTED_EOF, "only a comment");
        check(p.Compile("1+1").EvalFloat() == 2, "the parser can be used after an error");
        Program f = p.Compile("later+1");
        check(error([&] { f.Eval(); }) == ecVARIABLE_WITHOUT_VALUE, "no value");
        *p.GetVar().at("later")->AsIValue() = float_type(4);
        check(f.EvalFloat() == 5, "value assigned later");
    }

    // Batches with each CPU backend return the same results as single points
    std::vector<std::unique_ptr<IJit>> backends;
    backends.push_back(nullptr);
    backends.push_back(std::make_unique<JitPlayback>());
#ifdef MUP_TEST_SLJIT
    backends.push_back(std::make_unique<JitSljit>());
#endif
#ifdef MUP_TEST_WASM
    backends.push_back(std::make_unique<JitWasm>());
#endif
    const Column xs = {-2, -0.5, 0, 1, 3.25, nan};
    for (const auto &backend : backends)
    {
        const std::string name = backend ? backend->GetName() : "Bytecode";
        const auto compile = [&](ParserX &p, const std::string &expr) {
            return backend ? p.Compile(expr, *backend) : p.Compile(expr);
        };
        for (const char *szExpr :
             {"x", "3", "a*x+1", "x>0", "x>0 ? a : -a", "s=a*x; s*s+1", "x=x+1; x*a", "s=x>0; s ? 1 : 2", "sin(x)^2*a",
              "s=x; s+=a; s*2", "[x,a,3][1]+x", "max([x,a])", "[m,n]=size([x,a,x]); m*10+n+x", "x&&a ? 1 : 2",
              "s=[x,a]; t=s*2; t[1]+x", "x>0 && a>0 ? sqrt(x*a) : 7"})
        {
            float_type x = 77, a = 1.5;
            ParserX p({.autoCreateVar = true});
            p.DefineVar("x", &x);
            p.DefineVar("a", &a);
            const auto evaluate = [&](float_type val) {
                // A separate parser: no values of previous points
                ParserX pPoint({.autoCreateVar = true});
                float_type vx = val;
                pPoint.DefineVar("x", &vx);
                pPoint.DefineVar("a", &a);
                Value res;
                try
                {
                    res = pPoint.Compile(szExpr).Eval();
                }
                catch (ParserError &)
                {
                    return std::string("error");
                }
                return Value(res.GetType() == 'b' ? float_type(res.GetBool()) : res.GetFloat()).ToString();
            };

            std::string expected, result;
            const std::size_t num = evaluate(nan) == "error" ? xs.size() - 1 : xs.size();
            for (std::size_t i = 0; i < num; ++i)
                expected += evaluate(xs[i]) + " ";

            Column out(num);
            const std::string expr = szExpr;
            Program f = compile(p, expr);
            std::vector<Program::Input> inputs;
            if (p.GetExprVar(expr).contains("a"))
                inputs.push_back({"a", {&a, 1}});
            if (expr != "3")
                inputs.push_back({"x", {xs.data(), num}});
            const auto code = error([&] { f.Eval(inputs, out); });
            for (float_type val : out)
                result += Value(val).ToString() + " ";
            if (expected.find("error") != std::string::npos)
                check(code != ecUNDEFINED, name + " batch must fail: " + szExpr);
            else
                check(code == ecUNDEFINED && result == expected,
                      name + " batch " + szExpr + ": " + result + "; expected " + expected);
            check(x == 77 && a == 1.5, name + " a batch must not change variables: " + szExpr);
        }

        // Assigned variables
        float_type x = 5, k = 2;
        ParserX p({.autoCreateVar = true});
        p.DefineVar("x", &x);
        p.DefineVar("k", &k);
        Program f = compile(p, "s=k*x; b=s>1; x=x+1; s+x");
        Column in = {0, 1, 2}, out(3), s(3), b(3), single = {2};
        f.Eval({{"x", in}, {"k", single}}, out, {{"s", s}, {"b", b}, {"x", in}});
        check(out == Column{1, 4, 7} && s == Column{0, 2, 4} && b == Column{0, 1, 1} && in == Column{1, 2, 3},
              name + " assigned variables");
        check(x == 5 && f.EvalFloat() == 16 && x == 6, name + " single point after a batch");

        // The same checks as on the GPU
        check(error([&] { f.Eval({{"x", in}}, out); }) == ecCOLUMN_COUNT, name + " missing column");
        check(error([&] { f.Eval({{"x", in}, {"y", in}}, out); }) == ecUNKNOWN_COLUMN, name + " unknown column");
        check(error([&] { f.Eval({{"x", in}, {"x", in}}, out); }) == ecDUPLICATE_COLUMN, name + " duplicate column");
        check(error([&] { f.Eval({{"x", in}, {"k", {in.data(), 2}}}, out); }) == ecCOLUMN_SIZE, name + " column size");
        check(error([&] { f.Eval({{"x", in}, {"k", in}}, out, {{"s", single}}); }) == ecCOLUMN_SIZE,
              name + " output size");
        f.Eval({{"x", {}}, {"k", single}}, {});

        // A value of a previous point must not be used
        f = compile(p, "x>1 ? (v=x) : 0; v");
        check(error([&] { f.Eval({{"x", in}}, out); }) == ecVARIABLE_WITHOUT_VALUE, name + " conditional assignment");
        in = {2, 3, 4};
        f.Eval({{"x", in}}, out);
        check(out == in, name + " conditional assignment for all points");
        check(error([&] { compile(p, "[x,1]").Eval({{"x", in}}, out); }) == ecTYPE_CONFLICT,
              name + " vector as result");
    }

    // The backend of the last evaluation and the reason for not using the requested one
    {
        float_type x = 1;
        Value v = true;
        ParserX p;
        p.DefineVar("x", &x);
        p.DefineVar("v", Variable(&v));
        Column in = {1, 2}, out(2);

        Program f = p.Compile("x+1");
        check(f.GetBackend() == "Bytecode" && f.GetFallbackReason().empty(), "bytecode before the evaluation");
        f.Eval();
        check(f.GetBackend() == "Bytecode" && f.GetFallbackReason().empty(), "bytecode");

        f = p.Compile("x+1", JitPlayback());
        check(f.GetBackend() == "playback", "backend before the evaluation");
        f.EvalFloat();
        check(f.GetBackend() == "playback" && f.GetFallbackReason().empty(), "backend of EvalFloat");
        f.Eval({{"x", in}}, out);
        check(f.GetBackend() == "playback" && f.GetFallbackReason().empty(), "backend of a batch");

        f = p.Compile("x+rand()", JitPlayback(8, true));
        f.Eval();
        check(f.GetBackend() == "Bytecode" && !f.GetFallbackReason().empty(), "no code");

        f = p.Compile("[x,1]*2+sum(x)", JitPlayback());
        f.Eval();
        check(f.GetBackend() == "Bytecode" &&
                  f.GetFallbackReason() == "The backend does not support this expression: [].",
              "unsupported operator: " + f.GetFallbackReason());

        // The type of a variable may change
        f = p.Compile("v*2+x", JitPlayback());
        v = float_type(3);
        check(f.EvalFloat() == 7 && f.GetBackend() == "playback", "variable with a number");
        v = Value(2, 1, 1);
        f = p.Compile("v*2", JitPlayback());
        f.Eval();
        check(f.GetBackend() == "Bytecode" &&
                  f.GetFallbackReason() == "A variable or an intermediate result is not a real number.",
              "variable with a matrix: " + f.GetFallbackReason());
        v = float_type(1);
        f.Eval();
        check(f.GetBackend() == "playback" && f.GetFallbackReason().empty(), "variable with a number again");

        ParserX slow({.optimize = false, .messages = messagesGerman()});
        slow.DefineVar("x", &x);
        f = slow.Compile("x+1", JitPlayback());
        f.Eval();
        check(f.GetBackend() == "Bytecode" && f.GetFallbackReason() == "Die Optimierung ist ausgeschaltet.",
              "optimizer turned off: " + f.GetFallbackReason());

        // A backend for batches
        const std::unique_ptr<IJit> backend = std::make_unique<JitBatch>();
        f = p.Compile("x+1", *backend);
        check(f.GetBackend() == "batch", "batch backend before the evaluation");
        f.Eval({{"x", in}}, out);
        check(f.GetBackend() == "batch" && f.GetFallbackReason().empty() && out == Column{2, 3}, "batch backend");
        check(f.EvalFloat() == 2 && f.GetBackend() == "Bytecode" &&
                  f.GetFallbackReason() == "The backend calculates only batches, this was a single point.",
              "single point of a batch backend: " + f.GetFallbackReason());
        f = p.Compile("x+0*rand()", *backend);
        check(f.GetBackend() == "Bytecode", "declined before the evaluation");
        f.Eval({{"x", in}}, out);
        check(f.GetBackend() == "Bytecode" && out == in &&
                  f.GetFallbackReason() == "The backend does not support this expression: rand.",
              "declined batch: " + f.GetFallbackReason());
    }

    Assessment(iNumErr);
    return iNumErr;
}

} // namespace mup
