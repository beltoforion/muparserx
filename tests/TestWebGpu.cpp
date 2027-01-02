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
#include "muparserx/jit/JitWebGpu.h"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <thread>
#include <vector>

using namespace mup;

static void Check(bool success, const std::string &message)
{
    if (!success)
        throw std::runtime_error(message);
}

template <class F> static void Reject(EErrorCodes code, F test, const std::string &message)
{
    try
    {
        test();
    }
    catch (const ParserError &error)
    {
        Check(error.GetCode() == code && !error.GetMsg().empty(), "wrong error for " + message + ": " + error.GetMsg());
        return;
    }
    throw std::runtime_error("Expected rejection of " + message);
}

static std::string ToString(double value)
{
    std::ostringstream stream;
    stream.precision(9);
    stream << value;
    return stream.str();
}

/** \brief Compare with the CPU.
      \param tolerance Relative to the expected result or to SCALE if this is larger. Subnormal numbers may become zero.
  */
static void Compare(float actual, double expected, double tolerance, double scale, const std::string &message)
{
    const float rounded = static_cast<float>(expected);
    const bool equal = actual == rounded || (std::isnan(actual) && std::isnan(rounded)) ||
                       std::abs(actual - expected) <= tolerance * std::max(scale, std::abs(expected)) + 1.2e-38;
    Check(equal, message + " expected " + ToString(rounded) + " got " + ToString(actual));
}

