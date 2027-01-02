#!/bin/sh
# Installs both variants as shared libraries like a Linux distribution and uses them with CMake and pkg-config.
# Usage: package.sh <empty working directory>
set -eu
source=$(cd "$(dirname "$0")/../.." && pwd)
mkdir -p "$1"
work=$(cd "$1" && pwd)
prefix=$work/installed

fail() { echo "error: $1" >&2; exit 1; }

for variant in muparserx:OFF muparserxl:ON; do
    name=${variant%:*}
    cmake -S "$source" -B "$work/$name" -DCMAKE_BUILD_TYPE=Release -DBUILD_SHARED_LIBS=ON -DBUILD_EXAMPLES=OFF \
        -DBUILD_TESTS=OFF -DMUPARSERX_LONG_DOUBLE="${variant#*:}" -DCMAKE_INSTALL_PREFIX="$prefix" -DCMAKE_INSTALL_LIBDIR=lib
    cmake --build "$work/$name" --parallel 4

    # The package for programs contains the library only
    cmake --install "$work/$name" --component runtime --prefix "$work/runtime-$name"
    (cd "$work/runtime-$name" && find . ! -type d | grep -v "^./lib/lib$name\.so\.[0-9.]*$") && fail "unexpected files in runtime"

    cmake --install "$work/$name" --component runtime
    cmake --install "$work/$name" --component dev
done
cmake --install "$work/muparserx" --component sljit

# Test both variants after both are installed, they must not overwrite each other
for name in muparserx muparserxl; do
    cmake -S "$source/tests/install" -B "$work/use-$name" -DCMAKE_PREFIX_PATH="$prefix" -DMUPARSERX_PACKAGE=$name
    cmake --build "$work/use-$name"
    "$work/use-$name/install_test" || fail "$name with CMake"

    flags=$(PKG_CONFIG_PATH="$prefix/lib/pkgconfig" pkg-config --cflags --libs $name)
    # shellcheck disable=SC2086
    "${CXX:-c++}" -std=c++20 "$source/tests/install/main.cpp" $flags -o "$work/pkg-$name"
    LD_LIBRARY_PATH="$prefix/lib" "$work/pkg-$name" || fail "$name with pkg-config"
    LD_LIBRARY_PATH="$prefix/lib" ldd "$work/pkg-$name" | grep "lib$name\.so\.[0-9]*\.[0-9]* " || fail "SONAME of $name"
done
echo "Packaging test passed"
