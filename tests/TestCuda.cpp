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

/** \brief Compile for the GPU, the bytecode must not be used instead. */
static Program Compile(ParserX &parser, const std::string &expr, const IJit &jit = JitCuda())
{
    Program f = parser.Compile(expr, jit);
    Check(f.GetBackend() == "CUDA" && f.GetFallbackReason().empty(), "declined " + expr.substr(0, 100));
    return f;
}

/** \brief The bytecode calculates expressions CUDA does not support. */
static Program Decline(ParserX &parser, const std::string &expr, const std::string &reason)
{
    Program f = parser.Compile(expr, JitCuda());
    Check(f.GetBackend() == "Bytecode" && f.GetFallbackReason().ends_with(reason),
          expr.substr(0, 100) + ": " + f.GetFallbackReason());
    return f;
}

static void TestUnsupported()
{
    double x = 2;
    ParserX parser;
    parser.DefineVar("x", &x);
    for (const auto &[expr, reason] : std::initializer_list<std::pair<const char *, const char *>>{
             {"rand()+x", ": rand."}, {"[x,2]", ": []."}, {"\"test\"", "expression."}})
    {
        Decline(parser, expr, reason);
        Check(x == 2, "compilation changed x");
    }

    const std::vector<double> xs = {2, 3};
    std::vector<double> out(2);
    Program vector = Decline(parser, "[x,2][0]*2", ": [].");
    vector.Eval({{"x", xs}}, out);
    Check(out[0] == 4 && out[1] == 6 && vector.GetBackend() == "Bytecode", "batch calculated by the CPU");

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
    Program f = Decline(parser, "sin(x)", ": sin.");
    Check(f.EvalFloat() == 4, "custom sin on CPU");
    std::string expression = "x";
    for (int i = 0; i < 600; ++i)
        expression += "*sin(x)";
    Decline(parser, expression, ": sin.");

    ParserX translated({.messages = messagesGerman()});
    Check(translated.Compile("rand()", JitCuda()).GetFallbackReason().starts_with("Das Backend"), "translated reason");

    ParserX complex(pckALL_COMPLEX);
    complex.DefineVar("x", &x);
    Check(complex.Compile("sqrt(x)", JitCuda()).GetBackend() == "Bytecode", "complex sqrt");
}

static void TestScalar()
{
    const auto jit = std::make_shared<JitCounter>(std::make_shared<JitCuda>());
    double x = 2;
    Value y(3);
    ParserX parser;
    parser.DefineVar("x", &x);
    parser.DefineVar("y", Variable(&y));
    Program f = Compile(parser, "x*y+1", *jit);
    Check(jit->GetCreated() == 0, "eager CUDA compilation for single points");
    Check(f.EvalFloat() == 7 && f.GetBackend() == "CUDA", "first scalar CUDA evaluation");
    x = 4;
    y = 5;
    Check(f.Eval().GetFloat() == 21, "scalar CUDA bindings");
    Check(jit->GetCreated() == 1 && jit->GetEvaluations() == 2, "scalar CUDA cache");

    y = "bad";
    try
    {
        f.EvalFloat();
        Check(false, "expected type error");
    }
    catch (const ParserError &)
    {}
    y = 6;
    Check(f.EvalFloat() == 25 && jit->GetEvaluations() == 3 && jit->GetCreated() == 1,
          "resume CUDA after temporary type change");

    f = parser.Compile("x<y", *jit);
    Check(jit->GetAlive() == 0, "discard stale CUDA program");
    Check(f.Eval().GetBool() && jit->GetEvaluations() == 4, "boolean CUDA result");
    x = 7;
    Check(!f.Eval().GetBool(), "updated comparison");

    f = parser.Compile("x=x+1", *jit);
    Check(f.EvalFloat() == 8 && x == 8 && jit->GetAlive() == 1, "CUDA assigns once");
    f = parser.Compile("x=x+1\nx+rand()", *jit);
    f.Eval();
    Check(x == 9 && jit->GetAlive() == 0, "unsupported program applies assignments only once on the CPU");
    f = parser.Compile("x", *jit);
    Check(f.Eval().IsVariable(), "preserve a single variable");

    // A CUDA driver failure must not silently change the backend.
    bool failed = false;
    try
    {
        parser.Compile("x+1", JitCuda(-1));
    }
    catch (const ParserError &error)
    {
        failed = error.GetCode() == ecGPU_DRIVER && !error.GetMsg().empty() && error.GetExpr() == "x+1";
    }
    Check(failed, "invalid CUDA device");
}

