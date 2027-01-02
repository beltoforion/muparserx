# Programs and backends

`Compile` translates a formula into a `Program`. The optional second argument selects a backend, everything else stays the same:

```cpp
double a = 2, x = 0.5;
ParserX p;
p.DefineVar("a", &a);
p.DefineVar("x", &x);

Program f = p.Compile("a*sin(x)");                  // bytecode
Program f = p.Compile("a*sin(x)", JitSljit{});      // machine code
Program f = p.Compile("a*sin(x)", JitCuda{});       // NVIDIA GPU
Program f = p.Compile("a*sin(x)", JitWebGpu{});     // any GPU, calculates internally only with float

double y = f.EvalFloat();                           // one point
f.Eval({{"a", {&a, 1}}, {"x", xs}}, out);           // many points
```

| Backend | Header | Library | Made for |
|---|---|---|---|
| - | | | Everything, also matrices, strings and complex numbers |
| `JitSljit` | `muparserx/jit/JitSljit.h` | `muparserx::sljit` | Real numbers, [machine code](just-in-time-compiler.md) for the CPU |
| `JitWasm` | `muparserx/jit/JitWasm.h` | `muparserx::wasm` | Real numbers in the browser or in Node.js |
| `JitCuda` | `muparserx/jit/JitCuda.h` | `muparserx::cuda` | Many points with real numbers |
| `JitWebGpu` | `muparserx/jit/JitWebGpu.h` | `muparserx::webgpu` | Many points with real numbers, single precision |

- `Compile` reports errors in the formula with a `ParserError`.
- A program does not need its parser any longer. Changes of the parser apply only to new programs. The variables must exist as long as the program.
- A single program must not be used by several threads at the same time. Create one for each thread. With `ParserOptions::seed` programs of one parser share their random numbers.

## One point

`Eval()` returns a value of any type, `EvalFloat()` a `double`. Both read the current values of the variables defined with `DefineVar`. Assignments change them.

CUDA calculates single points too, but this takes about 10 microseconds because of the transfer. With WebGPU single points are always calculated by the bytecode in double precision.

## Many points

Pass one column for each variable and a place for the results:

```cpp
std::vector<double> xs(1000000), out(1000000);
f.Eval({{"a", {&a, 1}}, {"x", xs}}, out);
```

- The columns are `double` and may have any order. A column with a single value applies to all points. This is faster than a column filled with the same number, on a GPU it can be more than twice as fast.
- The variables of the parser are neither read nor changed.
- Only variables that are read before their first assignment are inputs. Assigned variables can be requested as outputs:

```cpp
ParserX p({.autoCreateVar = true});
Program f = p.Compile("H=Q*2; S=H+1", JitCuda{});
double q[] = {2, 3}, h[2], s[2];
f.Eval({{"Q", q}}, s, {{"H", h}});   // h = {4, 6}, s = {5, 7}
```

- The results of all points must be numbers. Boolean values become 0 or 1.
- An output may replace an input of the same size, different outputs must not overlap.
- This works with all backends. Without a GPU the points are calculated one after another in the calling thread.

## Which backend was used?

A formula the backend does not support is calculated by the bytecode instead. The result is correct but slower than expected, so better ask:

```cpp
Program f = p.Compile("gamma(x)", JitWebGpu{});
f.Eval({{"x", xs}}, out);
if (f.GetBackend() != "WebGPU")
    std::cout << "The GPU was not used: " << f.GetFallbackReason() << "\n";
// The GPU was not used: The backend does not support this expression: gamma.
```

`GetBackend()` returns `Bytecode`, `sljit`, `WebAssembly`, `CUDA` or `WebGPU` for the last evaluation. Before the first one it is the requested backend unless it has already declined the formula.

A missing GPU and errors of the driver or its compiler do not select the bytecode. They are reported as `ParserError`, usually by `Compile`.

| Examples | CUDA | WebGPU |
|---|---|---|
| `a*x^2+b`, `sin(x)`, `x>0 ? a : b`, `max(x,y)`, `mod(x,3)`, `erf(x)`, `s=a*x; s*s` | GPU | GPU |
| `gamma(x)`, `gammaln(x)` | GPU | Bytecode |
| `x*1e39`, `x+1e-300`: numbers out of the range of a `float` | GPU | Bytecode |
| More than 60 nested conditions | GPU | Bytecode |
| `x!`, `x&3`, `x\|1`, `x<<2`, `x>>1` | Bytecode | Bytecode |
| `rand()*x`, `randn()+x` | Bytecode | Bytecode |
| Your own callbacks | Bytecode | Bytecode |
| `[1,2,3]*x`, `v[0]+x`, `size(x)` and everything else with matrices or strings | Bytecode | Bytecode |
| Functions like `sqrt(x)` or `sin(x)` if `pckALL_COMPLEX` is selected | Bytecode | Bytecode |
| More than 500 nested levels, except for long sums of products with CUDA | Bytecode | Bytecode |
| `.optimize = false` with a single point | Bytecode | Bytecode |

The just-in-time compilers for the CPU support your own callbacks with `SetRealForm` in addition.

## Differences of the results

- **WebGPU calculates internally only with `float`.** All numbers are rounded to about 7 digits, including those in the formula. This may change the result of comparisons, `mod` and `floor`. Functions are accurate to about 6 digits or better, powers of very large or small results to 5.
- WebGPU does not guarantee correct results for infinity and Nan. Points with such an intermediate result, i.e. `1/0` or `sqrt(-1)`, and those with numbers above 8e37 are calculated by the CPU in double precision. This is correct but slower, `GetBackend()` still returns `WebGPU`. The same applies to `sin`, `cos` and `tan` above 8192 and to inputs like 1e-40. Intermediate results below 1.2e-38 may become zero.
- CUDA calculates with `double`, but its functions may differ from those of the CPU in the last digits. The effect can be large for remainders near a multiple or trigonometric functions with very large arguments: one rounding step in `expm1(40)` changes the argument of `sin(expm1(40)*b)` by 32 when `b=1`. Use a single backend if the results must be identical.

## CUDA

- `JitCuda{}` uses device 0. Pass a device number to select another GPU.
- Compiling a formula takes more than 100 milliseconds, reuse the program.
- The program owns its kernel and reuses its memory on the GPU.

## WebGPU

- Opening the GPU takes a while. Use the same `JitWebGpu` for all formulas.
- Programs of one `JitWebGpu` may be used by several threads, but they wait for each other.
- Without a GPU the system may offer a slow software implementation, see `JitWebGpu::GetAdapterName()`.
- With Emscripten nothing has to be downloaded. Link your program with `-sJSPI`, the browser must support JavaScript Promise Integration. Call the parser from `main` or a function exported as a promise.
