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

#include "muparserx/Parser.h"
#include "muparserx/jit/JitCuda.h"
#include "JitPlayback.h"
#include <cuda.h>
#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <vector>

using namespace mup;

static void Check(bool success, const std::string &message)
{
    if (!success)
        throw std::runtime_error(message);
}

template <class F> static void Reject(F test, const std::string &message)
{
    try
    {
        test();
    }
    catch (const ParserError &error)
    {
        Check(!error.GetMsg().empty(), "missing error message");
        return;
    }
    throw std::runtime_error("Expected rejection of " + message);
}

static void TestUnsupported()
{
    double x = 2;
    ParserX parser;
    parser.DefineVar("x", &x);
    for (const char *expr : {"rand()+x", "[x,2]", "\"test\""})
    {
        parser.SetExpr(expr);
        Reject([&] { parser.CompileBatch(JitCuda()); }, expr);
        Check(x == 2, "compilation changed x");
    }

    class Replacement : public ICallback
    {
    public:
        Replacement()
            : ICallback(cmFUNC, "sin", 1)
        {
            AddFlags(flPURE);
            SetRealForm(roFUNCTION, MUP_REAL_FUNC(2 *), false);
        }
        void Eval(ptr_val_type *stack, int, int) override { Return(stack, 0, 2 * stack[0]->GetFloat()); }
        const char *GetDesc() const override { return ""; }
        IToken *Clone() const override { return new Replacement(*this); }
    };

    parser.RemoveFun("sin");
    parser.DefineFun(new Replacement);
    parser.SetExpr("sin(x)");
    Reject([&] { parser.CompileBatch(JitCuda()); }, "custom sin");
    Check(parser.EvalFloat() == 4, "custom sin on CPU");
    std::string expression = "x";
    for (int i = 0; i < 600; ++i)
        expression += "*sin(x)";
    parser.SetExpr(expression);
    Reject([&] { parser.CompileBatch(JitCuda()); }, "custom sin in a long product");

    ParserX translated({.messages = messagesGerman()});
    translated.SetExpr("rand()");
    try
    {
        translated.CompileBatch(JitCuda());
        Check(false, "unsupported CUDA function");
    }
    catch (const ParserError &error)
    {
        Check(error.GetCode() == ecGPU_UNSUPPORTED && error.GetExpr() == "rand()" &&
                  error.GetMsg().starts_with("Dieser Ausdruck"),
              "translated compilation error");
    }

    ParserX complex(pckALL_COMPLEX);
    complex.DefineVar("x", &x);
    complex.SetExpr("sqrt(x)");
    Reject([&] { complex.CompileBatch(JitCuda()); }, "complex sqrt");
}

static void TestScalar()
{
    auto jit = std::make_shared<JitCounter>(std::make_shared<JitCuda>());
    double x = 2;
    Value y(3);
    ParserX parser({.jit = jit});
    parser.DefineVar("x", &x);
    parser.DefineVar("y", Variable(&y));
    parser.SetExpr("x*y+1");
    Check(jit->GetCreated() == 0, "eager CUDA compilation");
    Check(parser.EvalFloat() == 7, "first scalar CUDA evaluation");
    x = 4;
    y = 5;
    Check(parser.Eval().GetFloat() == 21, "scalar CUDA bindings");
    Check(jit->GetCreated() == 1 && jit->GetEvaluations() == 2, "scalar CUDA cache");

    y = "bad";
    try
    {
        parser.EvalFloat();
        Check(false, "expected type error");
    }
    catch (const ParserError &)
    {}
    y = 6;
    Check(parser.EvalFloat() == 25 && jit->GetEvaluations() == 3 && jit->GetCreated() == 1,
          "resume CUDA after temporary type change");

    parser.SetExpr("x<y");
    Check(jit->GetAlive() == 0, "discard stale CUDA program");
    Check(parser.Eval().GetBool() && jit->GetEvaluations() == 4, "boolean CUDA result");
    x = 7;
    Check(!parser.Eval().GetBool(), "updated comparison");

    parser.SetExpr("x=x+1");
    Check(parser.EvalFloat() == 8 && x == 8 && jit->GetAlive() == 1, "CUDA assigns once");
    parser.SetExpr("x=x+1\nx+rand()");
    parser.Eval();
    Check(x == 9 && jit->GetAlive() == 0, "unsupported program applies assignments only once on the CPU");
    parser.SetExpr("x");
    Check(parser.Eval().IsVariable(), "preserve a single variable");

    // A CUDA driver failure must not silently change the backend on subsequent calls.
    ParserX invalid({.jit = std::make_shared<JitCuda>(-1)});
    invalid.DefineVar("x", &x);
    invalid.SetExpr("x+1");
    for (int i = 0; i < 2; ++i)
    {
        bool failed = false;
        try
        {
            invalid.EvalFloat();
        }
        catch (const ParserError &error)
        {
            failed = error.GetCode() == ecGPU_DRIVER && !error.GetMsg().empty();
        }
        Check(failed, "invalid CUDA device");
    }
}