static void TestStatements()
{
    const char *flood = "slope=(Zm-Zv)/L\nscale=Ks*B*sqrt(slope)\nH=(Q/scale)^(3/5)\nlevel=H+Zv\nS=level-(Zb+Hd)";
    double Q = 1013, Ks = 30, Zv = 50, Zm = 55, Hd = 8, Zb = 55.5, L = 5000, B = 300, H = -1, S = -1;
    auto jit = std::make_shared<JitCounter>(std::make_shared<JitCuda>());
    ParserX parser({.autoCreateVar = true});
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
    Program f = Compile(parser, flood, *jit);
    const auto height = [&](double q) { return std::pow(q / (Ks * B * std::sqrt((Zm - Zv) / L)), 0.6); };
    for (double q : {1013., 1500., 200.})
    {
        Q = q;
        const auto result = f.EvalFloat();
        Check(result == S && std::abs(H - height(Q)) < 1e-13 && S == H + Zv - (Zb + Hd), "scalar flood outputs");
    }
    Check(jit->GetCreated() == 1 && jit->GetEvaluations() == 3, "flood model must run on CUDA");
    f = parser.Compile("H=H+1\nS=H+1\nH=S*2\nH+S", *jit);
    H = 1;
    Check(f.Eval().GetFloat() == 9 && H == 6 && S == 3, "repeated assignment");
    Check(f.EvalFloat() == 24 && H == 16 && S == 8, "read the updated inputs");
    parser.DefineVar("alias", &H);
    f = parser.Compile("H=3\nalias=alias+1\nS=H+alias\nS>7", *jit);
    Check(f.Eval().GetBool() && H == 4 && S == 8 && jit->GetEvaluations() == 6, "aliased assignment");
    Value v("text");
    parser.DefineVar("v", Variable(&v));
    f = parser.Compile("v=Q\nH=v+1\nv=H>0", *jit);
    Check(f.Eval().GetBool() && v.GetBool() && H == Q + 1 && jit->GetEvaluations() == 7, "typed targets");

    for (bool optimize : {true, false})
    {
        ParserX batch({.autoCreateVar = true, .optimize = optimize});
        Program gpu = Compile(batch, flood);
        const double qs[] = {1013, 1500, 200};
        double h[3], s[3], result[3];
        const std::vector<double> ks(3, Ks), zv(3, Zv), zm(3, Zm), hd(3, Hd), zb(3, Zb), l(3, L), b(3, B);
        gpu.Eval({{"Q", qs}, {"Ks", ks}, {"Zv", zv}, {"Zm", zm}, {"Hd", hd}, {"Zb", zb}, {"L", l}, {"B", b}}, result,
                 {{"S", s}, {"H", h}});
        for (int i = 0; i < 3; ++i)
            Check(std::abs(h[i] - height(qs[i])) < 1e-13 && s[i] == h[i] + Zv - (Zb + Hd) && result[i] == s[i],
                  "batch flood outputs");
        Program seq = Compile(batch, "x=x+1\ny=x>1 ? x*x : -x\nx=y+x\nx-y");
        double x[] = {1, 2, -1};
        seq.Eval({{"x", x}}, result, {{"x", x}, {"y", s}});
        Check(x[0] == 6 && x[1] == 12 && x[2] == 0 && result[0] == 2 && s[1] == 9, "in-place batch outputs");
        seq.Eval({{"x", x}}, result);
        Check(result[0] == 7 && result[2] == 1, "optional batch outputs");
        Reject([&] { seq.Eval({{"x", x}}, result, {{"z", s}}); }, "unknown output");
        Reject([&] { seq.Eval({{"x", x}}, result, {{"x", h}, {"x", s}}); }, "duplicate output");
        Reject([&] { seq.Eval({{"x", x}}, result, {{"x", {}}}); }, "wrong output size");
        seq.Eval({{"x", {}}}, {}, {{"y", {}}});
        Program constants = Compile(batch, "x=3\nx+5\nx*2");
        constants.Eval({}, result, {{"x", x}});
        Check(result[0] == 6 && result[2] == 6 && x[1] == 3, "write-only target requires no input");
    }
}

