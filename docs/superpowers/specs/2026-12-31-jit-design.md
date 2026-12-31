# muparserx 5: optional just-in-time compiler

As of: 2026-12-31, based on: 3e8dfa2 plus uncommitted changes (branch muparserx5)

Markers: **[D]** = decided in discussion, **[P]** = proposal by the author, please check while reading.

## Why

Expressions with real numbers are evaluated by `RealProgram`, an interpreter calling precompiled formulas.
Machine code is faster. A throwaway experiment with the 150 formulas of the benchmark (Ryzen 7 3700X, Linux
x86-64, GCC 13.3, `-O3`) gave:

| `EvalFloat()`, median | interpreter | JIT with sljit |
|---|---|---|
| all formulas | 27.4 ns | 12.1 ns |
| only `+ - * /` | 19.0 ns | 6.5 ns |
| with functions | 39.2 ns | 23.4 ns |

The geometric mean of the speedup is 1.85, the best case 4.9. `sin(x)` alone does not get faster. Generating the
code takes 4 µs per formula, this pays off after roughly 300 evaluations.

## Goals

1. The JIT is optional. Without it muparserx has no additional dependency and behaves like today. **[D]**
2. It works on Windows, Linux and macOS, on x86-64 and ARM64. **[D]**
3. The JIT library can be replaced later without problems: by writing one new class, without touching the
   parser, the bytecode or the programs using muparserx (apart from the line selecting the JIT). **[D]**