static void TestStatements()
{
    const char *flood = "slope=(Zm-Zv)/L\nscale=Ks*B*sqrt(slope)\nH=(Q/scale)^(3/5)\nlevel=H+Zv\nS=level-(Zb+Hd)";
    double Q = 1013, Ks = 30, Zv = 50, Zm = 55, Hd = 8, Zb = 55.5, L = 5000, B = 300, H = -1, S = -1;
    auto jit = std::make_shared<JitCounter>(std::make_shared<JitCuda>());
    ParserX parser({.autoCreateVar = true, .jit = jit});
    parser.DefineVar("Q", &Q);
    parser.DefineVar("Ks", &Ks);
    parser.DefineVar("Zv", &Zv);
    parser.DefineVar("Zm", &Zm);
    parser.DefineVar("Hd", &Hd);
    parser.DefineVar("Zb", &Zb);
    parser.DefineVar("L", &L);
    parser.DefineVar("B", &B);
    parser.DefineVar("H", &H);
    parser.DefineVar("S", &S);
    parser.SetExpr(flood);
    const auto height = [&](double q) { return std::pow(q / (Ks * B * std::sqrt((Zm - Zv) / L)), 0.6); };
    for (double q : {1013., 1500., 200.})
    {
        Q = q;
        const auto result = parser.EvalFloat();
        Check(result == S && std::abs(H - height(Q)) < 1e-13 && S == H + Zv - (Zb + Hd), "scalar flood outputs");
    }
    Check(jit->GetCreated() == 1 && jit->GetEvaluations() == 3, "flood model must run on CUDA");
    parser.SetExpr("H=H+1\nS=H+1\nH=S*2\nH+S");
    H = 1;
    Check(parser.Eval().GetFloat() == 9 && H == 6 && S == 3, "repeated assignment");
    Check(parser.EvalFloat() == 24 && H == 16 && S == 8, "read the updated inputs");
    parser.DefineVar("alias", &H);
    parser.SetExpr("H=3\nalias=alias+1\nS=H+alias\nS>7");
    Check(parser.Eval().GetBool() && H == 4 && S == 8 && jit->GetEvaluations() == 6, "aliased assignment");
    Value v("text");
    parser.DefineVar("v", Variable(&v));
    parser.SetExpr("v=Q\nH=v+1\nv=H>0");
    Check(parser.Eval().GetBool() && v.GetBool() && H == Q + 1 && jit->GetEvaluations() == 7, "typed targets");

    for (bool optimize : {true, false})
    {
        ParserX batch({.autoCreateVar = true, .optimize = optimize});
        batch.SetExpr(flood);
        auto gpu = batch.CompileBatch(JitCuda());
        const double qs[] = {1013, 1500, 200};
        double h[3], s[3], result[3];
        const std::vector<double> ks(3, Ks), zv(3, Zv), zm(3, Zm), hd(3, Hd), zb(3, Zb), l(3, L), b(3, B);
        gpu.Eval({{"Q", qs}, {"Ks", ks}, {"Zv", zv}, {"Zm", zm}, {"Hd", hd}, {"Zb", zb}, {"L", l}, {"B", b}}, result,
                 {{"S", s}, {"H", h}});
        for (int i = 0; i < 3; ++i)
            Check(std::abs(h[i] - height(qs[i])) < 1e-13 && s[i] == h[i] + Zv - (Zb + Hd) && result[i] == s[i],
                  "batch flood outputs");
        batch.SetExpr("x=x+1\ny=x>1 ? x*x : -x\nx=y+x\nx-y");
        auto seq = batch.CompileBatch(JitCuda());
        double x[] = {1, 2, -1};
        seq.Eval({{"x", x}}, result, {{"x", x}, {"y", s}});
        Check(x[0] == 6 && x[1] == 12 && x[2] == 0 && result[0] == 2 && s[1] == 9, "in-place batch outputs");
        seq.Eval({{"x", x}}, result);
        Check(result[0] == 7 && result[2] == 1, "optional batch outputs");
        Reject([&] { seq.Eval({{"x", x}}, result, {{"z", s}}); }, "unknown output");
        Reject([&] { seq.Eval({{"x", x}}, result, {{"x", h}, {"x", s}}); }, "duplicate output");
        Reject([&] { seq.Eval({{"x", x}}, result, {{"x", {}}}); }, "wrong output size");
        seq.Eval({{"x", {}}}, {}, {{"y", {}}});
        batch.SetExpr("x=3\nx+5\nx*2");
        auto constants = batch.CompileBatch(JitCuda());
        constants.Eval({}, result, {{"x", x}});
        Check(result[0] == 6 && result[2] == 6 && x[1] == 3, "write-only target requires no input");
    }
}

