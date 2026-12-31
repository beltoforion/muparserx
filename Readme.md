![muparserx - A C++ library that evaluates mathematical expressions at runtime](doc/muparserx5.jpg)

[![Build](https://github.com/beltoforion/muparserx/actions/workflows/basic.yml/badge.svg)](https://github.com/beltoforion/muparserx/actions/workflows/basic.yml)
[![GitHub issues](https://img.shields.io/github/issues/beltoforion/muparserx.svg?maxAge=360)](https://github.com/beltoforion/muparserx/issues)
[![Packaging status](https://repology.org/badge/tiny-repos/muparserx.svg)](https://repology.org/project/muparserx/versions)

muparserx 5
===========

muparserx is a C++20 library for evaluating mathematical expressions with real and complex numbers, matrices, strings and boolean values. The matrix syntax follows MATLAB.

| Expression | Result | |
|---|---|---|
| `[1 2;3 4] * [5;6]` | `[17; 39]` | Matrices |
| `[2 1;1 3] \ [3;5]` | `[0.8; 1.4]` | Linear systems |
| `sum((1:100).^2)` | `338350` | Ranges and element-wise operators |
| `[w,k] = max([3 9 4])` | `w=9`, `k=1` | Multiple return values |
| `format("%d: %.2f", 1, 2.5)` | `1: 2.50` | Formatted text |

**Version 5 is a beta.** The current one is [v5.0.0-beta2](https://github.com/beltoforion/muparserx/releases/tag/v5.0.0-beta2). Is something missing, or does an expression no longer work? Please [open an issue](https://github.com/beltoforion/muparserx/issues), the syntax can still be changed before the release.

## Getting started

```cpp
#include <muparserx/Parser.h>
#include <iostream>

int main()
{
    mup::Value x = 2.0;
    mup::ParserX parser;
    parser.DefineVar("x", mup::Variable(&x));
    parser.SetExpr("sin(x)^2 + [1 2 3][0]");
    std::cout << parser.Eval() << "\n";
}
```

Add the library to your CMake project:

```cmake
include(FetchContent)
FetchContent_Declare(muparserx
    GIT_REPOSITORY https://github.com/beltoforion/muparserx.git
    GIT_TAG v5.0.0-beta2)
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

## Documentation

- [Documentation of version 5](https://beltoforion.de/en/muparserx/5.x)
- [Migrating from version 4](CHANGELOG.md#migrating-from-version-4). Expressions with matrices, your own callbacks and the build of your project have to be adapted.
- [Changelog](CHANGELOG.md)

## Version 4

Version 4 is no longer maintained. The last release is [4.0.14](https://github.com/beltoforion/muparserx/releases/tag/v4.0.14), its source code is on the branch [release/4.x](https://github.com/beltoforion/muparserx/tree/release/4.x). In our benchmark, version 5 needs about 30 % less time for evaluating an expression and about 15 % less for reading it.

## License

muparserx is distributed under the [BSD 2-Clause License](LICENSE). Copyright (C) 2026 Ingo Berg, with contributions by [Martin Rotter](https://github.com/martinrotter), [Josh Blum](https://github.com/guruofquality) and others.
