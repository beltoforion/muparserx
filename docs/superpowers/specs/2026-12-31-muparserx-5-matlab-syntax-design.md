# muparserx 5.0: new Eval interface and MATLAB-like matrix syntax

As of: 2026-12-31, based on: 4.0.14 (502f211)

Markers: **[D]** = decided in discussion, **[P]** = proposal by the author, please check while reading.

"Today" refers to version 4.0.14.

## Why

- The current matrix syntax is unsatisfactory. An arbitrary matrix cannot be written as a literal at all;
  `OprtCreateArray` explicitly blocks nested brackets.
- The `Eval` interface of the callbacks is unsatisfactory and allows only one result.
  Functions should be able to return several values.
- 5.0 is a major release. Everything incompatible belongs here.

## Goals

1. A single form of `Eval` that writes results directly to the value stack. **[D]**
2. Functions with multiple return values, called with `[q,r] = f(x)`. **[D]**
3. Matrix literals `[1,2;3,4]` and one-based access `A(1,2)`.
4. Ranges `1:5`, `A(1,:)`, `A(1:2,2:3)` and `end` as an index. **[D]**
5. Element-wise operators and functions.
6. The path to more MATLAB syntax stays open. **[D]**

Guiding rule for 6: Whatever has a different meaning in MATLAB than in 5.0 is an error in 5.0. An error can
become valid syntax later without changing the result of existing expressions.
Deliberate exceptions are listed under "Known differences".

## Non-goals

- Full MATLAB compatibility.
- Not in 5.0 but possible later, because it is an error both today and in 5.0: `[]`, `[~,i] = f(x)`, cell arrays.
- Linear algebra functions (`lu`, `qr`, `eig`, `svd`).

What must never happen: an expression from 4.x silently yields a different result in 5.0. Exceptions, all of
which must be named in the migration notes: comparisons with matrices, `A*2.*B` and `A'` with complex values
(see part 4), and cases that were already calculated incorrectly in 4.x.

## Constraints

- The minimum version is C++20, also for projects that include muparserx. **[D]** Today `CMakeLists.txt` sets
  `-std=c++17`, and so does `.clusterfuzzlite/build.sh`.
- At least the compilers of the CI are supported: GCC 11 (Ubuntu 22.04), Visual Studio 2022, current
  Apple Clang. Hence no modules and no `std::format`. **[P]**
- Existing code is not converted to C++20 style along the way. **[P]**

## Part 1: Eval

```cpp
class ICallback : public IToken
{
public:
    ICallback(ECmdCode code, const char_type* name, int argc = 1, int retc = 1);

    virtual void Eval(ptr_val_type* stack, int argc, int nret) = 0;
    int GetRetc() const;

protected:
    template<typename T>
    void Return(ptr_val_type* stack, int idx, const T& val);
};
```

- `stack[0..argc-1]` holds the arguments on entry, `stack[0..retc-1]` the results on exit. **[D]**
- The class defines in its constructor with `retc` how many values it returns at most. **[D]**
- `nret` is the number of values requested by the call: the number of targets in `[q,r] = f(x)`, otherwise 1.
  It is known at parse time, `1 <= nret <= retc` always holds. **[D]**
- The function must write at least `nret` values and may write up to `retc`. Simple functions ignore `nret`
  and always write all of them.
- The first value is the main value. Its meaning does not depend on `nret`. The only exception in 5.0 is
  `size`, because of MATLAB. **[D]**
- `argc` remains a parameter because there are functions with any number of arguments (`argc == -1` in the
  constructor).
- Operators (`IOprtBin`, `IOprtInfix`, `IOprtPostfix`) always return exactly one value. **[P]**
- The old signature is removed without replacement. Old user classes stay abstract and do not compile. **[D]**

Rules for `Return`:

- If there is a variable at the position, the **position** gets a fresh value. The variable itself is never
  written to.
- `val` may refer to the old content of the position, also to a matrix element in it. The new value must
  therefore be complete before the old one is released.
- As before, fresh values come from the `ValueCache` of the parser. The parser binds it to the callbacks after
  creating the RPN.

A result with 1x1 elements is always a scalar. `Return` enforces this for all operators and functions, including
user-defined ones. This was inconsistent in 4.x: `ones(1)` returned a scalar, `eye(1)` and `{5}` a matrix.
Limit: a 1x1 matrix created as a variable by the C++ program remains a matrix until it passes through a function
or an operator. **[P]**

Rule for implementations: read all arguments first, then write. The 74 existing implementations must be checked
for this one by one, plain search and replace is not enough.

Index operator: `stack[0]` is the indexed matrix, `stack[1..]` are the indices. Accessing `a_pArg[-1]` is no
longer necessary. For variables the operator still stores a reference to the element in `stack[0]`, so that
`A(1,1) = 5` works. It bypasses `Return` for this purpose.