static void TestBatch()
{
    auto program = [] {
        double x = 3;
        ParserX parser({.messages = messagesGerman()});
        parser.DefineVar("x", &x);
        parser.DefineVar("y", &x);
        parser.SetExpr("x - 2*y");
        Check(parser.EvalFloat() == -3, "initial CPU evaluation");
        auto gpu = parser.CompileBatch(JitCuda());
        Check(parser.EvalFloat() == -3 && x == 3, "scalar evaluator after CUDA compilation");
        parser.SetExpr("0");
        return gpu;
    }();

    for (int n : {0, 1, 255, 256, 257, 1000003, 5})
    {
        std::vector<double> xs(n), ys(n), out(n);
        for (int i = 0; i < n; ++i)
        {
            xs[i] = i + n;
            ys[i] = i - 3;
        }
        program.Eval({{"y", ys}, {"x", xs}}, out);
        for (int i = 0; i < n; ++i)
            Check(out[i] == xs[i] - 2 * ys[i], "wrong batch result");
    }

    std::vector<double> a = {1, 2}, b = {3, 4};
    Reject([&] { program.Eval({{"x", a}}, b); }, "missing column");
    Reject([&] { program.Eval({{"x", a}, {"x", a}}, b); }, "duplicate column");
    Reject([&] { program.Eval({{"x", a}, {"z", a}}, b); }, "unknown column");
    Reject([&] { program.Eval({{"x", a}, {"y", {}}}, b); }, "short column");
    try
    {
        program.Eval({{"x", a}, {"bad", b}}, b);
        Check(false, "unknown CUDA column");
    }
    catch (const ParserError &error)
    {
        Check(error.GetCode() == ecGPU_UNKNOWN_COLUMN && error.GetToken() == "bad" &&
                  error.GetMsg() == "Unbekannte Spalte 'bad'.",
              "translation after parser destruction");
    }
    program.Eval({{"x", a}, {"y", b}}, a);
    Check(a[0] == -5 && a[1] == -6, "in-place results");

    ParserX parser;
    parser.SetExpr("1/3+pi");
    auto constant = parser.CompileBatch(JitCuda());
    constant.Eval({}, b);
    Check(b[0] == parser.EvalFloat() && b[0] == b[1], "constant");

    ParserX automatic({.autoCreateVar = true});
    automatic.SetExpr("sin(x) + y^2 / sqrt(z)");
    auto formula = automatic.CompileBatch(JitCuda());
    Check(automatic.GetVar().empty(), "batch compilation created scalar variables");
    const double x[] = {0, 0}, y[] = {3, 4}, z[] = {4, 16};
    formula.Eval({{"x", x}, {"y", y}, {"z", z}}, b);
    Check(b[0] == 4.5 && b[1] == 4, "automatic variables");
}