4. The first and only implementation uses [sljit](https://github.com/zherczeg/sljit). **[D]**

## Non-goals

- An own code generator. **[D]**
- Matrices, complex numbers, strings and `long double`. They use the existing engines. **[P]**
- SIMD, evaluating many values with one call, replacing `sin` or `exp` by own implementations. **[P]**
- Inlining comparisons and `sqrt` in the first version. The interface allows adding it (see part 1). **[P]**

What must never happen: an expression that works without the JIT fails or has a different type with it.

## Approaches

| | Advantage | Disadvantage |
|---|---|---|
| **Interface and sljit** (chosen **[D]**) | one implementation for x86 and ARM, BSD-2 like muparserx, one C file, fast code generation | no releases, its own CI runs on Linux only |
| Interface, own JIT for Linux x86-64, and sljit | JIT without a dependency on Linux | own machine code to maintain, not faster than sljit |
| Interface and AsmJit | its CI covers all platforms including ARM64 | nine times slower code generation, separate code for x86 and ARM |

## How it is used

Same pattern as `SetLinAlg` and `LinAlgEigen.h`:

```cpp
#include <muparserx/Parser.h>
#include <muparserx/JitSljit.h>   // requires sljit, not used by muparserx itself

ParserX p;
p.SetJit(std::make_shared<JitSljit>());
```

- `SetJit(nullptr)` turns the JIT off, this is the default. **[P]**
- Copies of a parser share the object, like `ILinAlg`. Its methods may be called from several threads. **[P]**
- `EnableOptimizer(false)` turns the JIT off too, there is no `RealProgram` in this case. **[P]**

## Part 1: The interface

New file `include/muparserx/IJit.h`. It contains no type of sljit or any other library.

```cpp
/** Generates the code of a single expression. */
class IJitCompiler
{
public:
    enum ECondition { jcALWAYS, jcZERO, jcNOT_ZERO, jcNAN };

    virtual ~IJitCompiler() = default;

    virtual int GetRegisterCount() const = 0;                         // at least 2

    virtual void Load(int reg, const float_type *pVal) = 0;           // reg = *pVal
    virtual void Store(int reg, float_type *pVal) = 0;                // *pVal = reg
    virtual void Calc(ERealOp op, int reg, int src) = 0;              // reg = reg op src
    virtual void Calc(ERealOp op, int reg, const float_type *pVal) = 0; // reg = reg op *pVal
    virtual void Call(real_fun_type pFun, const float_type *const *pArg) = 0; // register 0 = pFun(pArg)
    virtual int Jump(ECondition cond) = 0;                            // tests register 0, returns a number
    virtual void SetJumpTarget(int jump) = 0;                         // the jump continues here
    virtual void Return() = 0;                                        // the result is register 0

    /** Returns the function or a null pointer. The deleter releases the code. */
    virtual std::shared_ptr<jit_fun_type> Finish() = 0;
};

/** Creates one IJitCompiler per expression. */
class IJit
{
public:
    virtual ~IJit() = default;
    virtual std::unique_ptr<IJitCompiler> CreateCompiler() const = 0;
};
```

`jit_fun_type` is `float_type(const float_type *const *pArg)`, the parameter is not used. The generated function has
the type of the precompiled formulas (`real_fun_type`) and can replace them.

What keeps the implementation replaceable:

- **Only simple operations.** Registers are just numbers, the implementation maps them to real registers or to
  the values of a library with its own register allocation. The experiment implemented practically the same
  operations with sljit, with AsmJit and with hand-written machine code, each in about 30 lines and with
  identical results.
- **Few guarantees are needed.** A `Call` destroys all registers except for its result in register 0. At a jump
  target all registers are undefined. If a conditional jump is not taken register 0 keeps its value, all others
  are undefined. Jumps only go forward. `op` is one of `roADD`, `roSUB`, `roMUL`, `roDIV`.
- **Failing is allowed.** Errors are not reported by the single operations, `Finish` returns a null pointer.
- **All decisions stay in muparserx.** Splitting the expression, the order of the operations and the use of
  registers are part of the parser. A new implementation does not have to know about any of it.
- **It can grow.** Later operations (i.e. comparisons, `sqrt`) are added as virtual methods returning `false` by
  default. The parser then uses `Call` like before, so existing implementations still work.
- **One test for all.** The tests take any `IJit`, see part 4.

## Part 2: Changes in the parser

- `ParserXBase`: the method `SetJit`, a member for the object, copying it in `Assign`. Changing it calls `ReInit`.
- `RealProgram::Compile` gets the JIT as an additional parameter. After `Simplify` and before `SplitIntoFormulas`
  it walks the expression tree and calls the operations of `IJitCompiler`. This was about 45 lines in the
  experiment. Sums and products are calculated completely in registers.
- `RealProgram::Eval` does not change. If there is a generated function the program consists of a single instruction
  calling it. If a function returns Nan the generated code stores Nan in a separate value and returns Nan. The existing
  check of the instruction (`acCHECK`) then selects the general engine. Nan for any other reason is a valid result.
- A first version returned a flag and `Eval` selected between the JIT and the interpreter. This made evaluations
  without JIT 3 to 7 percent slower, with JIT it was 5 percent faster than the final version.
- The program of the interpreter is still created first. It provides the types to check and is the fallback. **[P]**
- The code contains the addresses of constants, intermediate results and arguments. All of them belong to the
  `RealProgram` and are released together with the code in `Reset`.

The parser falls back to the interpreter, without an error, if

- the expression needs more registers than available (sljit: 5 on Windows x64, 15 on Linux x86-64),
- `CreateCompiler` returns a null pointer,
- the system does not permit executable memory, or `Finish` returns a null pointer for any other reason.

If a function returns Nan, i.e. `sqrt(-1)`, the general engine evaluates the expression again, like today.

## Part 3: JitSljit

- New file `include/muparserx/JitSljit.h`, header-only like `LinAlgEigen.h`. The library `muparserx` itself never
  refers to sljit.
- sljit is one C file (`sljitLir.c`). Whoever uses `JitSljit.h` compiles it into the own program. **[P]**
- New CMake option `MUPARSERX_SLJIT`, default `OFF`. If it is on, sljit is built and provided as the target
  `muparserx_sljit`. The tests use it. The files for x86 and ARM64 are included in `third_party/sljit`, unmodified,
  commit `763ae05ee8d75f6ba15aca28273fca5ffb5a31b1`. **[D]** The target is not installed. **[P]**
- `JitSljit.h` refuses to compile with `MUP_LONG_DOUBLE`, CMake reports the combination as an error. **[P]**

## Part 4: Tests

- The existing comparison of the interpreter with the general engine also runs with the JIT. Results must be
  identical bit by bit if the interpreter was compiled without FMA instructions. This is the default on x86-64. On
  ARM64 GCC uses them by default, a relative difference of 1e-12 is allowed there.
- An `IJit` in the test program that records the operations and executes them in C++. It tests the parser side
  without any library, also with `long double`, and destroys the registers whenever the interface permits it.
- A wrapper around the `IJit` counts the generated functions. Otherwise a permanent fallback to the interpreter
  would not be noticed.
- A second `IJit` whose `Finish` always returns a null pointer checks the fallback. It needs no library and
  always runs.
- Also covered: conditions, `&&` and `||`, assignments, Nan, changing the type of a variable, copying a parser,
  deeply nested expressions, several parsers in several threads.
- CI: additional jobs with `MUPARSERX_SLJIT=ON` on windows-2022, ubuntu-22.04 and macos-latest (ARM64), plus Linux
  and Windows on ARM64. **[P]** The experiment only ran on Linux x86-64, ARM64, Windows and macOS are not
  verified until these jobs pass.

Done when: all jobs pass and the interpreter is not measurably slower than before. The goal for the geometric mean of
the speedup over the 150 formulas was 1.7. Measured: 1.61 to 1.66 with JIT (2.06 for formulas without functions, 1.40
with functions), 0.99 to 1.00 without JIT.

## Known restrictions (documentation)

- With `-march=native`, and on ARM64 in general, the C++ compiler may use FMA instructions in the interpreter. The
  JIT does not, so the last digits can differ.
- C++ exceptions can not pass through the generated code. A function registered with `SetRealForm` must not throw.
  The built-in functions do not. `ICallback.h` does not mention this requirement yet.
- macOS programs with the hardened runtime need the entitlement `com.apple.security.cs.allow-jit`.
- By default sljit uses memory that is writable and executable at the same time. It has compile options for
  systems that do not allow this.

## Left to the implementation

Names of private members, the exact structure of the code walking the tree, the grouping of the tests.