Stack size: today `RPN::Add` assumes exactly one result per call. In future a call occupies `max(argc, retc)`
positions during evaluation. Afterwards only `stack[0]` counts, except in a multiple assignment.

In 5.0 only `size` needs the parameter `nret`. It is part of the signature so that `svd` or `eig` can later
respond differently depending on the number of targets, and functions without a fixed maximum (like `deal`) are
possible, without changing `Eval` again.

## Part 2: Multiple assignment

`[q,r] = f(x)`

- A `[` group is a target list if it is at the beginning of a statement (start of the expression or line) and
  the matching `]` is followed by `=`, but not by `==`. **[P]**
- Targets are plain variable names. Matrix elements as targets are an error in 5.0. **[P]**
- The right side is exactly one function call. `[a,b] = f(x)+1` is an error. **[P]**
- More targets than return values: error at parse time. Fewer targets: surplus values are discarded. **[D]**
- `[a] = f(x)` is allowed. Assignment is from left to right, in `[a,a]` the last value wins. **[P]**
- The value of the statement is the first return value. **[P]**
- The targets are written only after the function has finished. Hence `[a,b] = f(b,a)` uses the old values. **[P]**
- Unknown names behave as on the left of `=`: created if auto-create is enabled, otherwise an error. **[P]**

## Part 3: Syntax

### Literals

| Expression | Result |
|---|---|
| `[1,2,3]` | row vector |
| `[1;2;3]` | column vector |
| `[1,2;3,4]` | 2×2 matrix |
| `[5]` | scalar 5 |
| `[A,B]` / `[A;B]` | side by side / on top of each other |
| `[1,2;3]` | error `ecMATRIX_DIMENSION_MISMATCH` |
| `[]`, `[1,2;]`, `[1,2,]` | error **[P]** |

- As before, elements may be scalars of any type, and also matrices of matching size.
- `;` is allowed only directly inside `[ ]`, line breaks inside `[ ]` are an error. **[P]**
- `{` and `}` are always an error (`ecUNEXPECTED_CURLY_BRACKET`), in MATLAB they are cell arrays. **[D]**
- `[` starts a literal wherever a value is allowed. At the position of an index `[` is an error
  (`ecUNEXPECTED_SQR_BRACKET`). Note: today `noVAL` is not set after `]` and `}` and must be added there to
  distinguish both cases reliably.
- A matrix element never contains a matrix. `A(1,1) = [1,2,3]` is an error. **[P]**

### Spaces in literals

Spaces separate elements by the same rules as in MATLAB. **[D]** This applies directly inside `[ ]`, not within
parentheses in it, and also to the targets of a multiple assignment (`[r c] = size(A)`).

| Expression | Result |
|---|---|
| `[1 2;3 4]` | same as `[1,2;3,4]` |
| `[1 -2]`, `[a +b]` | two elements |
| `[1-2]`, `[1 - 2]`, `[1- 2]` | one element |
| `[a (1)]` | two elements |
| `[a(1)]` | one element, index |
| `[(1 -2)]`, `[f(1 -2)]` | one element |
| `[sin (1)]`, `[a ']` | error |

Named operators like `and` and `or` remain operators. To make `[a +b]` work in both packages, the complex package
gets the sign `+` it was missing.

### Index

This describes the MATLAB syntax `SetIndexStyle(idxPARENTHESES, 1)`, see "Changing the index syntax" for the default. All
examples in this document use it.

- `A(r,c)`, one-based, row first. `A(k)` counts column by column, so for vectors it simply counts the elements.
- `A[0,0]` is an error. If `[ ]` stayed valid, `A[1,1]` would silently return a different element. **[D]**
- An index is allowed wherever `[` is allowed as an index today, i.e. also `A'(1,2)` and `(A')(1,2)`. **[P]**
- The name decides between function call and index. `DefineFun` must therefore also reject names of existing
  variables and constants, today it only checks functions. **[P]**
- An unknown name in front of `(` is an error, also with auto-create and in `GetExprVar()`. Otherwise a mistyped
  function name would become a variable. **[P]**
- Index less than 1 or too large: `ecINDEX_OUT_OF_BOUNDS`, also in assignments. Matrices do not grow.
- More than two indices: `ecINDEX_DIMENSION`.
- The C++ API (`At(0,0)`) remains zero-based. **[D]**
- `end` is reserved outside of an index: it is not allowed as the name of a variable, constant, function or
  auto-created variable (`ecINVALID_NAME`). **[D]**

### Changing the index syntax

`SetIndexStyle(style, base)` defines the type of brackets (`idxPARENTHESES`, `idxBRACKETS`) and the first index
(0 or 1) for each parser. The default is `m[0,1]` starting at 0 as in version 4, `m(1,2)` starting at 1 corresponds
to MATLAB. **[D]** (Beta 1 still used the MATLAB syntax as the default.)