/** \brief A column with a single value applies to all points. */
static void TestSingleValues()
{
    ParserX parser({.autoCreateVar = true});
    parser.SetExpr("s=a*x+b\ns-c*y");
    auto program = parser.CompileBatch(JitCuda());
    const double a = 2, b = 5, c = 3, one = 1;
    for (int n : {0, 1, 2, 257, 8192, 8193, 1000003, 5})
    {
        std::vector<double> x(n), y(n), out(n), s(n);
        for (int i = 0; i < n; ++i)
        {
            x[i] = i % 1000;
            y[i] = i % 77;
        }
        program.Eval({{"a", {&a, 1}}, {"b", {&b, 1}}, {"c", {&c, 1}}, {"x", x}, {"y", y}}, out, {{"s", s}});
        for (int i = 0; i < n; ++i)
            Check(s[i] == 2 * x[i] + 5 && out[i] == s[i] - 3 * y[i], "single values");

        // The other way round, columns and single values may change with each call
        const std::vector<double> as(n, 4), bs(n, 1), cs(n, 1);
        program.Eval({{"a", as}, {"b", bs}, {"c", cs}, {"x", {&one, 1}}, {"y", y}}, out);
        for (int i = 0; i < n; ++i)
            Check(out[i] == 5 - y[i], "other single values");
    }

    std::vector<double> x(4), out(4), two(2), single(1);
    const auto eval = [&](std::span<const double> y, std::span<double> s) {
        program.Eval({{"a", x}, {"b", x}, {"c", x}, {"x", x}, {"y", y}}, out, {{"s", s}});
    };
    Reject([&] { eval(two, x); }, "two values for four points");
    Reject([&] { eval(x, single); }, "one value for an output");

    // Many columns and an expression evaluated in several stages
    std::string sum = "x*x";
    for (int i = 0; i < 1000; ++i)
        sum += "+a" + std::to_string(i) + "*x";
    parser.SetExpr(sum);
    auto large = parser.CompileBatch(JitCuda());
    std::vector<std::string> names;
    std::vector<double> values(1000);
    for (int i = 0; i < 1000; ++i)
    {
        names.push_back("a" + std::to_string(i));
        values[i] = i;
    }
    for (int n : {3, 10000})
    {
        std::vector<double> x(n), out(n);
        for (int i = 0; i < n; ++i)
            x[i] = i;
        std::vector<CudaProgram::Input> inputs = {{"x", x}};
        for (int i = 0; i < 1000; ++i)
            inputs.push_back({names[i], {&values[i], 1}});
        large.Eval(inputs, out);
        for (int i = 0; i < n; ++i)
            Check(out[i] == x[i] * x[i] + 499500 * x[i], "many single values");
    }
}

static void TestLargeArguments()
{
    ParserX parser({.autoCreateVar = true});
    parser.SetExpr("p=pow(x,x)\nq=y^17\nr=mod(p+0.5,-5)\ns=rem(z,q)\nt=gammaln(z)");
    auto gpu = parser.CompileBatch(JitCuda());
    const double x[] = {40}, y[] = {10}, z[] = {1e300};
    double p[1], q[1], r[1], s[1], t[1];
    gpu.Eval({{"x", x}, {"y", y}, {"z", z}}, t, {{"p", p}, {"q", q}, {"r", r}, {"s", s}});
    // Nearest doubles to the exact integer powers. A one-ulp error changes the remainder.
    Check(p[0] == 0x1.d6329f1c35ca5p+212 && q[0] == 1e17, "rounded integer powers");
    Check(r[0] == -3 && s[0] == std::fmod(z[0], 1e17), "remainders after integer powers");
    Check(t[0] == 0x1.017f38e7a1ab5p+1006, "log gamma of a large positive argument");
}

static void TestReciprocal()
{
    // One ulp in the divisor can change mod by the entire divisor.
    const double xs[] = {0, 1, 35, -1, 34, 36};
    for (bool optimize : {true, false})
    {
        double a = 0;
        ParserX cpu({.optimize = optimize});
        cpu.DefineVar("a", &a);
        for (const char *expression : {"mod(1, ((a-3)-(2)^5)^-1)", "mod(1, pow(a-35,-1))"})
        {
            cpu.SetExpr(expression);
            auto gpu = cpu.CompileBatch(JitCuda());
            double out[std::size(xs)];
            gpu.Eval({{"a", xs}}, out);
            for (std::size_t i = 0; i < std::size(xs); ++i)
            {
                a = xs[i];
                const double expected = cpu.EvalFloat();
                Check(out[i] == expected || (std::isnan(out[i]) && std::isnan(expected)), expression);
            }
        }
    }
}

static void TestMath()
{
    const double inf = std::numeric_limits<double>::infinity();
    const std::vector<double> xs = {-inf, -2.5, -1, -0.0, 0.0, 0.3, 1, 1.5, 2, 10, inf, std::nan("")};
    for (bool optimize : {true, false})
    {
        double x = 0;
        ParserX parser({.optimize = optimize});
        parser.DefineVar("x", &x);
        for (const char *expr :
             {"x", "x^4-x*3+pi", "sin(x)+cos(x)+exp(x)", "sqrt(x)", "log(abs(x))", "x > 0 ? sqrt(x) : -x",
              "x != 0 && 1/x > 0", "isnan(x) || isinf(x)", "(x > 0 && x < 2 ? sqrt(x) : (x == 0 ? 1 : -x))^2",
              "x^5 + pow(x, 2)", "mod(x,3)", "min(x,0)", "min(0,x)", "max(0,x)", "max(x,2,3)", "sign(x)", "round(x)"})
        {
            parser.SetExpr(expr);
            auto gpu = parser.CompileBatch(JitCuda());
            std::vector<double> out(xs.size());
            gpu.Eval({{"x", xs}}, out);
            for (std::size_t i = 0; i < xs.size(); ++i)
            {
                x = xs[i];
                const auto &value = parser.Eval();
                const double expected = value.GetType() == 'b' ? value.GetBool() : value.GetFloat();
                const double actual = out[i];
                const bool equal = (std::isnan(expected) && std::isnan(actual)) ||
                                   (expected == actual && std::signbit(expected) == std::signbit(actual)) ||
                                   (expected != 0 && std::isfinite(expected) &&
                                    std::abs(actual - expected) <= 1e-12 * std::abs(expected));
                Check(equal, std::string(expr) + " at " + std::to_string(x) + " expected " + std::to_string(expected) +
                                 " got " + std::to_string(actual));
            }
        }
    }
}

