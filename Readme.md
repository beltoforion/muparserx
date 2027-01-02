![muparserx - A C++ library that evaluates mathematical expressions at runtime](doc/muparserx5.jpg)

[![Build](https://github.com/beltoforion/muparserx/actions/workflows/basic.yml/badge.svg)](https://github.com/beltoforion/muparserx/actions/workflows/basic.yml)
[![GitHub issues](https://img.shields.io/github/issues/beltoforion/muparserx.svg?maxAge=360)](https://github.com/beltoforion/muparserx/issues)
[![Packaging status](https://repology.org/badge/tiny-repos/muparserx.svg)](https://repology.org/project/muparserx/versions)

muparserx 5
===========

muparserx is a C++20 library for evaluating mathematical expressions with real and complex numbers, matrices, strings and boolean values. It is faster than the original muparser out of the box, but if that is not enough, you can turbocharge expression evaluation with a [just-in-time compiler](doc/just-in-time-compiler.md) and a backend for CUDA. It is one of the fastest and most versatile math expression parsers around.

The matrix syntax follows MATLAB.

| Expression | Result | |
|---|---|---|
| `[1 2;3 4] * [5;6]` | `[17; 39]` | Matrices |
| `[2 1;1 3] \ [3;5]` | `[0.8; 1.4]` | Linear systems |
| `sum((1:100).^2)` | `338350` | Ranges and element-wise operators |
| `[w,k] = max([3 9 4])` | `w=9`, `k=1` | Multiple return values |
| `format("%d: %.2f", 1, 2.5)` | `1: 2.50` | Formatted text |

**Version 5 is in development.** Is something missing, or does an expression no longer work? Please [open an issue](https://github.com/beltoforion/muparserx/issues), the syntax can still be changed before the release.

## Getting started

```cpp
#include <muparserx/Parser.h>
#include <iostream>

int main()
{
    mup::Value x = 2.0;
    mup::ParserX parser;
    parser.DefineVar("x", mup::Variable(&x));
    mup::Program f = parser.Compile("sin(x)^2 + [1 2 3][0]");
    std::cout << f.Eval() << "\n";
}
```

`Compile` reports errors in the formula. A program reads the current values of the variables each time it is evaluated, one parser can create as many programs as needed. [Programs and backends](doc/programs-and-backends.md) explains how to calculate many points with one call and how to use machine code or a GPU.

Complex numbers are turned off by default, `mup::ParserX parser(mup::pckALL_COMPLEX);` turns them on. All settings are listed in [Settings of the parser](doc/settings.md).

Add the library to your CMake project:

```cmake
include(FetchContent)
FetchContent_Declare(muparserx
    GIT_REPOSITORY https://github.com/beltoforion/muparserx.git
    GIT_TAG main)
FetchContent_MakeAvailable(muparserx)

target_link_libraries(myapp PRIVATE muparserx::muparserx)
```

Build the library, the example and the tests:

```
cmake -B build
cmake --build build --config Release
ctest --test-dir build -C Release
```

`cmake --install build` installs the library. Other projects find it with `find_package(muparserx CONFIG REQUIRED)`.

The option `-DMUPARSERX_LONG_DOUBLE=ON` selects `long double` instead of `double`. This is more precise on x86 with GCC or Clang, but basic arithmetic takes about twice as long and functions like `sin` more than ten times as long. Variables must be of type `mup::float_type` then. The library and its package are named `muparserxl`: `find_package(muparserxl CONFIG REQUIRED)` provides the target `muparserxl::muparserxl`. Both variants can be installed at the same time.

### Packaging for Linux distributions

```
cmake -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_SHARED_LIBS=ON -DBUILD_EXAMPLES=OFF -DCMAKE_INSTALL_PREFIX=/usr
cmake --build build
ctest --test-dir build
DESTDIR=package cmake --install build --component runtime
```

| Component | Content |
|---|---|
| `runtime` | `libmuparserx.so.5.0` |
| `dev` | Headers, files for CMake and pkg-config |
| `sljit` | Just-in-time compiler: `libmuparserx_sljit.so` with its header and the license of sljit |
| `cuda` | `libmuparserx_cuda.so` with its header, only with `-DMUPARSERX_CUDA=ON` |
| `webgpu` | `libmuparserx_webgpu.so` with its header, only with `-DMUPARSERX_WEBGPU=ON` |

- There are no dependencies apart from the C++ standard library. Nothing is downloaded during the build.
- Releases with the same major and minor version are binary compatible, the SONAME is `libmuparserx.so.5.0`.
- `cuda` and `webgpu` use internals of the parser. They must have exactly the same version as `runtime`.
- [sljit](https://github.com/zherczeg/sljit) is included in `third_party/sljit` and compiled into `libmuparserx_sljit.so`.

## Speed

Version 5 translates expressions with real numbers into precompiled formulas. In a benchmark with 150 formulas from physics, engineering, finance and statistics it is about 22 times as fast as version 4 and 2.4 times as fast as [muparser](https://github.com/beltoforion/muparser):

![Evaluations per second of muparserx 5 with and without just-in-time compiler, on CUDA and WebGPU, muparser and muparserx 4 for formulas of different lengths](doc/benchmark.png)

Each point is one formula, the lines show the trend.

| Million evaluations per second (median) | 1 - 50 characters | 51 - 100 | 101 - 150 |
|---|---|---|---|
| **muparserx 5, `Eval()`** | **62.4** | **38.1** | **28.1** |
| muparserx 5, `EvalFloat()` | 94.7 | 46.4 | 33.7 |
| muparserx 5, `EvalFloat()` with just-in-time compiler | 135.3 | 66.9 | 73.9 |
| muparserx 5, CUDA batch of 1 million points | 316.5 | 199.7 | 154.2 |
| muparserx 5, WebGPU batch of 1 million points (`float`) | 249.2 | 189.4 | 154.1 |
| muparser 2.4.1 (development) | 33.4 | 11.1 | 7.0 |
| muparserx 4.0.14 | 3.6 | 1.2 | 0.7 |

The CPU rows evaluate one point per call on a single core. The CUDA and WebGPU rows evaluate one million points per call on an NVIDIA GeForce RTX 4060 Ti, including the data transfer. Small batches are slower: with 1,000 points the medians are 46.6, 42.1 and 38.9 for CUDA and 29.5, 27.9 and 26.9 for WebGPU. See [CUDA evaluation](#cuda-evaluation), [WebGPU evaluation](#webgpu-evaluation) and [CPU or GPU for large batches?](#cpu-or-gpu-for-large-batches)

Bind variables directly to a `double` to get this speed:

```cpp
double x = 2.0;
parser.DefineVar("x", &x);
mup::Program f = parser.Compile("sin(x)^2");
double result = f.Eval().GetFloat();
```

`EvalFloat()` returns the `double` directly and saves a few nanoseconds per call, which matters mostly for short expressions. It reports an error if the result is not a real number.

An optional just-in-time compiler makes this about 1.6 times as fast for expressions that are evaluated many times. It uses the library [sljit](https://github.com/zherczeg/sljit), which is included, see [Using a just-in-time compiler](doc/just-in-time-compiler.md).

Expressions with matrices, complex numbers or strings are evaluated by the slower general engine. Measured on an AMD Ryzen 7 3700X with GCC 13.3 and `-O3 -march=native`.

## Long expressions

The default length limit is 9,999 bytes. For a trusted expression, set a larger limit on its parser.

```cpp
mup::ParserX parser({.maxExpressionLength = expression.size(), .cse = false});
parser.DefineVar("x", &x);
mup::Program f = parser.Compile(expression);
```

Common subexpression elimination (CSE) is on by default. Setting `cse = false` disables reuse
of repeated computations in the parser while keeping constant folding and the selected JIT active.
Each evaluation reads the current inputs. Two variables with different bindings remain distinct
even if their values happen to be equal.

Long, left-associated sums of products use an iterative representation on the CPU, in the JIT
and on CUDA. Factors may be real variables, numbers or supported pure unary functions of either.
Multiplication and addition retain their original order. Other expression trees still have a
recursion limit of 500. Deeper trees use the general interpreter on the CPU.
See the [benchmark with 1.2 million factors](benchmarks/README.md#long-sums-of-products).

## CUDA evaluation

```cpp
#include <muparserx/Parser.h>
#include <muparserx/jit/JitCuda.h>
#include <iostream>

int main()
{
    mup::ParserX parser({.autoCreateVar = true});
    mup::Program f = parser.Compile("sin(x) + y^2 / sqrt(z)", mup::JitCuda{});

    double x[] = {0, 0}, y[] = {3, 4}, z[] = {4, 16}, out[2];
    f.Eval({{"x", x}, {"y", y}, {"z", z}}, out); // 4.5, 4

    if (f.GetBackend() != "CUDA")
        std::cout << "The GPU was not used: " << f.GetFallbackReason() << "\n";
}
```

Build with `-DMUPARSERX_CUDA=ON` and link `muparserx::cuda`. For an installed library use
`find_package(muparserx CONFIG REQUIRED COMPONENTS cuda)`. This option requires the CUDA Toolkit
11.2 or newer with [NVRTC](https://docs.nvidia.com/cuda/nvrtc/) and is incompatible with
`MUPARSERX_LONG_DOUBLE`. The default build has no CUDA dependency.

See [Programs and backends](doc/programs-and-backends.md) for all details.

## WebGPU evaluation

`JitWebGpu` calculates on GPUs of any manufacturer and in the browser. **WebGPU calculates internally only with `float`**,
the results have about 7 digits. The columns are `double` like for all other backends and are converted.

```cpp
#include <muparserx/Parser.h>
#include <muparserx/jit/JitWebGpu.h>
#include <iostream>

int main()
{
    mup::ParserX parser({.autoCreateVar = true});
    const mup::JitWebGpu gpu; // Reuse it, opening the GPU takes a while
    mup::Program f = parser.Compile("sin(x) + y^2 / sqrt(z)", gpu);

    double x[] = {0, 0}, y[] = {3, 4}, z[] = {4, 16}, out[2];
    f.Eval({{"x", x}, {"y", y}, {"z", z}}, out); // 4.5, 4

    if (f.GetBackend() != "WebGPU")
        std::cout << "The GPU was not used: " << f.GetFallbackReason() << "\n";
}
```

Download a release of [Dawn](https://github.com/google/dawn/releases) or
[wgpu-native](https://github.com/gfx-rs/wgpu-native/releases), build with `-DMUPARSERX_WEBGPU=ON
-DWebGPU_ROOT=<folder>` and link `muparserx::webgpu`. For an installed library use
`find_package(muparserx CONFIG REQUIRED COMPONENTS webgpu)`. This option is incompatible with `MUPARSERX_LONG_DOUBLE`.

See [Programs and backends](doc/programs-and-backends.md) for all details.

## CPU or GPU for large batches?

Million points per second for one million points. Inputs and results are in host memory, parameters are
[single values](doc/programs-and-backends.md#many-points):

| Expression | 1 CPU thread | 16 CPU threads | CUDA | WebGPU |
|---|---:|---:|---:|---:|
| `x*y+z` | 210 | 1430 | 320 | 250 |
| `A*exp(-d*t)*cos(w*t+p)`, 4 parameters | 45 | 335 | 560 | 380 |
| `(Q/(Ks*B*sqrt((Zm-Zv)/L)))^(3/5)+Zv-(Zb+Hd)`, 6 parameters | 34 | 280 | 330 | 305 |
| Black-Scholes formula, 3 parameters | 17 | 158 | 255 | 255 |

- The GPU pays off for expressions with many functions and few columns. Transfers take most of the time,
  for simple expressions the CPU is faster.
- With 1,000 points the GPU is about as fast as a single CPU thread. It needs 100,000 points or more to beat all of them.
- WebGPU calculates internally only with `float`, all others with `double`.

Measured on a Ryzen 7 3700X with 8 cores and a GeForce RTX 4060 Ti (PCIe 4.0 x8), Linux, GCC. The CPU uses
`JitSljit` and one program per thread.

## Documentation

- [Documentation of version 5](https://beltoforion.de/en/muparserx/5.x)
- [Migrating from version 4](doc/migrating-from-version-4.md). Expressions with matrices, your own callbacks and the build of your project have to be adapted.
- [Settings of the parser](doc/settings.md), including the language of the error messages and other linear algebra libraries
- [Programs and backends](doc/programs-and-backends.md): many points, CUDA, WebGPU and when the bytecode is used instead
- [Using a just-in-time compiler](doc/just-in-time-compiler.md)
- [Empty matrices](doc/empty-matrices.md)
- [Changelog](CHANGELOG.md)

## Version 4

Version 4 is no longer maintained. I just published the last service release [4.0.14](https://github.com/beltoforion/muparserx/releases/tag/v4.0.14), its source code is on the branch [release/4.x](https://github.com/beltoforion/muparserx/tree/release/4.x).

## License

muparserx is distributed under the [BSD 2-Clause License](LICENSE). Copyright (C) 2026 Ingo Berg, with contributions by [Martin Rotter](https://github.com/martinrotter), [Josh Blum](https://github.com/guruofquality) and others.
