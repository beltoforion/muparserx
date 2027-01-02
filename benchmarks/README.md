# Benchmarks

`Measure.cpp` measures how fast expressions are evaluated. Use it to compare two versions of muparserx.

## Long sums of products

`long_expression_benchmark` takes `formula.txt` from
[the original discussion](https://github.com/openturns/openturns/pull/1158#issuecomment-554914837).
It evaluates one expression containing 2,000 products of 600 factors.

```bash
curl -fL https://github.com/openturns/openturns/files/3857585/formula.zip -o formula.zip
unzip formula.zip formula.txt
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DMUPARSERX_SLJIT=ON -DMUPARSERX_CUDA=ON
cmake --build build --target long_expression_benchmark
./build/long_expression_benchmark formula.txt interpreter off original
for variant in original unique; do
    for mode in real sljit cuda-jit cuda; do
        for cse in on off; do
            ./build/long_expression_benchmark formula.txt "$mode" "$cse" "$variant"
        done
    done
done
./build/long_expression_benchmark formula.txt cuda off original 128
./build/long_expression_benchmark formula.txt cuda off unique 128
```

Omit either optional backend if it is unavailable. Use the default `double` build.
For WebAssembly, run the same benchmark with Emscripten and Node.js.

```bash
emcmake cmake -S . -B build-wasm -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_FLAGS=-fwasm-exceptions
cmake --build build-wasm --target long_expression_benchmark
node build-wasm/long_expression_benchmark.js formula.txt wasm off original
```

- `original` has 2,000 inputs. CSE reduces 600,654 calls of `sin`, `cos` and `exp` to 6,000 per point.
- `unique` gives each call a separate input. This adds 600,654 columns. Plain factors keep their original variables.
- The timed runs vary `x0000`. The original inputs start on a uniform grid in (1, 2), and the additional
  arguments use a grid in (1, 1.1). Each row in a batch receives the same point.
- `off` disables CSE. The general interpreter always runs with all optimizations off.
- `cuda-jit` uses the ordinary `EvalFloat()` and `Eval()` calls. The benchmark verifies one compilation
  and 25 successful GPU evaluations. The `cuda` mode uses the explicit batch API.
- `first_ms` includes `SetExpr`, compilation and the first evaluation. Input registration is excluded.
- Warm times are medians of 11 evaluations in milliseconds per point. CUDA includes input validation,
  packing, transfers and synchronization. The optional last argument is the CUDA batch size.
- The benchmark checks the all-ones result, a grid of distinct inputs and the final result after changing
  `x0000`. It fails if the relative error exceeds `1e-12`. The two CPU JITs must produce usable code
  and emit the expected number of function calls.

### Example measurements

Median milliseconds per point after compilation, using `EvalFloat()` for single-point JIT calls.
Release build on a 3700X and a 4060 Ti with 16 GB. The native compiler was Clang 18.1.3.
WebAssembly ran under Node.js 22.12.0. The first call took 3.3 to 6.5 seconds across these runs.

| Backend | Original, CSE on | Original, off | Unique, CSE on | Unique, off |
|---|---:|---:|---:|---:|
| Interpreter | — | 82.77 | — | 111.19 |
| Real | 0.896 | 8.92 | 7.88 | 7.81 |
| Native JIT | 2.21 | 12.95 | 12.07 | 11.34 |
| WebAssembly JIT | 2.90 | 17.14 | 17.11 | 16.87 |
| CUDA JIT, one point | 0.107 | 0.310 | 1.10 | 1.13 |
| CUDA batch, one point | 0.123 | 0.327 | 6.84 | 6.88 |
| CUDA, 128 points | 0.053 | 0.278 | 1.50 | 1.45 |

Compare CSE on and off within each variant. The CUDA JIT binds input addresses once.
The explicit batch API validates the input columns on each call.
With unique arguments, both CPU JITs emitted
600,654 calls in both modes. The CUDA input grew from 16,000 to 4,821,232 bytes per point.

## Running

The expressions are the files `bench_expr*.txt` of the
[Math Parser Benchmark Project](https://github.com/ArashPartow/math-parser-benchmark-project).

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
g++ -std=c++20 -O3 -DNDEBUG -Iinclude benchmarks/Measure.cpp build/libmuparserx.a -o measure
./measure bench_expr_complete.txt 1024 float
```

The second argument is the number of evaluations of each expression, it must be even. The third one is the mode:

| Mode | Call | Variables |
|---|---|---|
| `float` | `EvalFloat()` | `double` |
| `eval` | `Eval()` | `double` |
| `value` | `Eval()` | `Value` |

Each line of the output belongs to an expression:

- Time of all evaluations in ns
- Time for `SetExpr` and the first evaluation in ns
- Bits of two results and of the sum of all results, they must be the same for both versions

For reliable results:

- Build both versions with the same compiler and the same flags
- Run them alternately, at least five times, and use the median for each expression
- Use more than one compiler. Differences of a few percent can be caused by the alignment of the code.
- The variables are swapped after each evaluation. In the mode `value` this is a large part of the time.

## Results

Beta 3 and `91d032b`, mean time of an evaluation, Ryzen 7 3700X, Linux, without just-in-time compiler:

| File | Mode | GCC 13.3 | Clang 18.1 |
|---|---|---:|---:|
| `complete` | `float` | 20.5 → 17.8 ns | 20.8 → 17.1 ns |
| `complete` | `eval` | 24.6 → 22.0 ns | 25.8 → 23.5 ns |
| `complete` | `value` | 63.4 → 47.3 ns | 68.7 → 51.3 ns |
| `random_with_functions` | `float` | 126.6 → 124.1 ns | 133.2 → 130.3 ns |
| `random_with_functions` | `eval` | 133.0 → 130.2 ns | 135.4 → 131.1 ns |
| `random_with_functions` | `value` | 184.4 → 163.4 ns | 189.4 → 167.2 ns |
| `random_without_functions` | `float` | 15.7 → 13.6 ns | 16.9 → 13.0 ns |
| `random_without_functions` | `eval` | 20.0 → 18.7 ns | 22.3 → 20.6 ns |
| `random_without_functions` | `value` | 63.0 → 47.2 ns | 67.3 → 50.3 ns |

## Rejected optimizations

- **Formulas with five operands** instead of four: `complete` is about 4 % faster, but `RealProgram.cpp` takes almost
  four times as long to compile and its object file is more than six times as large.
- **Merging an instruction with the preceding one:** 12 to 38 % fewer instructions, but typical expressions are
  3 to 6 % slower. Only expressions with many functions are faster, by 7 %.
