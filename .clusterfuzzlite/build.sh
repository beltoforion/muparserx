#!/bin/bash -eu

cmake -B build -DBUILD_EXAMPLES=OFF -DBUILD_TESTS=OFF
cmake --build build --parallel

# Copy all fuzzer executables to $OUT/
$CXX $CXXFLAGS $LIB_FUZZING_ENGINE \
  .clusterfuzzlite/parser_fuzzer.cpp \
  -std=c++20 \
  -o $OUT/parser_fuzzer \
  -Iinclude \
  build/libmuparserx.a
