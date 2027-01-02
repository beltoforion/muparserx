# Using a just-in-time compiler

Expressions with real numbers can be translated into machine code. In the [benchmark of the Readme](../Readme.md#speed) this is about 1.6 times as fast as the evaluation without it: twice as fast for basic arithmetic, less for expressions with many functions. Generating the code takes a few microseconds, so it pays off if an expression is evaluated several hundred times. It is based on [sljit](https://github.com/zherczeg/sljit), which supports x86 and ARM64 and is included in the folder `third_party/sljit`. Pass it to `Compile`:

```cpp
#include <muparserx/Parser.h>
#include <muparserx/jit/JitSljit.h>

double x = 0;

ParserX p;
p.DefineVar("x", Variable(&x));
Program f = p.Compile("x*(x+1)/1000", JitSljit{});
double y = f.EvalFloat();
```

`Eval` and `EvalFloat` use the generated code automatically. `f.GetBackend()` returns `sljit` in this case, see [Programs and backends](programs-and-backends.md#which-backend-was-used).

Link the library `muparserx::sljit` in addition. sljit is a part of it:

```cmake
target_link_libraries(myapp PRIVATE muparserx::sljit)
```

Without CMake add the files `src/jit/sljit/JitSljit.cpp` and `third_party/sljit/sljit_src/sljitLir.c` to your program. Both need the define `SLJIT_CONFIG_AUTO=1` and the include path `third_party/sljit/sljit_src`. The license of sljit (BSD 2-Clause) requires its copyright notice in the documentation of your program.

Programs compiled with Emscripten use `JitWasm` from `muparserx/jit/JitWasm.h` and the library `muparserx::wasm` instead. It creates WebAssembly in the browser or in Node.js.

For all other libraries implement the interface `IJit`. A program owns a copy of the compiler created with `Clone`.

Everything that can not be translated is evaluated like before. Please note:

- The last digits of a result may differ if the C++ compiler uses FMA instructions, which the generated code does not. This is the case with `-march=native` and on ARM64.
- Functions registered with `SetRealForm` must not throw exceptions, they can not pass through the generated code.
- Programs for macOS using the hardened runtime need the entitlement `com.apple.security.cs.allow-jit`.
- By default sljit uses memory that is writable and executable at the same time. See `sljitConfig.h` for the options for systems that do not allow this.
- It can not be combined with `MUPARSERX_LONG_DOUBLE`.
