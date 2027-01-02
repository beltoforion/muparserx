# Changelog

## V5.0.0 (beta 4, in development)
### Changes since beta 3

  - `ParserOptions::maxExpressionLength` sets the limit in bytes. The default remains 9,999. Reading numbers in long expressions no longer scans the entire remaining input.
  - `ParserOptions::cse = false` disables the reuse of repeated computations while keeping constant folding and the JIT enabled.
  - A JIT can implement `IJit::CompileExpression()` to compile an entire expression. The parser owns the program and reuses it until the expression changes.
  - Long sums of products now work in the real evaluator and JIT without increasing the recursion limit for nested expressions.
  - Single assignments to variables bound to `double` run faster.
  - Sums of short products can reuse pure unary function calls across terms and run in a single loop after simplification.
  - Everything belonging to just-in-time compilers moved into a folder: `muparserx/JitSljit.h` is now `muparserx/jit/JitSljit.h` and `muparserx/IJit.h` is `muparserx/jit/IJit.h`.
  - Headers used only by the library itself are no longer installed: the built-in functions, operators and packages, `TokenReader.h`, `Stack.h`, `ValReader.h`, `LinAlg.h`, `ScriptTokens.h`, `IfThenElse.h` and `Generic.h`. Select the built-in functions with `ParserOptions::packages`.
  - `JitSljit` is a library now: link `muparserx::sljit` instead of `muparserx_sljit`. It contains sljit and is installed too. The CMake option `MUPARSERX_SLJIT` was removed.
  - `JitWasm`, the just-in-time compiler for WebAssembly, is no longer a part of the demo only. Link `muparserx::wasm` with Emscripten.
  - Debug builds can use several parsers in different threads. The list of all tokens was not thread safe, `MUP_LEAKAGE_REPORT` and `IToken::LeakageReport` were removed.
  - `EnableDebugDump` applies to a single parser and its copies: `p.EnableDebugDump(true, true)`
  - Build with `MUPARSERX_CUDA=ON` for the optional `muparserx::cuda` library. `JitCuda` supports scalar evaluation, multiple assignments and batches with named outputs. Errors use `ParserError` and the selected translation, their codes `ecGPU_*` do not depend on the backend.
  - Build with `MUPARSERX_WEBGPU=ON` for the optional `muparserx::webgpu` library. `JitWebGpu` evaluates batches in single precision on any GPU and in the browser, see [WebGPU evaluation](Readme.md#webgpu-evaluation).
  - The SONAME is `libmuparserx.so.5.0` instead of `libmuparserx.so.5.0.0`. Programs do not have to be rebuilt for a bugfix release.
  - The installation is divided into the components `runtime`, `dev`, `sljit`, `cuda` and `webgpu`, see [Packaging for Linux distributions](Readme.md#packaging-for-linux-distributions).
  - With `MUPARSERX_LONG_DOUBLE` the package for CMake and pkg-config is named `muparserxl` too, the target is `muparserxl::muparserxl`. Both variants can be installed at the same time.
  - The `long_expression_benchmark` target compares evaluation paths with and without common subexpression elimination.
  - More functions are named like in MATLAB: `strlen` is now `strlength`, `toupper` is `upper`, `tolower` is `lower`, `str2dbl` is `str2double`, `fmod` is `rem` and `arg` is `angle`. The new names can no longer be used for your own variables and functions, `angle` only with complex numbers.
  - The operator `not` is the same as `~`: `not (a>b)`. The name can no longer be used for your own variables. Names like `note` are not affected.
  - The function `remainder` was removed because its name is too similar to `rem`, which returns something else. Use `x-y*round(x/y)` instead.
  - The name of your own operator in front of a value must be separated from a following name or number: `neg x` instead of `negx`. This applies only to names consisting of letters.
  - `IValue::GetArray` is now `GetMatrix`
  - `GetFunDef` is now `GetFun` like `GetVar` and `GetConst`. `GetOprtDef` was removed, it returned only brackets and separators.
  - `DefineNameChars` is now private. Use `ValidNameChars()` to read the characters allowed in names.
  - Values can be created from any type of integer: `Value v = 1;` and `parser.DefineConst("a", 1);` were ambiguous
  - New operators `+` and `-` for two values. Constant values can be converted into numbers and strings.
  - `GetType` returns `i` only for numbers that fit into an `int_type`. Numbers like `1e300` were either `i` or `f`, in the first case `GetInteger` returned a wrong number. This is an error now.
  - The product of two values was a complex number if one of them was infinite: `Value(INFINITY) * Value(2)`. Expressions were not affected.
  - The descriptions of all functions and operators have the same form: `sin(x) - Returns the sine of x.` They are always English, see [Descriptions of the functions](#descriptions-of-the-functions).
  - Empty matrices are supported, see [Empty matrices](#empty-matrices). `[]`, `zeros(0)`, `5:1` and `v[v>5]` without a match are no errors anymore. The error `ecEMPTY_MATRIX` was removed, `ecOUT_OF_MEMORY` uses its number.
  - Empty matrices created in C++ crashed functions like `sum` and `max`: `Value v(0, 3, 0.);`
  - `GetDim` was removed because it returned 1 for column vectors but 2 for row vectors. Use `GetRows` and `GetCols` instead.
  - `IPackage::GetPrefix` was removed because it was never used. Remove it from your own packages.
  - Without complex numbers expressions with functions are evaluated faster, especially if the result is `nan`
  - Expressions with real numbers are evaluated faster, especially short ones. Equal parts like `sin(a+b)` in `sin(a+b)*(c+sin(a+b))` are usually calculated only once. Your own functions need the flag `IToken::flPURE` for this.
  - `imag` returned -0 for negative real numbers: `1/imag(-3)` was `-inf`
  - `<<` and `>>` returned -0 if all bits of a negative number were shifted out: `1/(-1>>1)` was `-inf`
  - `pow` was inexact for real numbers if complex numbers are enabled: `pow(10,2)==100` was `false`
  - Names can start with `true` or `false`: `trueval+1` was an error
  - New functions `log1p`, `expm1` and `gammaln`: `log1p(x)` is `log(1+x)` and `expm1(x)` is `exp(x)-1`, both are accurate for small `x` too. `gammaln(x)` is `log(gamma(x))` without overflow. The names can no longer be used for your own variables and functions.
  - Reading a variable without a value is the new error `ecVARIABLE_WITHOUT_VALUE`: `Variable "alhpa" has no value.` With `autoCreateVar` this is most likely a misspelled name. `sin(alhpa)` was 0, `alhpa==1` was `false` and `alhpa+1` was an error that did not contain the name.
  - Several statements are evaluated the fast way too if they contain only real numbers: `t=x*2; y=t+1`. This is about twenty times faster than before. Each statement may end with an assignment. No function may need the general evaluation after the first assignment: with complex numbers this applies to functions like `sqrt` and `ln`, for your own functions call `SetRealForm` with `bCheckNan = false`. The just-in-time compiler translates all statements into a single function. It is not used if a statement other than the last one assigns to a variable that is not bound to a `double`.

## V5.0.0 (beta 3, 20270101)
### Changes since beta 2

  - All settings are passed to the constructor, see [Settings of the parser](#settings-of-the-parser). `SetIndexStyle`, `SetLinAlg`, `EnableOptimizer`, `EnableAutoCreateVar` and `ResetErrorMessageProvider` were removed.
  - The language of the error messages is a setting of each parser: `ParserX p({.messages = messagesGerman()});`. Your own translation is an array of `ErrorMessage` instead of a class derived from `ParserMessageProviderBase`, see [Language of the error messages](#language-of-the-error-messages).
  - All messages concerning expressions can be translated. Some of them had the code `ecUNDEFINED` and have their own error codes now.
  - Error messages in Spanish: `messagesSpanish()`
  - The error code `ecASSIGNEMENT_TO_VALUE` is now `ecASSIGNMENT_TO_VALUE`
  - Errors of `&`, `|`, `<<` and `>>` with numbers that are not integers name the operator, not its operand
  - Statements can be separated by a semicolon: `a=10; b=20; a+b`. The result is the one of the last statement.
  - New functions named like in MATLAB: `round`, `floor`, `ceil`, `fix`, `sign`, `mod`, `mean`, `prod` and `isnan`
  - New functions for statistics: `median`, `var`, `std`, `erf`, `erfc`, `normpdf` and `normcdf`. `randn` returns normally distributed random numbers, `randi` returns random integers. `ParserX p({.seed = 42});` always creates the same random numbers.
  - New functions for vectors: `dot` returns the scalar product, `cross` the cross product
  - `norm` returns the length of a vector: `norm([3 4])` is 5. It was the squared absolute value of a complex number, use `abs(x)^2` instead. This does not raise an error!
  - `max`, `min`, `sum`, `prod`, `mean`, `median`, `var`, `std`, `any`, `all` and `sort` evaluate each column of a matrix like in MATLAB: `sum([1 2;3 4])` is `[4 6]`. This was an error.
  - `max` and `min` with several arguments compare each element of a matrix: `max([1 2 3], 2)` is `[2 2 3]`
  - New functions named like in MATLAB: `cumsum`, `find`, `linspace`, `isinf`, `nchoosek`, `lcm`, `gamma`, `bitxor` and `bitcmp`. The names can no longer be used for your own variables and functions.
  - `bitcmp` inverts the bits of a signed integer: `bitcmp(5)` is -6, `bitcmp(5) & 255` is 250
  - `sizeof` is now `numel` and counts all elements, `sizeof` returned only the number of rows
  - `asin`, `acos`, `atan`, `asinh`, `acosh`, `atanh`, `atan2`, `hypot`, `cbrt`, `fmod` and `remainder` are available with complex numbers too. The last five require real arguments.
  - `pow`, `atan2`, `hypot`, `fmod` and `remainder` are applied to each element of a matrix
  - Functions of real numbers ignored the imaginary part of complex variables. This is an error now.
  - The parser calculates with real numbers by default: `sqrt(-1)` is `nan`. Use `ParserX p(pckALL_COMPLEX);` for complex numbers.
  - Constant parts of an expression are calculated only once: `3*4/5^6` in `a+3*4/5^6`. This applies to the built-in functions and operators. Add the flag `IToken::flPURE` in the constructor of your own callback if it has no side effects. `ParserX p({.optimize = false});` turns this off.
  - Expressions with real numbers are evaluated about ten times faster. They are translated into calls of precompiled formulas with up to four operands. This includes conditions, comparisons, assignments and the built-in functions. Everything else (matrices, strings, complex numbers) works like before, also if the type of a variable changes between two evaluations.
  - Variables can be bound to a `double`: `double x = 1; parser.DefineVar("x", &x);`. This is the fastest way to change a value between two evaluations. Such a variable stores real numbers only, assigning anything else to it is an error.
  - New function `rand`: `rand()` returns a random number between 0 and 1, `rand(3)` and `rand(2,3)` return matrices of random numbers. The name can no longer be used for your own variables and functions.
  - New method `EvalFloat()`. It returns the result as a `double` and is faster than `Eval()`. A result that is not a real number is an error.
  - Constants and equal terms in sums and products are combined: `2*(a+b)*7` is calculated as `14*(a+b)`, `a+a+a` as `3*a`. This may change the last digits of a result, `(x+1e16)-1e16` is `x`. `ParserX p({.optimize = false});` calculates exactly in the order given.
  - Your own functions can be evaluated the fast way too. Call `SetRealForm(roFUNCTION, MUP_REAL_FUNC(myfun))` in the constructor of the callback.
  - Expressions with real numbers can be translated into machine code by an optional just-in-time compiler, see [Using a just-in-time compiler](#using-a-just-in-time-compiler).
  - New CMake option `MUPARSERX_LONG_DOUBLE`: calculates with `long double` instead of `double`. The library is named `muparserxl` then.
  - Powers of real numbers with an exponent from 1 to 16 are calculated by multiplications. This is faster than `std::pow` but may change the last digits of a result.
  - Functions like `ln` and `sqrt` return the exact result of the real function if there is one: `ln(-0.0)` was `-inf+3.14159i`
  - Ranges of numbers above 1e15 had additional elements at the end: `4503599627370497:4503599627370497` has one element, not five
  - Comparing a real with a complex number ignored the imaginary part: `1==1+2i` was true
  - Comparing a number with a boolean value is an error now. `1==true` and `1!=true` were both true, `true==1` was an error already.
  - Creating the first parsers or error messages in several threads at the same time could crash
  - Incomplete hex numbers were accepted: `5*0x+2` was 10
  - Binary numbers can have any number of leading zeros, more than 32 digits were always an error
  - Error messages of `max`, `min`, `sum`, `prod`, `mean`, `median`, `var` and `std` did not contain the name of the function
  - `DefineVar` reports an error if the pointer of the variable is null

### Changes since beta 1

  - The index is `m[0,1]` by default, like in version 4. Beta 1 used `m(1,2)`, see [Settings of the parser](#settings-of-the-parser) for the syntax of MATLAB.
  - All files were renamed: `mpParser.h` is now `muparserx/Parser.h`, `mpValue.h` is `muparserx/Value.h`.
  - CMake exports the target `muparserx::muparserx` instead of the variables `muparserx_LIBRARIES` and `muparserx_INCLUDE_DIRS`. FetchContent and add_subdirectory are supported.
  - The tests are a separate program and no longer a part of the library
  - Wide strings were removed (`USE_WIDE_STRING` and the macro `_T`). Strings are encoded in UTF-8.
  - `strlen` and `format` count characters, not bytes: `strlen("ä")` is 1
  - The german error messages are always available
  - Error codes are a scoped enum. Use `(int)e.GetCode()` for the number of an error.
  - `(int)` returned a wrong value for numbers beyond 64 bit, i.e. `(int)1e300`

### Changes

  - Matrix syntax follows MATLAB:
    - Matrix literals use square brackets, rows are separated by semicolons: `[1,2;3,4]` or `[1 2;3 4]`
    - Matrices can be combined: `[A,B]` and `[A;B]`
    - The index operator is still `A[0,1]`. `A[k]` counts the elements column by column.
    - The syntax of the index can be changed: `ParserX p({.indexStyle = idxPARENTHESES, .indexBase = 1});` selects `m(1,2)` like in MATLAB. `end` and the positions returned by max, min and sort depend on the first index too. Ranges still include the last value: `v[0:2]` has three elements.
    - Ranges: `1:5`, `0:0.1:1`. They can be used as an index: `v[1:3]`, `A[0,:]`, `v[1:end]`
    - New element-wise operators `.*`, `./` and `.^`
    - Scalars can be added to, subtracted from and multiplied with matrices: `A+1`, `1-A`, `2*A`, `A/2`
    - `A'` transposes a matrix and replaces complex values with their conjugate. The new operator `A.'` transposes only.
    - Matrix power `A^n` for square matrices and integers n. Negative exponents use the inverse matrix.
    - Linear systems are solved with `A\b`. Returns the least squares solution if A is not a square matrix.
    - New functions `inv(A)` and `det(A)`
    - New logical operator `~x` (not). `~=` is the same as `!=`. The operators `&` and `|` combine boolean values too, integers are still combined bitwise.
    - Conditions select elements of a matrix: `v[v>2]`
    - Values can be assigned to several elements at once: `A[0,:]=[7 8]`, `v[v>2]=0`
    - Boolean values become 0 or 1 if they are combined with numbers in a matrix: `[true 5]` is `[1 5]`
    - New functions `any(v)` and `all(v)`. `sum(v>2)` counts the elements matching a condition.
    - Comparison operators and math functions with a single argument work on each element of a matrix
  - Multiple return values: `[r,c] = size(A)`, `[w,k] = max(v)`, `[w,k] = min(v)`, `[s,k] = sort(v)`, `[g,u,v] = gcd(a,b)`, `[theta,r] = cart2pol(x,y)`, `[x,y] = pol2cart(theta,r)`
  - `format("%d: %.2f", 1, 2.5)` creates strings with the syntax of printf. `%s` accepts every type of value.
  - max, min and sum accept a vector
  - Callbacks have a new signature: `Eval(ptr_val_type *stack, int argc, int nret)`
  - C++20 is now the minimum required C++ version to compile the code

### Bugfixes

  - The signs and the operators +, - and * ignored all but the first column of a matrix (signs in both packages, the others in the non-complex package)
  - Functions for scalars silently returned a wrong result when called with a matrix. This is an error now.
  - Comparing matrices ignored all but the first column
  - max and min were limited to the range -1e30 to 1e30
  - Multiplying with inf yielded a complex result, i.e. 1/0*2 was inf-nani
  - Strings were treated as 0 by some functions and operators, i.e. `sqrt("abc")` and `"abc"^2`. This is an error now.
  - str2dbl returned an arbitrary value if the string is not a number. This is an error now.
  - The factorial of very large numbers never finished
  - The second operand of `&&` and `||` must be boolean too, `true && 1` returned 1
  - Some error messages did not name the operator, the argument or the position that caused the error
  - Matrices are limited to 100 million elements (`Matrix::MAX_ELEMENTS`). Running out of memory raises a ParserError.

### Migrating from version 4

| 4.x | 5.0 | Remarks |
|---|---|---|
| `{1,2,3}` | `[1,2,3]` | Curly brackets are an error. |
| `{1,2,3}'` | `[1;2;3]` | Column vector, [1,2,3]' works too. |
| `5 k`, `(a)k` | `5k`, `a*1k` | The prefixes n, u, m, k, M and G are a part of the number and no longer operators. Their names can be used for variables. `ParserX p(pckALL_NON_COMPLEX & ~pckUNIT)` turns the prefixes off. |
| `va*vb` | `va'*vb` | Scalar product of two column vectors, only affects the non-complex package. |
| `A*2.*B` | `A*2.0*B` | "2.*B" is the new operator ".*" now. This does not raise an error! |
| `A'` | `A.'` | Only for complex values: `A'` yields the complex conjugate now. This does not raise an error! |
| `norm(x)` | `abs(x)^2` | `norm` is the length of a vector now. This does not raise an error! |
| `sizeof(v)` | `numel(v)` | Number of elements |
| `strlen(s)`, `str2dbl(s)` | `strlength(s)`, `str2double(s)` | |
| `toupper(s)`, `tolower(s)` | `upper(s)`, `lower(s)` | |
| `fmod(x,y)` | `rem(x,y)` | `mod(x,y)` has the sign of y. |
| `remainder(x,y)` | `x-y*round(x/y)` | The sign may differ if x/y is exactly between two integers. |
| `arg(z)` | `angle(z)` | |
| `A==B` | - | Returns a matrix of boolean values now instead of a single value. |
| `{true,5}` | `[1,5]` | Boolean values in a matrix with numbers become numbers. This does not raise an error! |

  - Complex numbers are no longer the default, this does not raise an error: `sqrt(-1)` is `nan` instead of `i`. `ParserX p(pckALL_COMPLEX);` works like `ParserX p;` in version 4. The functions `real`, `imag`, `conj` and `angle` and the constant `i` require it. In return functions like `asin`, `atan2` and `hypot` are available by default.
  - Settings are passed to the constructor: replace `EnableOptimizer(false)` with `ParserX p({.optimize = false});` and `EnableAutoCreateVar(true)` with `ParserX p({.autoCreateVar = true});`.
  - Include `<muparserx/Parser.h>` instead of `mpParser.h` and link the CMake target `muparserx::muparserx`.
  - `string_type`, `char_type` and the macros `MUP_NAMESPACE_START`, `MUP_FLOAT_TYPE` and `MUP_INT_TYPE` were removed. Use `std::string`, `char` and `namespace mup`.
  - Wide strings are no longer supported, replace `_T("a")` with `"a"` and use UTF-8.
  - `end` is a reserved name and `not` is an operator. The names of functions and variables must be different, new functions are any, all, inv, det, sort, gcd, format, cart2pol, pol2cart, round, floor, ceil, fix, sign, mod, mean, prod, isnan, numel, median, var, std, erf, erfc, normpdf, normcdf, rand, randn, randi, dot, cross, rem, angle, strlength, upper, lower and str2double.
  - Results with a single element are always scalars.
  - Matrices use packed storage. `matrix_type` is a class now, not a template. `GetArray()` is now `GetMatrix()`. `GetMatrix().At(row, col)` returns a copy of the element, use `Set(row, col, value)` for changing it. `GetMatrix().GetData<float_type>()` gives direct access to the numbers, column by column. `Value::At` still returns a reference, but the matrix can no longer be packed then.
  - IValue::ToString writes matrices as `[1, 2; 3, 4]` instead of `{{1, 2}; {3, 4}}`.

Callbacks need the new signature:

```cpp
// 4.x
void MyFun::Eval(ptr_val_type &ret, const ptr_val_type *a_pArg, int a_iArgc)
{
  *ret = a_pArg[0]->GetFloat() + a_pArg[1]->GetFloat();
}

// 5.0
void MyFun::Eval(ptr_val_type *stack, int argc, int nret)
{
  Return(stack, 0, stack[0]->GetFloat() + stack[1]->GetFloat());
}
```

Arguments and return values share the same stack positions: read all arguments before the first call to `Return` and never write to `stack[i]` directly. The maximum number of return values is the last argument of the ICallback constructor, `nret` is the number of values requested by the expression.

### Empty matrices

Conditions like `v[v>5]` may select nothing. The results follow MATLAB:

| Expression | Result |
|---|---|
| `[]`, `zeros(0)`, `5:1` | an empty matrix |
| `v[v>5]`, `find(v>5)` without a match | an empty matrix |
| `[1 2 []]` | `[1 2]` |
| `numel([])`, `sum([])`, `prod([])` | `0`, `0`, `1` |
| `any([])`, `all([])` | `false`, `true` |
| `mean([])`, `median([])`, `std([])`, `var([])` | `nan` |
| `max([])`, `min([])`, `sort([])`, `cumsum([])` | an empty matrix |
| `[]+1`, `sin([])` | an empty matrix |
| `sum(zeros(0,3))` | `[0 0 0]` |

Unlike in MATLAB `[] ? 1 : 2` is an error and `v[0]=[]` does not delete elements.

### Settings of the parser

Settings are passed to the constructor and can not be changed later. Everything that is not specified has its default value:

```cpp
ParserX a;                                                   // default
ParserX b(pckALL_COMPLEX);                                   // short form, selects only the packages
ParserX c({.indexStyle = idxPARENTHESES, .indexBase = 1});   // m(1,2) like in MATLAB

int base = c.GetOptions().indexBase;
```

| Setting | Default | Meaning |
|---|---|---|
| `packages` | `pckALL_NON_COMPLEX` | The built-in functions and operators. `pckALL_COMPLEX` calculates with complex numbers. |
| `indexStyle` | `idxBRACKETS` | `m[0,1]`. Use `idxPARENTHESES` for `m(0,1)`. |
| `indexBase` | 0 | Index of the first element, 0 or 1. Everything else is an error. |
| `autoCreateVar` | `false` | Create unknown variables automatically |
| `optimize` | `true` | Calculate constant parts only once and evaluate real numbers the fast way |
| `seed` | - | Start value of the random numbers, without one they are different for each run |
| `linAlg` | `nullptr` | [Another linear algebra library](#using-another-linear-algebra-library) |
| `jit` | `nullptr` | [A just-in-time compiler](#using-a-just-in-time-compiler) |
| `messages` | `messagesEnglish()` | [Language of the error messages](#language-of-the-error-messages) |

C++ requires the order of this table.

### Language of the error messages

English, German and Spanish are included:

```cpp
ParserX p({.messages = messagesGerman()});   // or messagesSpanish()
```

For another language write a table with one text for each error code. The texts in `src/ErrorMessages.cpp` are a good start:

```cpp
static constexpr ErrorMessage messagesFrench[] = {
    {ecMISSING_PARENS, "Parenthèse manquante."},
    {ecTOO_FEW_PARAMS, "Trop peu d'arguments pour la fonction \"$IDENT$\"."},
    // ...
};

ParserX p({.messages = messagesFrench});
```

Missing texts are English. `static_assert(IsComplete(messagesFrench));` reports them when compiling. The table must exist as long as the parser and its errors. Errors that do not come from a parser are always English, for example `parser.Eval().GetString()` if the result is a number.

### Descriptions of the functions

`GetDesc` returns an English description of each function. For another language write a table with the names of the functions:

```cpp
const std::map<std::string, std::string> french = {{"sin", "sin(x) - Retourne le sinus de x."}};

for (const auto &[name, fun] : parser.GetFun())
{
    const auto it = french.find(name);
    std::cout << (it != french.end() ? it->second : fun->AsICallback()->GetDesc()) << "\n";
}
```

### Using another linear algebra library

`A\b`, `inv`, `det` and `A^-1` work without other libraries. Specialized libraries solve large systems faster. The file `muparserx/LinAlgEigen.h` is an adapter for [Eigen](https://eigen.tuxfamily.org), for all other libraries implement the interface `ILinAlg`:

```cpp
#include <muparserx/Parser.h>
#include <muparserx/LinAlgEigen.h>   // requires Eigen, not used by muparserx itself

ParserX p({.linAlg = std::make_shared<LinAlgEigen>()});
```

### Using a just-in-time compiler

Expressions with real numbers can be translated into machine code. In the benchmark of the Readme this is about 1.6 times as fast as the evaluation without it: twice as fast for basic arithmetic, less for expressions with many functions. Generating the code takes a few microseconds, so it pays off if an expression is evaluated several hundred times. It is based on [sljit](https://github.com/zherczeg/sljit), which supports x86 and ARM64 and is included in the folder `third_party/sljit`. Turn it on with the setting `jit`:

```cpp
#include <muparserx/Parser.h>
#include <muparserx/jit/JitSljit.h>

double x = 0;

ParserX p({.jit = std::make_shared<JitSljit>()});
p.DefineVar("x", Variable(&x));
p.SetExpr("x*(x+1)/1000");
```

`Eval` and `EvalFloat` use the generated code automatically.

Link the library `muparserx::sljit` in addition. sljit is a part of it:

```cmake
target_link_libraries(myapp PRIVATE muparserx::sljit)
```

Without CMake add the files `src/jit/sljit/JitSljit.cpp` and `third_party/sljit/sljit_src/sljitLir.c` to your program. Both need the define `SLJIT_CONFIG_AUTO=1` and the include path `third_party/sljit/sljit_src`. The license of sljit (BSD 2-Clause) requires its copyright notice in the documentation of your program.

Programs compiled with Emscripten use `JitWasm` from `muparserx/jit/JitWasm.h` and the library `muparserx::wasm` instead. It creates WebAssembly in the browser or in Node.js.

For all other libraries implement the interface `IJit`.

Everything that can not be translated is evaluated like before. Please note:

- The last digits of a result may differ if the C++ compiler uses FMA instructions, which the generated code does not. This is the case with `-march=native` and on ARM64.
- Functions registered with `SetRealForm` must not throw exceptions, they can not pass through the generated code.
- Programs for macOS using the hardened runtime need the entitlement `com.apple.security.cs.allow-jit`.
- By default sljit uses memory that is writable and executable at the same time. See `sljitConfig.h` for the options for systems that do not allow this.
- It can not be combined with `MUPARSERX_LONG_DOUBLE`.

## V4.0.14 (20261231)
### Bugfixes

  - Security: Integer overflow when computing the size of large matrices led to out-of-bounds memory access and crashes; affected eye, ones, zeros and matrix multiplication
  - Matrix dimensions and matrix indices exceeding the 32 bit integer range were silently truncated
  - Multiplying a matrix with an empty matrix, i.e. zeros(2,2)*zeros(0), crashed
  - Issue 108: Binary numbers with 32 digits are now read as unsigned values, just like hex numbers (0b11111111111111111111111111111111 is 4294967295 instead of -1)
  - Issue 123: Removed the non existing operator "xor" from the documentation
  - Issue 125: The class names FunSin and FunTan were mixed up
  - Issue 130: Copying and destroying copies of the same parser in multiple threads could crash (reference counter was not thread safe)
  - Issue 134: Postfix and infix operators starting with the name of another operator (i.e. "m" and "mm") were not recognized

### Changes

  - eye, ones and zeros now raise a ParserError (ecMATRIX_DIMENSION_MISMATCH) if a dimension is smaller than 1 or if the matrix is too large. This includes zeros(0), which used to return an empty matrix.
  - CMake 3.17 is now the minimum required CMake version
  - added fuzzing with ClusterFuzzLite

## V4.0.13 (20230307)
### Bugfixes

  - untracked Issue: Wide string build on windows was broken due to a typo introduced in 4.0.12.
  
## V4.0.12 (20230304)
### Bugfixes

  - Issue 116: Changed implementation of parsing double values to fix #116 on Mac.
  - Issue 115: String constants starting woth "or" confused with operator during parsing step
  - Issue 117: Equals operator behavior inconsistent when checking boolean values. (no type check) 
  
### Changes

  - C++17 is now the minimum required C++ version to compile the code
  - added a wide string option to cmake (USE_WIDE_STRING)
  - removed compatibility fixes for older compilers (mostly MSVC)
  - fixed compiler warnings 

## V4.0.11 (20211123)
### Bugfixes

  - Issue 112:  Compilation issue due to an invalid header file name
 
## V4.0.10 (20211122)
### Bugfixes

  - Issue 107:  Complex multiplication-assignment did not work correctly
  - Issue 110:  Short evaluation for binary operators added (thanks to user egyptyu)
  
## V4.0.9 (20200619)
### Changes

  - Copied unit tests from muparser (no new failures)
  - Introduced a maximum expression length of 10000
  - Expressions will be checked for non printable characters
  
### Bugfixes

  - Issue 68: 	Integer test causes floating point exceptions; fixed as suggested

## V4.0.8 (20181218)
### Changes

  - Build system changed to CMake

## V4.0.7 (20160331)
### Bugfixes

  - Issue 68: 	Assertion fails (i.e "abs(-3)>abs(2)")
  - untracked issue: cbrt function did not work properly
  - new functions: atan2, reminder, fmod

## V4.0.5 (20151120)

### Changes

  - New Noncomplex Functions:	cbrt  - Cubic root
                                hypot - Length of a 2d vector
                                pow   - Power function
  - New complex functions:      pow   - Power function
  - Value construction and assignment from int is supported again (removed
    when going from in 3.x to 4.x).

## V4.0.4 (20151015)

### Bugfixes

  - Issue 59, 60, 61, 63: Various segfaults/assertions for unexpected
                          input
  - Issue 55, 56, 57, 58: Various issued related to a failure to detect
                          missing brackets.

## V4.0.0 (20150622)

### API changes

  - removed value and variable constructors from integer types. There was
    some confusion about the extend of support for integers (see Issue
    #36). Internally muparserx is always using floating point values even
    when dealing with integer numbers. There is no point in the API
    pretending to have real integer support.

## V3.0.2 (20140531)

### Syntax rule changes

  - Semicolon removed as term separator (was not meant to be in the release)
  - postfix operator identifiers are searched only at locations that could
    contain such an operator. (This will prevent conflicts with variable names.)

### Bugfixes

  - untracked issue: Identifiers of uninitialized variables could be lost in
    error messages.
  - Issue 33: Value::operator+= and Value::operator-= do not work properly
              when used with complex values.

## V3.0.1 (20140527)

### Bugfixes

  - untracked issue: Index operator did not work properly when applied to non
                     variable types. The bug only occured when used together
                     with an assignment operator.

## V3.0.0 (20140525)

Warning: The library requires a C++11 compliant compiler!

### Syntax rule changes

  - Curly brackets removed from unit postfix operator identifiers. (I need them
    for on the fly array construction)
  - in place array construction like: {1,2,3} to create a row vector
  - Comma can no longer be used to separate terms in an expression.
  - '#' added for comments

### API Changes

  - C++11 features introduced in the code
  - Functions defining variables, constants, operators or functions will now
    throw an exception if a a token with a similar identifier already exists.
    Their API changed to take a managed pointer instead of a raw pointer.
  - Hooks for customizing error messages added; German translations added
  - Functions for undefining variables, constants, functions and operators
    added.
  - Functions for querying the presence of variables, constants, functions and
    operators added.

### Changes

  - added "zeros" function for creating matrices initialized to all zero added
  - added "eye" function for creating an idendity matrices
  - added "size" function for determining matrix dimensions
  - factorial operator added
  - floating point data type can now be selected with the "MUP_FLOAT_TYPE" macro
    in mpDefines.h

### Bugfixes

  - Issue 14: Precedence of Unary Operators
  - Issue 17: Wrong result on complex power
  - Issue 20: Library crash when " " is calculated
  - Issue 23: min, max and sum functions return values when called without parameters
  - Issue 26: bugfixes for "<<" and ">>" operators.
  - Issue 27: Querying multiple results of comma separated expressions did not work
              (multiple results are no longer supported)
  - Issue 31: m_nPosExpr incorrect value after Eval() or GetExprVar()
  - untracked issue: compiling with UNICODE did not work
  - untracked issue: Column number of matrices were not reported correctly
  - untracked issue: expressions ending with newline could not be evaluated

## V2.1.6 (20121221; Mayan calendar doomsday edition)

### Bugfixes

  - Issue 16: Wrong operator precedence. Some binary operators had incorrect
              precedence values.
  - untracked issue: "Unexpected variable" errors could report incorrect expression
                     positions

## V2.1.5 (20121102)

### Bugfixes

  - Issue 13: Unpredictable behaviour when using backslash character in strings;
              Fixed by adding support for more escape sequences ("\n", "\r", "\t",
              "\"", "\\")

## V2.1.4 (20121010)
Changes / Additions:
  - Added casting opertors to the Value class
  - Added project for qt creator

### Bugfixes

  - Issue 8: 	Crash on invalid expression in Release
  - Issue 11:	Roots of negative numbers computed incorrectly
  - untracked issue: Fixed a problem caused by changes in the behaviour of tellg in GCC 4.6

## V2.1.3 (20120715)
### Bugfixes

  - Issue 7: 	Memory leak in GetExprVar

## V2.1.2 (20120221)
### Changes

  - License changed to the BSD-2-Clause licence

### Bugfixes

  - Compiler warnings for gcc (gcc 4.3.4) fixed
  - Issue 4 fixed: 	memory exception in mpValReader.cpp

## V2.1.1 (20120201)
### Bugfixes

  - Complex power operations could introduce small imaginary values in the result
    even if both arguments were real numbers.
    (i.e. the result of -2^8 was something like "-8 + 9e-19i")

## V2.1.0 (20111016)
### Bugfixes

  - Issue 1: Assertion when using a function with multiple arguments
             in the same expression twice with different number of arguments.
             (Reference: http://code.google.com/p/muparserx/issues/detail?id=1)
  - Issue 2: DblValReader::IsValue broken for numbers at the end of the string

## V2.0.0 (20111009)

### Changes

- data type changed to a matrix type instead of a vector type
- Multidimensional index operator added
  old:
	"m[1][2] = 1"
  new:
	"m[1,2] = 1"

- internal change: type identifier for matrices is now 'm', formerly 'a' was used to
  indicate arrays. An arrays are now seen as subsets of matrices, there is no special
  type for arrays.

### Bugfixes

- Matrix addition and subtraction work properly now.

## V1.10.2 (20110911)
### Bugfixes

- Fix for changed behaviour of tellg in GCC 4.6.1. A Space is now appended
  to every expression in order to avoid problems.

## V1.10 (20110310)
Warning:
The API of this version is not backwards compatible and requires minor
changes to client code!

### Changes

- Static type checking removed entirely
  (All type checking must be made at runtime by the callbacks themself)
- Optimizer removed. The optimizer had only limited effect since it only
  implemented a very simple constant folding mechanism. It collided with
  the new if-then-else logic and had to go. It will probably be reintroduced
  in one of the next versions using a different implementation.
- Expressions can now span multiple lines. This only makes sense when used
  together with the assignment operator i.e.:

		a=1
		b=2
		c=3
		sin(a+b+c)

### Bugfixes

- Nested if-then-else did not work properly
- Sign operators extended to work with arrays
- Operators "==" and "!=" did not work properly for arrays
- Relational operators "<", ">", "<=", ">=" did not work for complex numbers
- GCC makefile was broken in V1.09
- complex multiplication did not work correctly;
  was:
	 (a+ib)(c+id)=>re=ac-bd;im=ad-bc
  instead of:
         (a+ib)(c+id)=>re=ac-bd;im=ad+bc
- Expressions with parameterless functions like a=foo() did not evaluate properly.

## V1.09 (20101120)
### Changes

- Performance increased by factor 4 due to introducing a simple memory pool for value items.
- C++ like if-then-else operator added ( "(a<b) ? c : d")

### Bugfixes

- Memory leak fixed which prevented operator and funtion items from beeing released.

## V1.08 (20100902)
### Changes

- Implicit creation of unknown variables at parser runtime is now possibe
  (i.e. expressions like "a=0"; with a beeing a undefined variable).
- Callbacks can now be organized in packages
- Callbacks split into a complex and a non complex package
- Complex power operator added

### Bugfixes

- Assignment operators did not work properly for complex values
- Complex sign operator fixed in order not to mess up 0 by
  multiplying it with -1 (-0 and 0 ar not the same according to
  IEEE754)

## V1.07 (20100818)
### Changes

- Parsing performance improved by 20 - 30 % due to removing unnecessary
  copy constructor calls when returning the final result.
- License changed from GPLv3 to LGPLv3
- Assignment to vector elements is now possible (i.e.: va[1]=9)

### Bugfixes

- The Value type could not properly handle matrices (vector of vector)
  uses the reverse polish notation of an expression for the evaluation.
- Error messages did not display the proper type id's when compiled
  with UNICODE support.

## V1.06 (20100710)
- Parsing performance improved by factor 2-3 due to a change which
  uses the reverse polish notation of an expression for the evaluation.

## V1.05 (20100530)
- The parser now handles the associativity of binary operators properly
- Parsing performance improved by factor 7 due to caching tokens
  once an expression is parsed. Successive evaluations will use
  the cached tokens instead of parsing from string again.

## V1.04 (20100516)
- Querying of expression variables implemented
- Bugfix for incorrect evaluation of expressions using the index
  operator added
- nil values removed
- Support for functions without parameters added
- UNICODE support added

## V1.03
- basic functions rewritten to complex valued functions
- Unit postfix operators added to the standard setup

## V1.02
- Index operator added
- addition/subtraction of vectors added

## V1.01
- Complex numbers added with support for basic binary operators
- Vector type added with support for basic operations (v*v, v+v)
- Variable class changed to take a pointer to a value class instead
  of base types like int or double.
