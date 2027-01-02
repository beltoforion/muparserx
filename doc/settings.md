# Settings of the parser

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
| `jit` | `nullptr` | [A just-in-time compiler](just-in-time-compiler.md) |
| `messages` | `messagesEnglish()` | [Language of the error messages](#language-of-the-error-messages) |
| `maxExpressionLength` | 9999 | Maximum length of an expression in bytes. Increase it only for trusted input. |
| `cse` | `true` | Calculate repeated parts of an expression only once |

C++ requires the order of this table.

## Language of the error messages

English, German and Spanish are included:

```cpp
ParserX p({.messages = messagesGerman()});   // or messagesSpanish()
```

For another language write a table with one text for each error code. The texts in [`src/ErrorMessages.cpp`](../src/ErrorMessages.cpp) are a good start:

```cpp
static constexpr ErrorMessage messagesFrench[] = {
    {ecMISSING_PARENS, "Parenthèse manquante."},
    {ecTOO_FEW_PARAMS, "Trop peu d'arguments pour la fonction \"$IDENT$\"."},
    // ...
};

ParserX p({.messages = messagesFrench});
```

Missing texts are English. `static_assert(IsComplete(messagesFrench));` reports them when compiling. The table must exist as long as the parser and its errors. Errors that do not come from a parser are always English, for example `parser.Eval().GetString()` if the result is a number.

## Descriptions of the functions

`GetDesc` returns an English description of each function. For another language write a table with the names of the functions:

```cpp
const std::map<std::string, std::string> french = {{"sin", "sin(x) - Retourne le sinus de x."}};

for (const auto &[name, fun] : parser.GetFun())
{
    const auto it = french.find(name);
    std::cout << (it != french.end() ? it->second : fun->AsICallback()->GetDesc()) << "\n";
}
```

## Using another linear algebra library

`A\b`, `inv`, `det` and `A^-1` work without other libraries. Specialized libraries solve large systems faster. The file `muparserx/LinAlgEigen.h` is an adapter for [Eigen](https://eigen.tuxfamily.org), for all other libraries implement the interface `ILinAlg`:

```cpp
#include <muparserx/Parser.h>
#include <muparserx/LinAlgEigen.h>   // requires Eigen, not used by muparserx itself

ParserX p({.linAlg = std::make_shared<LinAlgEigen>()});
```
