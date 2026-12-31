![muparserx - A C++ library that evaluates mathematical expressions at runtime](doc/muparserx5.jpg)

[![GitHub issues](https://img.shields.io/github/issues/beltoforion/muparserx.svg?maxAge=360)](https://github.com/beltoforion/muparserx/issues)
[![Version](https://img.shields.io/github/release/beltoforion/muparserx.svg?maxAge=360)](https://github.com/beltoforion/muparserx/blob/master/CHANGELOG)
[![Packaging status](https://repology.org/badge/tiny-repos/muparserx.svg)](https://repology.org/project/muparserx/versions)
<!-- [![License](https://img.shields.io/github/license/beltoforion/muparserx.svg?maxAge=360000)](https://github.com/beltoforion/muparserx/blob/master/License.md) -->

muparserx 5 is coming
===========================

Version 5 brings the matrix syntax of MATLAB to muparserx. A beta is available: [v5.0.0-beta2](https://github.com/beltoforion/muparserx/releases/tag/v5.0.0-beta2). Development continues on the branch [muparserx5](https://github.com/beltoforion/muparserx/tree/muparserx5), see also the [documentation](https://beltoforion.de/en/muparserx/5.x).

| Expression | Result | |
|---|---|---|
| `[1 2;3 4] * [5;6]` | `[17; 39]` | Matrices |
| `[2 1;1 3] \ [3;5]` | `[0.8; 1.4]` | Linear systems |
| `sum((1:100).^2)` | `338350` | Ranges and element-wise operators |
| `[w,k] = max([3 9 4])` | `w=9`, `k=1` | Multiple return values |
| `format("%d: %.2f", 1, 2.5)` | `1: 2.50` | Formatted text |

- **Faster:** In our benchmark, evaluating an expression took about 30 % less time than with version 4.0.14 and reading it about 14 % less.
- **Not compatible:** Expressions with matrices and your own callbacks have to be adapted, see [Migrating from version 4](#migrating-from-version-4). C++20 is required.
- **Do you prefer the index of MATLAB?** `parser.SetIndexStyle(idxPARENTHESES, 1)` selects `m(1,2)` instead of `m[0,1]`.

Is something missing, or does an expression no longer work? Please [open an issue](https://github.com/beltoforion/muparserx/issues), the syntax can still be changed before the release.

**Version 4 is no longer maintained.** The last release is [4.0.14](https://github.com/beltoforion/muparserx/releases/tag/v4.0.14), its source code is on the branch [release/4.x](https://github.com/beltoforion/muparserx/tree/release/4.x).


V5.0.0 (beta 2, 20261231)
------------------
Changes since beta 1:
  - The index is `m[0,1]` by default, like in version 4. Beta 1 used `m(1,2)`. Call `SetIndexStyle(idxPARENTHESES, 1)` for the syntax of MATLAB.
  - All files were renamed: `mpParser.h` is now `muparserx/Parser.h`, `mpValue.h` is `muparserx/Value.h`.
  - CMake exports the target `muparserx::muparserx` instead of the variables `muparserx_LIBRARIES` and `muparserx_INCLUDE_DIRS`. FetchContent and add_subdirectory are supported.
  - The tests are a separate program and no longer a part of the library
  - Wide strings were removed (`USE_WIDE_STRING` and the macro `_T`). Strings are encoded in UTF-8.
  - `strlen` counts characters, not bytes: `strlen("ä")` is 1
  - The german error messages are always available: `ParserX::ResetErrorMessageProvider(new ParserMessageProviderGerman)`
  - Error codes are a scoped enum. Use `(int)e.GetCode()` for the number of an error.
  - `(int)` returned a wrong value for numbers beyond 64 bit, i.e. `(int)1e300`

Changes:
  - Matrix syntax follows MATLAB:
    - Matrix literals use square brackets, rows are separated by semicolons: `[1,2;3,4]` or `[1 2;3 4]`
    - Matrices can be combined: `[A,B]` and `[A;B]`
    - The index operator is still `A[0,1]`. `A[k]` counts the elements column by column.
    - The syntax of the index can be changed: `parser.SetIndexStyle(idxPARENTHESES, 1)` selects `m(1,2)` like in MATLAB. `end` and the positions returned by max, min and sort depend on the first index too. Ranges still include the last value: `v[0:2]` has three elements.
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

Bugfixes:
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
| `5 k`, `(a)k` | `5k`, `a*1k` | The prefixes n, u, m, k, M and G are a part of the number and no longer operators. Their names can be used for variables. `ParserX p(pckALL_COMPLEX & ~pckUNIT)` turns the prefixes off. |
| `va*vb` | `va'*vb` | Scalar product of two column vectors, only affects the non-complex package. |
| `A*2.*B` | `A*2.0*B` | "2.*B" is the new operator ".*" now. This does not raise an error! |
| `A'` | `A.'` | Only for complex values: `A'` yields the complex conjugate now. This does not raise an error! |
| `A==B` | - | Returns a matrix of boolean values now instead of a single value. |
| `{true,5}` | `[1,5]` | Boolean values in a matrix with numbers become numbers. This does not raise an error! |

  - Include `<muparserx/Parser.h>` instead of `mpParser.h` and link the CMake target `muparserx::muparserx`.
  - Wide strings are no longer supported, replace `_T("a")` with `"a"` and use UTF-8.
  - `end` is a reserved name. The names of functions and variables must be different, new functions are any, all, inv, det, sort, gcd, format, cart2pol and pol2cart.
  - Results with a single element are always scalars.
  - Matrices use packed storage. `matrix_type` is a class now, not a template. `GetArray().At(row, col)` returns a copy of the element, use `Set(row, col, value)` for changing it. `GetArray().GetData<float_type>()` gives direct access to the numbers, column by column. `Value::At` still returns a reference, but the matrix can no longer be packed then.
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

### Using another linear algebra library

`A\b`, `inv`, `det` and `A^-1` work without other libraries. Specialized libraries solve large systems faster. The file `mpLinAlgEigen.h` is an adapter for [Eigen](https://eigen.tuxfamily.org), for all other libraries implement the interface `ILinAlg`:

```cpp
#include <muparserx/Parser.h>
#include <muparserx/LinAlgEigen.h>   // requires Eigen, not used by muparserx itself

ParserX p;
p.SetLinAlg(std::make_shared<LinAlgEigen>());
```

V4.0.14 (20261231)
------------------
Bugfixes:
  - Security: Integer overflow when computing the size of large matrices led to out-of-bounds memory access and crashes; affected eye, ones, zeros and matrix multiplication
  - Matrix dimensions and matrix indices exceeding the 32 bit integer range were silently truncated
  - Multiplying a matrix with an empty matrix, i.e. zeros(2,2)*zeros(0), crashed
  - Issue 108: Binary numbers with 32 digits are now read as unsigned values, just like hex numbers (0b11111111111111111111111111111111 is 4294967295 instead of -1)
  - Issue 123: Removed the non existing operator "xor" from the documentation
  - Issue 125: The class names FunSin and FunTan were mixed up
  - Issue 130: Copying and destroying copies of the same parser in multiple threads could crash (reference counter was not thread safe)
  - Issue 134: Postfix and infix operators starting with the name of another operator (i.e. "m" and "mm") were not recognized

Changes:
  - eye, ones and zeros now raise a ParserError (ecMATRIX_DIMENSION_MISMATCH) if a dimension is smaller than 1 or if the matrix is too large. This includes zeros(0), which used to return an empty matrix.
  - CMake 3.17 is now the minimum required CMake version
  - added fuzzing with ClusterFuzzLite

V4.0.13 (20230307)
------------------
Bugfixes:
  - untracked Issue: Wide string build on windows was broken due to a typo introduced in 4.0.12.
  
V4.0.12 (20230304)
------------------
Bugfixes:
  - Issue 116: Changed implementation of parsing double values to fix #116 on Mac.
  - Issue 115: String constants starting woth "or" confused with operator during parsing step
  - Issue 117: Equals operator behavior inconsistent when checking boolean values. (no type check) 
  
Changes:
  - C++17 is now the minimum required C++ version to compile the code
  - added a wide string option to cmake (USE_WIDE_STRING)
  - removed compatibility fixes for older compilers (mostly MSVC)
  - fixed compiler warnings 

V4.0.11 (20211123)
------------------
Bugfixes:
  - Issue 112:  Compilation issue due to an invalid header file name
 
V4.0.10 (20211122)
------------------
Bugfixes:
  - Issue 107:  Complex multiplication-assignment did not work correctly
  - Issue 110:  Short evaluation for binary operators added (thanks to user egyptyu)
  
V4.0.9 (20200619)
-----------------
Changes:
  - Copied unit tests from muparser (no new failures)
  - Introduced a maximum expression length of 10000
  - Expressions will be checked for non printable characters
  
Bugfixes:
  - Issue 68: 	Integer test causes floating point exceptions; fixed as suggested

V4.0.8 (20181218)
-----------------
Changes:
  - Build system changed to CMake

V4.0.7 (20160331)
-----------------
Bugfixes:
  - Issue 68: 	Assertion fails (i.e "abs(-3)>abs(2)")
  - untracked issue: cbrt function did not work properly
  - new functions: atan2, reminder, fmod


