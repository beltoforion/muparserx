# Migrating from version 4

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
  - `SetExpr` is now `Compile`. It returns a program, which is evaluated instead of the parser: replace `p.SetExpr("a+b"); p.Eval();` with `Program f = p.Compile("a+b"); f.Eval();`. Errors in the formula are already reported by `Compile`. A program does not notice when a variable is defined again or removed. `GetExprVar` needs the formula: `p.GetExprVar("a+b")`. `GetExpr` and `DumpRPN` are methods of the program.
  - Settings are passed to the constructor: replace `EnableOptimizer(false)` with `ParserX p({.optimize = false});` and `EnableAutoCreateVar(true)` with `ParserX p({.autoCreateVar = true});`.
  - Include `<muparserx/Parser.h>` instead of `mpParser.h` and link the CMake target `muparserx::muparserx`.
  - `string_type`, `char_type` and the macros `MUP_NAMESPACE_START`, `MUP_FLOAT_TYPE` and `MUP_INT_TYPE` were removed. Use `std::string`, `char` and `namespace mup`.
  - Wide strings are no longer supported, replace `_T("a")` with `"a"` and use UTF-8.
  - `end` is a reserved name and `not` is an operator. The names of functions and variables must be different, new functions are any, all, inv, det, sort, gcd, format, cart2pol, pol2cart, round, floor, ceil, fix, sign, mod, mean, prod, isnan, numel, median, var, std, erf, erfc, normpdf, normcdf, gamma, gammaln, log1p, expm1, rand, randn, randi, dot, cross, cumsum, find, linspace, isinf, nchoosek, lcm, bitxor, bitcmp, rem, angle, strlength, upper, lower and str2double.
  - Results with a single element are always scalars.
  - Matrices use packed storage. `matrix_type` is a class now, not a template. `GetArray()` is now `GetMatrix()` and `GetFunDef()` is `GetFun()`. `GetDim()` was removed, use `GetRows()` and `GetCols()`. `GetMatrix().At(row, col)` returns a copy of the element, use `Set(row, col, value)` for changing it. `GetMatrix().GetData<float_type>()` gives direct access to the numbers, column by column. `Value::At` still returns a reference, but the matrix can no longer be packed then.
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