// This does not need a GPU, unsupported expressions are rejected before
static void TestUnsupported()
{
    double x = 2;
    const JitWebGpu gpu;
    ParserX parser({.maxExpressionLength = 100000});
    parser.DefineVar("x", &x);

    std::string deep = "x", nested = "x";
    for (int i = 0; i < 600; ++i)
        deep += "*sin(x)";
    for (int i = 0; i < 61; ++i)
        nested = "(x>" + std::to_string(i) + " ? " + nested + " : 1)";

    // The last ones contain numbers out of the range of a float
    for (const std::string &expr : {std::string("rand()+x"), std::string("[x,2]"), std::string("\"test\""),
                                    std::string("gamma(x)"), std::string("gammaln(x)"), deep, nested,
                                    std::string("x*1e300"), std::string("x+1e-300"), std::string("x+1/0")})
    {
        parser.SetExpr(expr);
        Reject(ecGPU_UNSUPPORTED, [&] { parser.CompileBatch(gpu); }, expr);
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
    Reject(ecGPU_UNSUPPORTED, [&] { parser.CompileBatch(gpu); }, "custom sin");

    ParserX complex(pckALL_COMPLEX);
    complex.DefineVar("x", &x);
    complex.SetExpr("sqrt(x)");
    Reject(ecGPU_UNSUPPORTED, [&] { complex.CompileBatch(gpu); }, "complex sqrt");

    ParserX translated({.messages = messagesGerman()});
    translated.SetExpr("rand()");
    try
    {
        translated.CompileBatch(gpu);
        Check(false, "unsupported function");
    }
    catch (const ParserError &error)
    {
        Check(error.GetExpr() == "rand()" && error.GetMsg().starts_with("Dieser Ausdruck"), "translated error");
    }
}

static void TestBatch(const JitWebGpu &gpu)
{
    auto program = [&] {
        double x = 3;
        ParserX parser({.messages = messagesGerman()});
        parser.DefineVar("x", &x);
        parser.DefineVar("y", &x);
        parser.SetExpr("x - 2*y");
        auto program = parser.CompileBatch(gpu);
        Check(parser.EvalFloat() == -3 && x == 3, "scalar evaluator after compilation");
        parser.SetExpr("0");
        return program;
    }();

    // The last but one is split into several parts
    for (int n : {0, 1, 255, 256, 257, 1024, 9000001, 5})
    {
        std::vector<float> xs(n), ys(n), out(n);
        for (int i = 0; i < n; ++i)
        {
            xs[i] = static_cast<float>(i);
            ys[i] = static_cast<float>(i % 1000 - 3);
        }
        program.Eval({{"y", ys}, {"x", xs}}, out);
        for (int i = 0; i < n; ++i)
            Check(out[i] == xs[i] - 2 * ys[i], "wrong batch result");

        // The output replaces an input, the CPU calculates some of the points
        for (int i = 0; i < n; i += 100000)
            ys[i] = std::numeric_limits<float>::infinity();
        program.Eval({{"y", ys}, {"x", xs}}, ys);
        for (int i = 0; i < n; ++i)
            Check(ys[i] == (i % 100000 ? out[i] : -std::numeric_limits<float>::infinity()), "wrong in-place result");
    }

    std::vector<float> a = {1, 2}, b = {3, 4};
    Reject(ecGPU_COLUMN_COUNT, [&] { program.Eval({{"x", a}}, b); }, "missing column");
    Reject(ecGPU_DUPLICATE_COLUMN, [&] { program.Eval({{"x", a}, {"x", a}}, b); }, "duplicate column");
    Reject(ecGPU_COLUMN_SIZE, [&] { program.Eval({{"x", a}, {"y", {}}}, b); }, "short column");
    try
    {
        program.Eval({{"x", a}, {"bad", b}}, b);
        Check(false, "unknown column");
    }
    catch (const ParserError &error)
    {
        Check(error.GetCode() == ecGPU_UNKNOWN_COLUMN && error.GetMsg() == "Unbekannte Spalte 'bad'.",
              "translation after parser destruction");
    }
    const auto moved = std::move(program);
    Reject(ecGPU_EMPTY, [&] { program.Eval({{"x", a}, {"y", b}}, b); }, "moved program");

    ParserX parser;
    parser.SetExpr("1/3+pi");
    parser.CompileBatch(gpu).Eval({}, b);
    Check(b[0] == static_cast<float>(parser.EvalFloat()) && b[0] == b[1], "constant");

    ParserX automatic({.autoCreateVar = true});
    automatic.SetExpr("sin(x) + y^2 / sqrt(z)");
    auto formula = automatic.CompileBatch(gpu);
    Check(automatic.GetVar().empty(), "batch compilation created scalar variables");
    const float x[] = {0, 0}, y[] = {3, 4}, z[] = {4, 16};
    formula.Eval({{"x", x}, {"y", y}, {"z", z}}, b);
    Check(b[0] == 4.5 && b[1] == 4, "automatic variables");
}

/** \brief A column with a single value applies to all points. */
static void TestSingleValues(const JitWebGpu &gpu)
{
    constexpr float inf = std::numeric_limits<float>::infinity();
    ParserX parser({.autoCreateVar = true});
    parser.SetExpr("s=a*x+b\ns-c*y");
    auto program = parser.CompileBatch(gpu);
    const float a = 2, c = 3;

    // The last but one is split into several parts
    for (int n : {0, 1, 2, 257, 9000001, 5})
    {
        std::vector<float> x(n), y(n), out(n), s(n);
        for (int i = 0; i < n; ++i)
        {
            x[i] = static_cast<float>(i % 1000);
            y[i] = static_cast<float>(i % 77);
        }
        // The CPU calculates some or all of the points
        for (int i = 0; i < n; i += 100000)
            x[i] = inf;
        for (float b : {5.f, inf})
        {
            program.Eval({{"a", {&a, 1}}, {"b", {&b, 1}}, {"c", {&c, 1}}, {"x", x}, {"y", y}}, out, {{"s", s}});
            for (int i = 0; i < n; ++i)
                Check(s[i] == a * x[i] + b && out[i] == s[i] - c * y[i], "single values");
        }
        // The other way round, columns and single values may change with each call
        const std::vector<float> as(n, 4), bs(n, 1), cs(n, 1);
        const float one = 1;
        program.Eval({{"a", as}, {"b", bs}, {"c", cs}, {"x", {&one, 1}}, {"y", y}}, out);
        for (int i = 0; i < n; ++i)
            Check(out[i] == 5 - y[i], "other single values");
        program.Eval({{"a", {&a, 1}}, {"b", {&one, 1}}, {"c", {&c, 1}}, {"x", {&one, 1}}, {"y", {&one, 1}}}, out);
        for (int i = 0; i < n; ++i)
            Check(out[i] == 0, "only single values");
    }

    std::vector<float> x(4), out(4), two(2), single(1);
    const auto eval = [&](std::span<const float> y, std::span<float> s) {
        program.Eval({{"a", x}, {"b", x}, {"c", x}, {"x", x}, {"y", y}}, out, {{"s", s}});
    };
    Reject(ecGPU_COLUMN_SIZE, [&] { eval(two, x); }, "two values for four points");
    Reject(ecGPU_COLUMN_SIZE, [&] { eval(x, single); }, "one value for an output");

    // The first call needs the largest inputs and the second one the largest results, together they exceed the limit
    parser.SetExpr("s=a+b+c+d+f+g+h+k+x\ns");
    auto large = parser.CompileBatch(gpu);
    const std::vector<float> column(4500000, 2);
    std::vector<float> result(column.size());
    for (std::size_t size : {column.size(), std::size_t(1), column.size()})
    {
        const std::span<const float> v(column.data(), size);
        large.Eval({{"a", v}, {"b", v}, {"c", v}, {"d", v}, {"f", v}, {"g", v}, {"h", v}, {"k", v}, {"x", column}},
                   result);
        Check(std::ranges::all_of(result, [](float value) { return value == 18; }), "changing sizes");
    }
}

static void TestStatements(const JitWebGpu &gpu)
{
    for (bool optimize : {true, false})
    {
        ParserX parser({.autoCreateVar = true, .optimize = optimize});
        parser.SetExpr("slope=(Zm-Zv)/L\nscale=Ks*B*sqrt(slope)\nH=(Q/scale)^(3/5)\nlevel=H+Zv\nS=level-(Zb+Hd)");
        auto flood = parser.CompileBatch(gpu);
        const std::vector<float> q = {1013, 1500, 200}, ks(3, 30), zv(3, 50), zm(3, 55), hd(3, 8), zb(3, 55.5),
                                 l(3, 5000), width(3, 300);
        float h[3], s[3], result[3];
        flood.Eval({{"Q", q}, {"Ks", ks}, {"Zv", zv}, {"Zm", zm}, {"Hd", hd}, {"Zb", zb}, {"L", l}, {"B", width}},
                   result, {{"S", s}, {"H", h}});
        for (int i = 0; i < 3; ++i)
        {
            const double expected = std::pow(q[i] / (30. * 300 * std::sqrt(5. / 5000)), 0.6);
            Compare(h[i], expected, 1e-6, 0, "flood");
            Compare(s[i], expected + 50 - 63.5, 1e-6, 50, "flood");
            Check(result[i] == s[i], "last statement");
        }

        // The last point is calculated by the CPU
        parser.SetExpr("x=x+1\ny=x>1 ? x*x : -x\nx=y+x\nx-y");
        auto program = parser.CompileBatch(gpu);
        float x[] = {1, 2, -1, -std::numeric_limits<float>::infinity()}, y[4], out[4];
        program.Eval({{"x", x}}, out, {{"x", x}, {"y", y}});
        Check(x[0] == 6 && x[1] == 12 && x[2] == 0 && out[0] == 2 && y[1] == 9, "in-place outputs");
        Check(std::isnan(x[3]) && std::isnan(out[3]) && y[3] == std::numeric_limits<float>::infinity(),
              "outputs of the CPU");
        program.Eval({{"x", x}}, out);
        Check(out[0] == 7 && out[2] == 1, "optional outputs");
        Reject(ecGPU_UNKNOWN_COLUMN, [&] { program.Eval({{"x", x}}, out, {{"z", y}}); }, "unknown output");
        Reject(ecGPU_DUPLICATE_COLUMN, [&] { program.Eval({{"x", x}}, out, {{"x", y}, {"x", x}}); }, "same output");
        Reject(ecGPU_COLUMN_SIZE, [&] { program.Eval({{"x", x}}, out, {{"x", {}}}); }, "wrong output size");

        // All points are calculated by the CPU, an assignment changes the type of x
        parser.SetExpr("y=1/x\nz=y+1\nx=z>y\ny");
        parser.CompileBatch(gpu).Eval({{"x", std::vector<float>(4)}}, out, {{"x", x}});
        Check(out[3] == std::numeric_limits<float>::infinity() && x[3] == 0, "boolean output of the CPU");

        parser.SetExpr("x=3\nx+5\nb=x>2");
        parser.CompileBatch(gpu).Eval({}, out, {{"b", y}, {"x", x}});
        Check(out[0] == 1 && y[3] == 1 && x[1] == 3, "write-only targets require no input");
    }
}

static void TestNesting(const JitWebGpu &gpu)
{
    // More than 60 levels are not supported, see TestUnsupported
    std::string nested = "x";
    for (int i = 0; i < 59; ++i)
        nested = "(x>" + std::to_string(i) + " ? " + nested + " : 1)";
    ParserX parser({.autoCreateVar = true});
    parser.SetExpr(nested);
    const float x[] = {200, 50};
    float out[2];
    parser.CompileBatch(gpu).Eval({{"x", x}}, out);
    Check(out[0] == 200 && out[1] == 1, "nested conditions");
}

static void TestManyVariables(const JitWebGpu &gpu)
{
    // More columns than storage buffers, 8 are guaranteed
    constexpr int count = 1000, rows = 20000;
    std::string expression;
    for (int i = 0; i < count; ++i)
        expression += (i % 50 ? "+" : i ? ")+(" : "(") + ("v" + std::to_string(i));
    ParserX parser({.autoCreateVar = true, .maxExpressionLength = expression.size() + 1});
    parser.SetExpr(expression + ")");
    auto program = parser.CompileBatch(gpu);

    std::vector<std::string> names(count);
    std::vector<float> values(count + rows), out(rows);
    for (std::size_t i = 0; i < values.size(); ++i)
        values[i] = static_cast<float>(i % 7);
    std::vector<WebGpuProgram::Input> inputs;
    for (int i = 0; i < count; ++i)
    {
        names[i] = "v" + std::to_string(i);
        inputs.push_back({names[i], {values.data() + i, rows}});
    }
    for (std::size_t n : {std::size_t(3), out.size()})
    {
        for (auto &input : inputs)
            input.values = input.values.first(n);
        if (n > 3)
            for (int i = 0; i < count; ++i)
                inputs[i].values = {values.data() + i, n};
        program.Eval(inputs, {out.data(), n});
        for (std::size_t i = 0; i < n; ++i)
        {
            float expected = 0;
            for (int j = 0; j < count; ++j)
                expected += values[i + j];
            Check(out[i] == expected, "many variables");
        }
    }
}

static void TestMath(const JitWebGpu &gpu)
{
    const float inf = std::numeric_limits<float>::infinity();
    std::vector<float> xs = {-inf, -3e38f, -1e20f, -8193, -100, -88,  -2.5f,  -1,    -1e-10f, -1e-40f, -0.0f,
                             0,    1e-40f, 1e-30f, 1e-5f, 0.3f, 0.5f, 0.999f, 1,     1.001f,  1.5f,    2,
                             3,    8,      10,     88,    89,   1000, 1e10f,  1e20f, 3e38f,   inf,     std::nanf("")};
    for (int i = 0; i < 20000; ++i)
        xs.push_back(static_cast<float>(i - 10000) * 0.0011f);

    struct Case
    {
        const char *expr;
        double tolerance;
        double scale = 0;
    };
    const Case cases[] = {{"x", 0},
                          {"-x", 0},
                          {"1/x", 2e-7},
                          {"x*x*x", 2e-7},
                          {"2*x+x/3", 3e-7},
                          {"sin(x)", 3e-7},
                          {"cos(x)", 3e-7},
                          {"tan(x)", 6e-7},
                          {"asin(x)", 4e-7},
                          {"acos(x)", 4e-7},
                          {"atan(x)", 3e-7},
                          {"sinh(x)", 5e-7},
                          {"cosh(x)", 5e-7},
                          {"tanh(x)", 4e-7},
                          {"asinh(x)", 5e-7},
                          {"acosh(x)", 7e-7},
                          {"atanh(x)", 5e-7},
                          {"log(x)", 3e-7},
                          {"log2(x)", 4e-7},
                          {"log10(x)", 4e-7},
                          {"log1p(x)", 4e-7},
                          {"exp(x)", 4e-7},
                          {"expm1(x)", 6e-7},
                          {"sqrt(x)", 3e-7},
                          {"cbrt(x)", 3e-7},
                          {"abs(x)", 0},
                          {"erf(x)", 4e-7},
                          {"erfc(x)", 2e-6},
                          {"hypot(x,3)", 4e-7},
                          {"atan2(x,2)", 4e-7},
                          {"atan2(2,x)", 4e-7},
                          {"atan2(x,-x)", 4e-7},
                          {"pow(x,7)", 1e-6},
                          {"x^-3", 1e-6},
                          {"x^0", 0},
                          {"x^0.7", 2e-6},
                          {"2^x", 1e-5},
                          {"abs(x)^x", 1e-5},
                          {"floor(x)+ceil(x)+round(x)+fix(x)+sign(x)", 3e-7},
                          {"rem(x,3)", 0},
                          {"mod(x,-3)", 1e-6, 3},
                          {"mod(x,0)", 0},
                          {"rem(1000000,x)", 0},
                          {"min(x,0)", 0},
                          {"max(x,2,3)", 0},
                          {"x^4-x*3+pi", 1e-6, 10},
                          {"x > 0 ? sqrt(x) : -x", 3e-7},
                          {"x != 0 && 1/x > 0", 0},
                          {"~(x < 1) || x == -1", 0},
                          {"isnan(x) || isinf(x)", 0},
                          {"isinf(x*x) ? 1 : 0", 0},
                          {"(x > 0 && x < 2 ? sqrt(x) : (x == 0 ? 1 : -x))^2", 5e-7},
                          {"sqrt(x)-sqrt(x)", 0},
                          {"x*1e30*1e30/1e30/1e30", 5e-7}};

    for (bool optimize : {true, false})
    {
        double x = 0;
        ParserX parser({.optimize = optimize});
        parser.DefineVar("x", &x);
        for (const Case &test : cases)
        {
            parser.SetExpr(test.expr);
            auto program = parser.CompileBatch(gpu);
            std::vector<float> out(xs.size());
            program.Eval({{"x", xs}}, out);
            for (std::size_t i = 0; i < xs.size(); ++i)
            {
                x = xs[i];
                const IValue &value = parser.Eval();
                Compare(out[i], value.GetType() == 'b' ? value.GetBool() : value.GetFloat(), test.tolerance, test.scale,
                        std::string(test.expr) + " at " + ToString(x));
            }
        }
    }
}

#ifndef __EMSCRIPTEN__
static void TestThreads(const JitWebGpu &gpu)
{
    // The programs share the GPU
    std::vector<std::thread> threads;
    std::vector<std::string> errors(4);
    for (int t = 0; t < 4; ++t)
    {
        threads.emplace_back([&, t] {
            try
            {
                for (int i = 0; i < 20; ++i)
                {
                    ParserX parser({.autoCreateVar = true});
                    parser.SetExpr("x+" + std::to_string(t));
                    auto program = parser.CompileBatch(gpu);
                    std::vector<float> x(1000, static_cast<float>(i)), out(1000);
                    program.Eval({{"x", x}}, out);
                    Check(out.front() == i + t && out.back() == i + t, "result of a thread");
                }
            }
            catch (const ParserError &error)
            {
                errors[t] = error.GetMsg();
            }
            catch (const std::exception &error)
            {
                errors[t] = error.what();
            }
        });
    }
    for (auto &thread : threads)
        thread.join();
    for (const auto &error : errors)
        Check(error.empty(), error);
}
#endif

int main()
{
    try
    {
        TestUnsupported();
        const JitWebGpu gpu;
        try
        {
            std::cout << "Adapter: " << gpu.GetAdapterName() << std::endl;
        }
        catch (const ParserError &error)
        {
            std::cout << "No GPU available: " << error.GetMsg() << "\n";
            return 77;
        }
        TestBatch(gpu);
        TestSingleValues(gpu);
        TestStatements(gpu);
        TestNesting(gpu);
        TestManyVariables(gpu);
        TestMath(gpu);
#ifndef __EMSCRIPTEN__
        TestThreads(gpu);
#endif
        std::cout << "WebGPU tests passed" << std::endl;
        return 0;
    }
    catch (const ParserError &error)
    {
        std::cerr << error.GetMsg() << " " << error.GetExpr() << std::endl;
    }
    catch (const std::exception &error)
    {
        std::cerr << error.what() << std::endl;
    }
    return 1;
}
