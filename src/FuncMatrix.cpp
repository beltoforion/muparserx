/** \file
    \brief Definition of functions for complex valued operations.

    <pre>
               __________                                 ____  ___
    _____  __ _\______   \_____ _______  ______ __________\   \/  /
    /     \|  |  \     ___/\__  \\_  __ \/  ___// __ \_  __ \     /
    |  Y Y  \  |  /    |     / __ \|  | \/\___ \\  ___/|  | \/     \
    |__|_|  /____/|____|    (____  /__|  /____  >\___  >__| /___/\  \
          \/                     \/           \/     \/           \_/

    muParserX - A C++ math parser library with array and string support
    Copyright (C) 2026, Ingo Berg
    All rights reserved.

    Redistribution and use in source and binary forms, with or without
    modification, are permitted provided that the following conditions are met:

    * Redistributions of source code must retain the above copyright notice,
    this list of conditions and the following disclaimer.
    * Redistributions in binary form must reproduce the above copyright notice,
    this list of conditions and the following disclaimer in the documentation
    and/or other materials provided with the distribution.

    THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND
    ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
    WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED.
    IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT,
    INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT
    NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
    PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
    WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
    ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
    POSSIBILITY OF SUCH DAMAGE.
    </pre>
    */
#include "muparserx/FuncMatrix.h"

//--- Standard includes ----------------------------------------------------
#include <climits>
#include <algorithm>
#include <cmath>
#include <cassert>
#include <complex>
#include <iostream>
#include <numbers>
#include <random>
#include <utility>
#include <vector>

//--- Parser framework -----------------------------------------------------
#include "muparserx/Value.h"
#include "muparserx/Error.h"
#include "muparserx/LinAlg.h"
#include "muparserx/ParserBase.h"

