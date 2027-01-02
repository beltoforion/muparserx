// Benchmark the full expression from OpenTURNS PR 1158. See README.md for the input file.
#include "muparserx/Parser.h"
#include "../tests/JitPlayback.h"
#ifdef MUP_BENCH_SLJIT
#include "muparserx/jit/JitSljit.h"
#endif
#ifdef MUP_BENCH_CUDA
#include "muparserx/jit/JitCuda.h"
#endif
#ifdef __EMSCRIPTEN__
#include "muparserx/jit/JitWasm.h"
#endif

#include <algorithm>
#include <chrono>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

using namespace mup;
using Clock = std::chrono::steady_clock;

static double Milliseconds(Clock::time_point start)
{
    return std::chrono::duration<double, std::milli>(Clock::now() - start).count();
}

static std::string Argument(std::size_t i) { return "u" + std::to_string(1000000 + i); }

// Give each occurrence of sin, cos or exp its own independent input. Keep all
// plain factors, operations and their order unchanged.
static std::string UniqueArguments(const std::string &expr)
{
    std::string result;
    std::size_t n = 0, pos = 0;
    for (auto k = expr.find('('); k != std::string::npos; k = expr.find('(', pos))
    {
        result.append(expr, pos, k + 1 - pos);
        result += Argument(n++);
        pos = k + 6; // skip xNNNN
    }
    if (n != 600654)
        throw std::runtime_error("Expected the benchmark expression with 600654 function calls");
    result.append(expr, pos);
    return result;
}

static void Check(double value, double expected)
{
    if (!std::isfinite(value) || std::abs(value / expected - 1) > 1e-12)
    {
        std::cerr << std::setprecision(17) << "Expected " << expected << ", got " << value << '\n';
        throw std::runtime_error("Incorrect result");
    }
}

int main(int argc, char **argv)
try
{
    if (argc < 5 || argc > 6)
        throw std::runtime_error(
            "Usage: long_expression_benchmark formula.txt interpreter|real|sljit|wasm|cuda|cuda-jit on|off "
            "original|unique [rows]");
    const std::string mode = argv[2], cse = argv[3], variant = argv[4];
    const bool unique = variant == "unique";
    const std::size_t rows = argc == 6 ? std::stoul(argv[5]) : 1;
    if ((cse != "on" && cse != "off") || (!unique && variant != "original") || rows == 0 ||
        (mode != "cuda" && rows != 1) || (mode == "interpreter" && cse == "on"))
        throw std::runtime_error("Invalid benchmark options");

    std::shared_ptr<JitCounter> jit;
    bool supported = mode == "interpreter" || mode == "real";
#ifdef MUP_BENCH_SLJIT
    if (mode == "sljit")
        jit = std::make_shared<JitCounter>(std::make_shared<JitSljit>());
#endif
#ifdef __EMSCRIPTEN__
    if (mode == "wasm")
        jit = std::make_shared<JitCounter>(std::make_shared<JitWasm>());
#endif
#ifdef MUP_BENCH_CUDA
    supported = supported || mode == "cuda";
    if (mode == "cuda-jit")
        jit = std::make_shared<JitCounter>(std::make_shared<JitCuda>());
#endif
    if (!supported && !jit)
        throw std::runtime_error("Backend unavailable");

    std::ifstream input(argv[1]);
    std::string expr;
    if (!std::getline(input, expr) || expr.size() != 10203269)
        throw std::runtime_error("Expected formula.txt from OpenTURNS PR 1158");
    if (unique)
        expr = UniqueArguments(expr);

    ParserX parser(
        {.optimize = mode != "interpreter", .jit = jit, .maxExpressionLength = expr.size(), .cse = cse == "on"});
    const std::size_t extra = unique ? 600654 : 0;
    std::vector<std::string> names(extra + 2000);
    if (rows > std::vector<double>().max_size() / names.size())
        throw std::length_error("Too many rows");
    std::vector<double> data(names.size() * rows, 1.0), out(rows);
    for (std::size_t i = 0; i < names.size(); ++i)
    {
        names[i] = i < extra ? Argument(i) : "x" + std::to_string(10000 + i - extra).substr(1);
        parser.DefineVar(names[i], &data[i * rows]);
    }
    std::cout << mode << " cse=" << cse << " " << variant << " inputs=" << names.size() << " rows=" << rows
              << std::flush;
    const auto start = Clock::now();
    parser.SetExpr(expr);
#ifdef MUP_BENCH_CUDA
    std::vector<CudaProgram::Input> inputs;
    std::optional<CudaProgram> gpu;
    if (mode == "cuda")
    {
        for (std::size_t i = 0; i < names.size(); ++i)
            inputs.push_back({names[i], {&data[i * rows], rows}});
        gpu.emplace(parser.CompileBatch(JitCuda()));
    }
#endif
    const auto evaluate = [&](bool useEval) {
#ifdef MUP_BENCH_CUDA
        if (gpu)
        {
            gpu->Eval(inputs, out);
            return;
        }
#endif
        out[0] = useEval ? parser.Eval().GetFloat() : parser.EvalFloat();
    };
    evaluate(false);
    std::cout << " first_ms=" << Milliseconds(start);
    if (jit && !jit->GetAlive())
        throw std::runtime_error("JIT fell back to the interpreter");
    if (mode == "cuda-jit")
    {
        if (jit->GetEvaluations() != 1)
            throw std::runtime_error("CUDA program was not executed");
    }
    else if (jit)
    {
        std::cout << " functions=" << jit->GetAlive() << " calls=" << jit->GetCalls();
        if (jit->GetCalls() != (unique || cse == "off" ? 600654 : 6000))
            throw std::runtime_error("Unexpected number of generated function calls");
    }
    for (double v : out)
        Check(v, 2.3499406473263243e27);

    for (std::size_t i = 0; i < names.size(); ++i)
    {
        const double x = i < extra ? 1 + (i + 0.5) / extra * 0.1 : 1 + (i - extra + 0.5) / 2000;
        std::fill_n(&data[i * rows], rows, x);
    }
    const double expected = unique ? 7.181854429835924e79 : 9.3695937234195733e72;
    for (bool useEval : {false, true})
    {
        evaluate(useEval);
        for (double v : out)
            Check(v, expected);
        std::vector<double> times;
        for (int k = 0; k < 11; ++k)
        {
            std::fill_n(&data[extra * rows], rows, 1.1 + k * 0.05);
            const auto t = Clock::now();
            evaluate(useEval);
            times.push_back(Milliseconds(t) / rows);
        }
        for (double v : out)
            Check(v, unique ? 7.251396545780748e79 : 9.6425769575209595e72);
        std::sort(times.begin(), times.end());
        std::cout << (mode == "cuda" ? " batch" : useEval ? " Eval" : " EvalFloat") << "_ms_per_point=" << times[5];
        std::fill_n(&data[extra * rows], rows, 1 + 0.5 / 2000);
        if (mode == "cuda")
            break;
    }
    if (mode == "cuda-jit")
    {
        std::cout << " compiled=" << jit->GetCreated() << " gpu_evaluations=" << jit->GetEvaluations();
        if (jit->GetCreated() != 1 || jit->GetEvaluations() != 25)
            throw std::runtime_error("Expected one cached CUDA program for all 25 scalar evaluations");
    }
    std::cout << std::endl;
}
catch (const ParserError &error)
{
    std::cerr << error.GetMsg().substr(0, 200) << '\n';
    return 1;
}
catch (const std::exception &error)
{
    std::cerr << error.what() << '\n';
    return 1;
}