static void TestLongProducts()
{
    // The CUDA compiler must apply the same term merging as the CPU at depth 500.
    {
        double x = 1, y = std::ldexp(1.0, std::numeric_limits<double>::digits);
        ParserX parser({.jit = std::make_shared<JitCuda>()});
        parser.DefineVar("x", &x);
        parser.DefineVar("y", &y);
        std::string sum = "y";
        for (int i = 0; i < 499; ++i)
            sum += "+x";
        parser.SetExpr(sum);
        Check(parser.EvalFloat() == y + 499, "CUDA sum at the depth limit");
        auto batch = parser.CompileBatch(JitCuda());
        double out[1];
        batch.Eval({{"x", {&x, 1}}, {"y", {&y, 1}}}, out);
        Check(out[0] == y + 499, "CUDA batch at the depth limit");
    }

    std::string expression = "0.5*y";
    for (int i = 0; i < 1500; ++i)
        expression += "*cos(x)";
    const auto aliased = expression + "+y*alias+sin(x)";
    expression += "+y*y+sin(x)";
    for (bool cse : {false, true})
    {
        auto jit = std::make_shared<JitCounter>(std::make_shared<JitCuda>());
        ParserX scalar({.jit = jit, .maxExpressionLength = aliased.size(), .cse = cse});
        double x = 0, y = 2;
        scalar.DefineVar("x", &x);
        scalar.DefineVar("y", &y);
        scalar.DefineVar("alias", &y);
        scalar.SetExpr(aliased);
        Check(scalar.EvalFloat() == 5, "long scalar CUDA expression");
        y = 4;
        Check(scalar.Eval().GetFloat() == 18 && jit->GetCreated() == 1 && jit->GetEvaluations() == 2,
              "long scalar CUDA expression after changing inputs");

        ParserX parser({.autoCreateVar = true, .maxExpressionLength = expression.size(), .cse = cse});
        parser.SetExpr(expression);
        auto gpu = parser.CompileBatch(JitCuda());
        parser.SetExpr("1");
        // More than one tile with CSE off. Each row has a different result.
        const int rows = cse ? 257 : 12001;
        std::vector<double> xs(rows), ys(rows), out(rows);
        for (int i = 0; i < rows; ++i)
        {
            xs[i] = i % 2;
            ys[i] = i + 1;
        }
        gpu.Eval({{"y", ys}, {"x", xs}}, out);
        for (int i = 0; i < rows; ++i)
        {
            const double expected = ys[i] * ys[i] + (i % 2 ? std::sin(1.0) : 0.5 * ys[i]);
            Check(std::abs(out[i] - expected) <= 1e-14 * expected, "long product");
        }
    }
}

int main()
{
    try
    {
        TestUnsupported();
        const auto status = cuInit(0);
        if (status == CUDA_ERROR_NO_DEVICE)
        {
            std::cout << "No CUDA device available\n";
            return 77;
        }
        Check(status == CUDA_SUCCESS, "CUDA initialization failed with error " + std::to_string(status));
        CUcontext before, after;
        Check(cuCtxGetCurrent(&before) == CUDA_SUCCESS, "initial context");
        TestLargeArguments();
        TestReciprocal();
        TestStatements();
        TestScalar();
        TestBatch();
        TestSingleValues();
        TestLongProducts();
        TestMath();
        Check(cuCtxGetCurrent(&after) == CUDA_SUCCESS && before == after, "CUDA context changed");
        std::cout << "CUDA scalar and batch tests passed\n";
        return 0;
    }
    catch (const ParserError &error)
    {
        std::cerr << error.GetMsg() << "\n";
    }
    catch (const std::exception &error)
    {
        std::cerr << error.what() << "\n";
    }
    return 1;
}
