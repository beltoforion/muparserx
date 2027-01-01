# Benchmarks

`Measure.cpp` measures how fast expressions are evaluated. Use it to compare two versions of muparserx.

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