static void TestBatch()
{
    Program program = [] {
        double x = 3;
        ParserX parser({.messages = messagesGerman()});
        parser.DefineVar("x", &x);
        parser.DefineVar("y", &x);
        Program f = parser.Compile("x - 2*y");
        Check(f.EvalFloat() == -3 && x == 3, "CPU evaluation");
        return Compile(parser, "x - 2*y");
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
        Check(error.GetCode() == ecUNKNOWN_COLUMN && error.GetToken() == "bad" &&
                  error.GetMsg() == "Unbekannte Spalte 'bad'.",
              "translation after parser destruction");
    }
    program.Eval({{"x", a}, {"y", b}}, a);
    Check(a[0] == -5 && a[1] == -6, "in-place results");

    ParserX parser;
    Program f = parser.Compile("1/3+pi");
    Program constant = Compile(parser, "1/3+pi");
    constant.Eval({}, b);
    Check(b[0] == f.EvalFloat() && b[0] == b[1], "constant");

    ParserX automatic({.autoCreateVar = true});
    Program formula = Compile(automatic, "sin(x) + y^2 / sqrt(z)");
    const double x[] = {0, 0}, y[] = {3, 4}, z[] = {4, 16};
    formula.Eval({{"x", x}, {"y", y}, {"z", z}}, b);
    Check(b[0] == 4.5 && b[1] == 4, "automatic variables");
}

/** \brief A column with a single value applies to all points. */
static void TestSingleValues()
{
    ParserX parser({.autoCreateVar = true});
    Program program = Compile(parser, "s=a*x+b\ns-c*y");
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
    Program large = Compile(parser, sum);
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
        std::vector<Program::Input> inputs = {{"x", x}};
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
    Program gpu = Compile(parser, "p=pow(x,x)\nq=y^17\nr=mod(p+0.5,-5)\ns=rem(z,q)\nt=gammaln(z)");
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
            Program fCpu = cpu.Compile(expression);
            Program gpu = Compile(cpu, expression);
            double out[std::size(xs)];
            gpu.Eval({{"a", xs}}, out);
            for (std::size_t i = 0; i < std::size(xs); ++i)
            {
                a = xs[i];
                const double expected = fCpu.EvalFloat();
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
            Program f = parser.Compile(expr);
            Program gpu = Compile(parser, expr);
            std::vector<double> out(xs.size());
            gpu.Eval({{"x", xs}}, out);
            for (std::size_t i = 0; i < xs.size(); ++i)
            {
                x = xs[i];
                const auto &value = f.Eval();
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
        ParserX parser;
        parser.DefineVar("x", &x);
        parser.DefineVar("y", &y);
        std::string sum = "y";
        for (int i = 0; i < 499; ++i)
            sum += "+x";
        Program f = Compile(parser, sum);
        Check(f.EvalFloat() == y + 499, "CUDA sum at the depth limit");
        double out[1];
        f.Eval({{"x", {&x, 1}}, {"y", {&y, 1}}}, out);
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
        ParserX scalar({.maxExpressionLength = aliased.size(), .cse = cse});
        double x = 0, y = 2;
        scalar.DefineVar("x", &x);
        scalar.DefineVar("y", &y);
        scalar.DefineVar("alias", &y);
        Program fScalar = scalar.Compile(aliased, *jit);
        Check(fScalar.EvalFloat() == 5, "long scalar CUDA expression");
        y = 4;
        Check(fScalar.Eval().GetFloat() == 18 && jit->GetCreated() == 1 && jit->GetEvaluations() == 2,
              "long scalar CUDA expression after changing inputs");

        ParserX parser({.autoCreateVar = true, .maxExpressionLength = expression.size(), .cse = cse});
        Program gpu = Compile(parser, expression);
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