- The other type of brackets is an error.
- `end` and the positions returned by `max`, `min` and `sort` depend on the first index.
- **[D]** Copies of a parser take over the setting, changing it translates the expression again.

### Ranges

- `a:b` and `a:step:b` return a row vector. Precedence as in MATLAB: `1:n+1` is `1:(n+1)`. **[D]**
- Rounding errors are compensated, `0:0.1:0.3` has four elements.
- Empty ranges (`3:1`) and step size 0 are `ecEMPTY_MATRIX`, because there are no empty matrices. **[P]**
- A `:` belongs to the open `?` on the same bracket level, otherwise it is a range. Next to `? :` a range must be
  put in parentheses: `a ? (1:3) : 5`. **[P]**
- Vectors and matrices are allowed as an index: `v(2:4)`, `v([3 1])`, `A(1:2,:)`. A single `:` selects everything.
  The shape of the result follows MATLAB, `v(:)` is always a column.
- `end` is the last index of the innermost index, also in function calls: `v(min(end,2))`. **[D]**
- Reading several elements always yields a copy. For assigning to several elements see "Storage".

### Output

Today `ToString` writes matrices as `{{2, 1}; {2, 1}}`. In 5.0 this becomes `[2, 1; 2, 1]`, so that the output can
be used as input again. **[P]**

## Part 4: Element-wise calculations

- New: `.*`, `./`, `.^`, same precedence and associativity as `*`, `/`, `^`. **[P]**
  Both sides have the same size or one side is a scalar, otherwise `ecMATRIX_DIMENSION_MISMATCH`.
- In `2.*A`, `2./A` and `2.^A` the dot is a part of the operator, not of the number. `A*2.*B` therefore means
  `(A*2).*B` as in MATLAB, in 4.x it was `A*2.0*B`. **[P]**
- `+`, `-`, `*` and the signs work correctly with matrices in both packages. Today some of them only use the first
  column. `*` is always the matrix product; `column*column`, a scalar product in the non-complex package so far,
  becomes an error. **[D]**
- `A'` transposes and conjugates complex values, `A.'` transposes only. In 4.x `A'` did not conjugate. **[D]**
- `A+1`, `1-A` and `A/2` combine each element with the scalar. `2/A` and `A/B` remain errors. **[D]**
- `A^n` is the matrix power for square matrices and integers. Negative exponents use the inverse, `2^A` remains an
  error. **[D]**
- `==` and `!=` work element-wise if at least one side is a matrix and return a matrix of boolean values, with the
  same rules for the size. The same applies to `<`, `>`, `<=`, `>=`. **[P for these four]**
  The C++ comparison `operator==` still compares the whole matrix. Today it only takes the first column into
  account, this will be fixed.
- Mathematical functions with a single argument (`sin`, `exp`, `sqrt`, `abs`, ...) work element-wise on matrices in
  both packages (complex and non-complex). This includes `real`, `imag`, `conj` and `arg`. `norm(A)` is an error,
  see "Known differences". **[P]**
- All other scalar functions and operators report a type error for a matrix. Today `A^2` (4.x) and, in the
  non-complex package, `sin(A)` silently return 0.

### Boolean values

- `~x` is the logical not, for boolean values only. `~=` is the same as `!=`. **[D]**
- `&` and `|` combine boolean values too, element-wise for matrices. Integers are still combined bitwise, matrices
  of numbers are an error because MATLAB combines them logically. **[D]**
- `v(v>2)` selects the elements that match the condition. The mask must have exactly as many elements as `v`.
  If nothing matches, this is `ecEMPTY_MATRIX`. **[D]**
- `any(v)` and `all(v)` for vectors of boolean values, `sum(v>2)` counts. **[D]**

### Linear algebra

- `A\b` solves `A*x = b`, in addition there are `inv(A)` and `det(A)`. If `A` is not square, the least squares
  solution is returned. With a scalar on the left it is the element-wise division.
- The calculation uses the interface `ILinAlg` (`Solve` and `Det`, real and complex), which can be replaced with
  `ParserXBase::SetLinAlg`. Copies of a parser share the object, `nullptr` restores the built-in one.
- LU with pivoting and QR with column pivoting are built in, without dependencies. `mpLinAlgEigen.h` is an adapter
  for Eigen and is not compiled with muparserx.
- MATLAB only prints a warning for (nearly) singular matrices, here it is `ecSINGULAR_MATRIX`. As in MATLAB the
  limit is a reciprocal condition number below `eps`. **[D]**

### Storage

- A matrix stores real numbers, complex numbers or boolean values in packed form, column by column, with one type
  for the whole matrix. Matrices containing strings still use one `Value` per element.