namespace mup
{

namespace
{
int ToMatrixDim(int_type v)
{
    if (v < 1)
        throw MatrixError("Invalid matrix dimensions");

    return static_cast<int>(std::min<int_type>(v, INT_MAX));
}

/** \brief Returns a random number, 0 is included and 1 is not. */
float_type Random(std::mt19937_64 &gen) { return (float_type)(gen() >> 11) * 0x1p-53; }

/** \brief Returns a normally distributed random number.

    std::normal_distribution depends on the standard library and has a state.
  */
float_type RandomNormal(std::mt19937_64 &gen)
{
    const float_type radius = std::sqrt(-2 * std::log(1 - Random(gen)));
    return radius * std::cos(2 * std::numbers::pi_v<float_type> * Random(gen));
}

/** \brief Create a matrix of random numbers.
      \param stack The dimensions of the matrix
  */
template <typename TRandom>
matrix_type RandomMatrix(const ICallback &fun, const ptr_val_type *stack, int argc, std::mt19937_64 &gen,
                         TRandom random)
{
    if (argc > 2)
        throw ParserError(ErrorContext(ecINVALID_NUMBER_OF_PARAMETERS, fun.GetExprPos(), fun.GetIdent()));

    const int_type m = (argc == 0) ? 1 : stack[0]->GetInteger(), n = (argc < 2) ? m : stack[1]->GetInteger();
    matrix_type mat(ToMatrixDim(m), ToMatrixDim(n), 0.0);
    std::generate_n(mat.GetData<float_type>(), mat.GetRows() * mat.GetCols(), [&]() { return random(gen); });
    return mat;
}
} // namespace

//-----------------------------------------------------------------------
//
//  class FunMatrixOnes
//
//-----------------------------------------------------------------------

FunMatrixOnes::FunMatrixOnes()
    : ICallback(cmFUNC, "ones", -1)
{}

//-----------------------------------------------------------------------
FunMatrixOnes::~FunMatrixOnes() {}

//-----------------------------------------------------------------------
void FunMatrixOnes::Eval(ptr_val_type *stack, int argc, int /*nret*/)
{
    if (argc < 1 || argc > 2)
    {
        ErrorContext err;
        err.Errc = ecINVALID_NUMBER_OF_PARAMETERS;
        err.Arg = argc;
        err.Ident = GetIdent();
        throw ParserError(err);
    }

    int_type m = stack[0]->GetInteger(), n = (argc == 1) ? m : stack[1]->GetInteger();

    if (m == n && n == 1)
    {
        Return(stack, 0, 1.0); // unboxing of 1x1 matrices
    }
    else
    {
        Return(stack, 0, matrix_type(ToMatrixDim(m), ToMatrixDim(n), 1.0));
    }
}

//-----------------------------------------------------------------------
const char *FunMatrixOnes::GetDesc() const { return "ones(m [, n]) - Returns a matrix whose elements are all 1."; }

//-----------------------------------------------------------------------
IToken *FunMatrixOnes::Clone() const { return new FunMatrixOnes(*this); }

//-----------------------------------------------------------------------
//
//  class FunMatrixZeros
//
//-----------------------------------------------------------------------

FunMatrixZeros::FunMatrixZeros()
    : ICallback(cmFUNC, "zeros", -1)
{}

//-----------------------------------------------------------------------
FunMatrixZeros::~FunMatrixZeros() {}

//-----------------------------------------------------------------------
void FunMatrixZeros::Eval(ptr_val_type *stack, int argc, int /*nret*/)
{
    if (argc < 1 || argc > 2)
    {
        ErrorContext err;
        err.Errc = ecINVALID_NUMBER_OF_PARAMETERS;
        err.Arg = argc;
        err.Ident = GetIdent();
        throw ParserError(err);
    }

    int_type m = stack[0]->GetInteger(), n = (argc == 1) ? m : stack[1]->GetInteger();

    if (m == n && n == 1)
    {
        Return(stack, 0, 0.0); // unboxing of 1x1 matrices
    }
    else
    {
        Return(stack, 0, matrix_type(ToMatrixDim(m), ToMatrixDim(n), 0.0));
    }
}

//-----------------------------------------------------------------------
const char *FunMatrixZeros::GetDesc() const { return "zeros(m [, n]) - Returns a matrix whose elements are all 0."; }

//-----------------------------------------------------------------------
IToken *FunMatrixZeros::Clone() const { return new FunMatrixZeros(*this); }

//-----------------------------------------------------------------------
//
//  class FunMatrixEye
//
//-----------------------------------------------------------------------

FunMatrixEye::FunMatrixEye()
    : ICallback(cmFUNC, "eye", -1)
{}

//-----------------------------------------------------------------------
FunMatrixEye::~FunMatrixEye() {}

//-----------------------------------------------------------------------
void FunMatrixEye::Eval(ptr_val_type *stack, int argc, int /*nret*/)
{
    if (argc < 1 || argc > 2)
    {
        ErrorContext err;
        err.Errc = ecINVALID_NUMBER_OF_PARAMETERS;
        err.Arg = argc;
        err.Ident = GetIdent();
        throw ParserError(err);
    }

    int_type m = stack[0]->GetInteger();
    int_type n = (argc == 1) ? m : stack[1]->GetInteger();

    matrix_type eye(ToMatrixDim(m), ToMatrixDim(n), 0.0);

    for (int i = 0; i < std::min(m, n); ++i)
    {
        eye.Set(i, i, Value(1.0));
    }

    Return(stack, 0, eye);
}

//-----------------------------------------------------------------------
const char *FunMatrixEye::GetDesc() const
{
    return "eye(m [, n]) - Returns a matrix with ones on its diagonal and zeros elsewhere.";
}

//-----------------------------------------------------------------------
IToken *FunMatrixEye::Clone() const { return new FunMatrixEye(*this); }

//-----------------------------------------------------------------------
//
//  class FunMatrixRand
//
//-----------------------------------------------------------------------

FunMatrixRand::FunMatrixRand()
    : ICallback(cmFUNC, "rand", -1)
{
    AddFlags(IToken::flVOLATILE);
}

//-----------------------------------------------------------------------
void FunMatrixRand::Eval(ptr_val_type *stack, int argc, int /*nret*/)
{
    if (argc == 0)
        Return(stack, 0, Random(GetParent()->GetRandomGenerator()));
    else
        Return(stack, 0, RandomMatrix(*this, stack, argc, GetParent()->GetRandomGenerator(), Random));
}

//-----------------------------------------------------------------------
const char *FunMatrixRand::GetDesc() const
{
    return "rand(), rand(m [, n]) - Returns a random number between 0 and 1 or a matrix of random numbers.";
}

//-----------------------------------------------------------------------
IToken *FunMatrixRand::Clone() const { return new FunMatrixRand(*this); }

//-----------------------------------------------------------------------
//
// class FunMatrixRandn
//
//-----------------------------------------------------------------------

FunMatrixRandn::FunMatrixRandn()
    : ICallback(cmFUNC, "randn", -1)
{
    AddFlags(IToken::flVOLATILE);
}

//-----------------------------------------------------------------------
void FunMatrixRandn::Eval(ptr_val_type *stack, int argc, int /*nret*/)
{
    if (argc == 0)
        Return(stack, 0, RandomNormal(GetParent()->GetRandomGenerator()));
    else
        Return(stack, 0, RandomMatrix(*this, stack, argc, GetParent()->GetRandomGenerator(), RandomNormal));
}

//-----------------------------------------------------------------------
const char *FunMatrixRandn::GetDesc() const
{
    return "randn(), randn(m [, n]) - Returns a normally distributed random number with the mean value 0 and the "
           "standard deviation 1 or a matrix of them.";
}

//-----------------------------------------------------------------------
IToken *FunMatrixRandn::Clone() const { return new FunMatrixRandn(*this); }

//-----------------------------------------------------------------------
//
// class FunMatrixRandi
//
//-----------------------------------------------------------------------

FunMatrixRandi::FunMatrixRandi()
    : ICallback(cmFUNC, "randi", -1)
{
    AddFlags(IToken::flVOLATILE);
}

//-----------------------------------------------------------------------
void FunMatrixRandi::Eval(ptr_val_type *stack, int argc, int /*nret*/)
{
    if (argc < 1)
        throw ParserError(ErrorContext(ecTOO_FEW_PARAMS, GetExprPos(), GetIdent()));

    // Either the largest number or both limits
    int_type first = 1, last;
    if (stack[0]->IsMatrix())
    {
        const matrix_type &limits = stack[0]->GetMatrix();
        if (limits.GetRows() * limits.GetCols() != 2)
            throw ParserError(ErrorContext(ecINVALID_PARAMETER, GetExprPos(), GetIdent(), 'm', 'i', 1));

        first = limits.At(0, 0).GetInteger();
        last = limits.At(limits.GetRows() - 1, limits.GetCols() - 1).GetInteger();
    }
    else
        last = stack[0]->GetInteger();

    if (first > last)
        throw ParserError(ErrorContext(ecINVALID_PARAMETER, GetExprPos(), GetIdent(), 'i', 'i', 1));

    const auto random = [first, num = (float_type)last - first + 1](std::mt19937_64 &gen) {
        return first + std::floor(Random(gen) * num);
    };
    Return(stack, 0, RandomMatrix(*this, stack + 1, argc - 1, GetParent()->GetRandomGenerator(), random));
}

//-----------------------------------------------------------------------
const char *FunMatrixRandi::GetDesc() const
{
    return "randi(k [, m [, n]]), randi([a b] [, m [, n]]) - Returns a random integer from 1 to k or from a to b or a "
           "matrix of them.";
}

//-----------------------------------------------------------------------
IToken *FunMatrixRandi::Clone() const { return new FunMatrixRandi(*this); }

//-----------------------------------------------------------------------
//
//  class FunMatrixSize
//
//-----------------------------------------------------------------------

FunMatrixSize::FunMatrixSize()
    : ICallback(cmFUNC, "size", -1, 2)
{}

//-----------------------------------------------------------------------
FunMatrixSize::~FunMatrixSize() {}

//-----------------------------------------------------------------------
void FunMatrixSize::Eval(ptr_val_type *stack, int argc, int nret)
{
    if (argc != 1)
    {
        ErrorContext err;
        err.Errc = ecINVALID_NUMBER_OF_PARAMETERS;
        err.Arg = argc;
        err.Ident = GetIdent();
        throw ParserError(err);
    }

    float_type rows = (float_type)stack[0]->GetRows();
    float_type cols = (float_type)stack[0]->GetCols();
    if (nret == 2)
    {
        // [r,c] = size(m)
        Return(stack, 0, rows);
        Return(stack, 1, cols);
        return;
    }

    Return(stack, 0, matrix_type(1, 2, std::vector<float_type>{rows, cols}));
}

//-----------------------------------------------------------------------
const char *FunMatrixSize::GetDesc() const
{
    return "size(x), [m, n] = size(x) - Returns the number of rows and columns.";
}

//-----------------------------------------------------------------------
IToken *FunMatrixSize::Clone() const { return new FunMatrixSize(*this); }

//-----------------------------------------------------------------------
//
//  class FunMatrixSort
//
//-----------------------------------------------------------------------

FunMatrixSort::FunMatrixSort()
    : ICallback(cmFUNC, "sort", 1, 2)
{}

//-----------------------------------------------------------------------
void FunMatrixSort::Eval(ptr_val_type *stack, int argc, int nret)
{
    if (EvalColumnwise(stack, argc, nret))
        return;

    const int rows = stack[0]->GetRows(), cols = stack[0]->GetCols();

    // Values and their original position
    std::vector<std::pair<float_type, int>> elems;
    for (int i = 0; i < rows * cols; ++i)
    {
        const Value elem = !stack[0]->IsMatrix() ? Value(*stack[0]) : stack[0]->GetMatrix().At(i % rows, i / rows);
        if (!elem.IsNonComplexScalar())
            throw ParserError(ErrorContext(ecTYPE_CONFLICT_FUN, GetExprPos(), GetIdent(), elem.GetType(), 'f', 1));

        elems.push_back({elem.GetFloat(), i + GetParent()->GetOptions().indexBase});
    }

    // Nan goes to the end
    std::stable_sort(elems.begin(), elems.end(), [](const auto &a, const auto &b) {
        return a.first < b.first || (std::isnan(b.first) && !std::isnan(a.first));
    });

    std::vector<float_type> sorted, pos;
    for (const auto &elem : elems)
    {
        sorted.push_back(elem.first);
        pos.push_back((float_type)elem.second);
    }

    Return(stack, 0, matrix_type(rows, cols, std::move(sorted)));
    if (nret > 1)
        Return(stack, 1, matrix_type(rows, cols, std::move(pos)));
}

//-----------------------------------------------------------------------
const char *FunMatrixSort::GetDesc() const
{
    return "sort(v), [s, k] = sort(v) - Returns the sorted elements of a vector and their original positions.";
}

//-----------------------------------------------------------------------
IToken *FunMatrixSort::Clone() const { return new FunMatrixSort(*this); }

//-----------------------------------------------------------------------
//
//  class FunMatrixFind
//
//-----------------------------------------------------------------------

FunMatrixFind::FunMatrixFind()
    : ICallback(cmFUNC, "find", 1, 2)
{}

//-----------------------------------------------------------------------
void FunMatrixFind::Eval(ptr_val_type *stack, int /*argc*/, int nret)
{
    const int rows = stack[0]->GetRows(), cols = stack[0]->GetCols();
    const int base = GetParent()->GetOptions().indexBase;

    // Position when counting by columns or row and column
    std::vector<float_type> pos, col;
    for (int i = 0; i < rows * cols; ++i)
    {
        const Value elem = !stack[0]->IsMatrix() ? Value(*stack[0]) : stack[0]->GetMatrix().At(i % rows, i / rows);
        if (!elem.IsScalarOrBool())
            throw ParserError(ErrorContext(ecTYPE_CONFLICT_FUN, GetExprPos(), GetIdent(), elem.GetType(), 'f', 1));

        if (elem.GetComplex() == cmplx_type(0))
            continue;

        pos.push_back((float_type)(base + ((nret > 1) ? i % rows : i)));
        col.push_back((float_type)(base + i / rows));
    }

    const int num = (int)pos.size();
    if (num == 0)
        throw ParserError(ErrorContext(ecEMPTY_MATRIX));

    // The result is a row if the argument is one
    const int resRows = (rows == 1) ? 1 : num, resCols = (rows == 1) ? num : 1;
    Return(stack, 0, matrix_type(resRows, resCols, std::move(pos)));
    if (nret > 1)
        Return(stack, 1, matrix_type(resRows, resCols, std::move(col)));
}

//-----------------------------------------------------------------------
const char *FunMatrixFind::GetDesc() const
{
    return "find(v), [r, c] = find(A) - Returns the positions of all elements that are true or not zero.";
}

//-----------------------------------------------------------------------
IToken *FunMatrixFind::Clone() const { return new FunMatrixFind(*this); }

//-----------------------------------------------------------------------
//
//  class FunMatrixLinspace
//
//-----------------------------------------------------------------------

FunMatrixLinspace::FunMatrixLinspace()
    : ICallback(cmFUNC, "linspace", -1)
{}

//-----------------------------------------------------------------------
void FunMatrixLinspace::Eval(ptr_val_type *stack, int argc, int /*nret*/)
{
    if (argc < 2 || argc > 3)
        throw ParserError(ErrorContext(ecINVALID_NUMBER_OF_PARAMETERS, GetExprPos(), GetIdent()));

    for (int i = 0; i < argc; ++i)
    {
        if (!stack[i]->IsNonComplexScalar())
            throw ParserError(
                ErrorContext(ecTYPE_CONFLICT_FUN, GetExprPos(), GetIdent(), stack[i]->GetType(), 'f', i + 1));
    }

    const float_type first = stack[0]->GetFloat(), last = stack[1]->GetFloat();
    const int num = (argc == 3) ? ToMatrixDim(stack[2]->GetInteger()) : 100;

    // The last element is exact
    std::vector<float_type> elems(num, last);
    for (int i = 0; i < num - 1; ++i)
        elems[i] = first + (last - first) * i / (num - 1);

    Return(stack, 0, matrix_type(1, num, std::move(elems)));
}

//-----------------------------------------------------------------------
const char *FunMatrixLinspace::GetDesc() const
{
    return "linspace(a, b [, n]) - Returns n evenly spaced numbers from a to b, 100 by default.";
}

//-----------------------------------------------------------------------
IToken *FunMatrixLinspace::Clone() const { return new FunMatrixLinspace(*this); }

//-----------------------------------------------------------------------
//
//  class FunMatrixInv
//
//-----------------------------------------------------------------------

FunMatrixInv::FunMatrixInv()
    : ICallback(cmFUNC, "inv", 1)
{}

//-----------------------------------------------------------------------
void FunMatrixInv::Eval(ptr_val_type *stack, int /*argc*/, int /*nret*/)
{
    Return(stack, 0, LinInverse(*GetParent()->GetOptions().linAlg, *stack[0]));
}

//-----------------------------------------------------------------------
const char *FunMatrixInv::GetDesc() const { return "inv(A) - Returns the inverse of a square matrix."; }

//-----------------------------------------------------------------------
IToken *FunMatrixInv::Clone() const { return new FunMatrixInv(*this); }

//-----------------------------------------------------------------------
//
//  class FunMatrixDet
//
//-----------------------------------------------------------------------

FunMatrixDet::FunMatrixDet()
    : ICallback(cmFUNC, "det", 1)
{}

//-----------------------------------------------------------------------
void FunMatrixDet::Eval(ptr_val_type *stack, int /*argc*/, int /*nret*/)
{
    Return(stack, 0, LinDet(*GetParent()->GetOptions().linAlg, *stack[0]));
}

//-----------------------------------------------------------------------
const char *FunMatrixDet::GetDesc() const { return "det(A) - Returns the determinant of a square matrix."; }

//-----------------------------------------------------------------------
IToken *FunMatrixDet::Clone() const { return new FunMatrixDet(*this); }

} // namespace mup