- The type adapts to the content: `[true 5]` becomes `[1 5]`, a single complex number makes the whole matrix
  complex. Results without imaginary parts become real again. **[D]** `["a" 1]` remains mixed.
- `Value::At()` still returns a reference. For this purpose the matrix permanently changes to one `Value` per
  element. **[D]** Assignments in expressions do not invalidate such references as long as the size stays the same.
- `A(1,:) = [7 8]` and `v(v>2) = 0` change the variable at the positions of the elements. The shape must match, only
  the orientation of vectors does not matter. **[D]** If a condition matches nothing, assigning a single value
  changes nothing.

## Part 5: Functions

| Function | Returns | Rules |
|---|---|---|
| `[w,k] = max(v)`, `min(v)` | value, position | a vector, or single values as before: `max(1,2,3)`; the first position if there are several |
| `sum(v)` | sum | a vector, or single values as before **[D]** |
| `[s,k] = sort(v)` | sorted values, old positions | ascending, stable; the orientation of the vector is kept |
| `[g,u,v] = gcd(a,b)` | greatest common divisor and factors | integers; `g = u*a + v*b`, `g >= 0`, `gcd(0,0) = 0` |
| `s = size(A)`, `[r,c] = size(A)` | one target: row vector `[rows, columns]` as before; two targets: rows, columns | `retc = 2`, depends on `nret` |
| `[theta,r] = cart2pol(x,y)` | angle, radius | scalars; `theta = atan2(y,x)` |
| `[x,y] = pol2cart(theta,r)` | coordinates | scalars |

- Positions are one-based. **[P]**
- `max`, `min`, `sum` and `sort` report an error for matrices with several rows and columns, because MATLAB works
  column by column there. The same applies to `max(v,3)` with a vector. **[P]**

## Known differences from MATLAB

They remain so that ordinary formulas do not silently yield different results:

| Expression | muparserx | MATLAB |
|---|---|---|
| `2^3^2` | 512 | 64 |
| `6&3` | 2 (bitwise) | `true` |
| `norm(3)` | 9 (squared magnitude) | 3 (length) |
| `0==2<3` | `false`, `<` binds stronger than `==` | `true`, from left to right |

All four are ordinary operators and functions registered by packages. A future MATLAB package can define them
differently.

## Approaches

**Eval**

1. Return value `Value Eval(const ArgList&)`: the cleanest form, but only one result. Rejected.
2. Additional method next to the old `Eval`: existing functions remain unchanged, but there are two interfaces.
   Rejected, 5.0 is supposed to have only one form.
3. **Chosen:** one form that writes to the stack. All implementations and user functions must be converted.

**Matrix syntax**

1. Adding `{1,2;3,4}`: small and compatible, but a dead end on the way to MATLAB. Rejected.
2. Full MATLAB syntax in 5.0: considerably larger, especially submatrices as assignment targets. Rejected.
3. **Chosen:** MATLAB-like notation, anything ambiguous is an error.

## Order

The library works and is tested after each step.

1. Switch the build to C++20, then `Eval`, syntax unchanged. All existing tests pass with unchanged expressions and
   results.
2. Multiple return values in `ICallback`, `RPN` and the calculation of the stack size.
3. Literals `[ ]`, spaces as separators and multiple assignment. The index `A(1,2)`, `end`, `{ }` and the output
   belong to the same step, because `[ ]` would have two meanings otherwise.
4. Ranges, index with a vector, `:` and `end`.
5. Element-wise operators and functions.
6. New functions from part 5.
7. Version 5.0.0, changelog, Readme with migration notes, `sample/example.cpp`.

## Verification

- Tests run with `ParserTester` in `mpTest.cpp`. Expressions with `[ ]` and `{ }` are rewritten, in addition there
  is at least one test for each row of the tables above and a `ThrowTest` for each forbidden notation.
- Today `ParserTester` compares matrices without the number of columns and only by their real part. This will be
  made stricter before the new matrix tests. Matrix tests run with both packages.
- The old syntax (`{1,2,3}`, `A[0,0]`) is explicitly tested to be an error.
- Separate tests for `Return`: a variable as the first argument remains unchanged, `val` refers to the old position,
  more return values than arguments, call without arguments. In addition a run with AddressSanitizer.
- In 4.x `ones(3)` was compared with a column vector and only passed because the number of columns was not checked.
- The fuzzer in `.clusterfuzzlite` still builds.
- Measure the speed before and after step 1, `bench()` from `sample/example.cpp` is suitable. If it gets more than
  5 % slower on average, this is resolved before step 2. **[P]**

## Left to the implementer

- How the multiple assignment is represented in the RPN.
- Whether the command codes `cmIO`/`cmIC`/`cmCBO`/`cmCBC` are repurposed or replaced.
- Which existing error codes are used for new syntax errors, unless one is named above.
  New codes only if none fits.
- Principle: the smallest possible change, no side refactoring.
