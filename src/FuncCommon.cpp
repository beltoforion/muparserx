/*
               __________                                 ____  ___
    _____  __ _\______   \_____ _______  ______ __________\   \/  /
   /     \|  |  \     ___/\__  \\_  __ \/  ___// __ \_  __ \     /
  |  Y Y  \  |  /    |     / __ \|  | \/\___ \\  ___/|  | \/     \
  |__|_|  /____/|____|    (____  /__|  /____  >\___  >__| /___/\  \
        \/                     \/           \/     \/           \_/
                                       Copyright (C) 2026 Ingo Berg
                                       All rights reserved.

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
*/
#include "muparserx/FuncCommon.h"

#include <algorithm>
#include <cassert>
#include <cmath>
#include <complex>
#include <functional>
#include <limits>
#include <string>
#include <utility>
#include <vector>
#include <iostream>

#include "muparserx/Value.h"
#include "muparserx/ParserBase.h"

namespace mup
{

//------------------------------------------------------------------------------
//
// FunParserID
//
//------------------------------------------------------------------------------

FunParserID::FunParserID()
    : ICallback(cmFUNC, "parserid", 0)
{}

//------------------------------------------------------------------------------
void FunParserID::Eval(ptr_val_type *stack, int /*a_iArgc*/, int /*nret*/)
{
    std::string sVer = "muParserX V" + GetParent()->GetVersion();
    Return(stack, 0, sVer);
}

//------------------------------------------------------------------------------
const char *FunParserID::GetDesc() const { return "parserid() - Returns the version of muparserx."; }

//------------------------------------------------------------------------------
IToken *FunParserID::Clone() const { return new FunParserID(*this); }

//------------------------------------------------------------------------------
/** \brief Get an element of a vector or, if there is no vector, one of the arguments.
      \param buf Used for storing the element of a vector
  */
static const IValue &GetElement(ptr_val_type *stack, int argc, int i, Value &buf)
{
    if (argc == 1 && stack[0]->IsMatrix())
    {
        const matrix_type &m = stack[0]->GetMatrix();
        m.Get(i % m.GetRows(), i / m.GetRows(), buf);
        return buf;
    }

    return *stack[i];
}

//------------------------------------------------------------------------------
/** \brief Get the number of elements accessible with GetElement. */
static int GetElementCount(ptr_val_type *stack, int argc)
{
    if (argc != 1)
        return argc;

    const int rows = stack[0]->GetRows(), cols = stack[0]->GetCols();
    if (rows > 1 && cols > 1)
        throw MatrixError("Vector expected");

    return rows * cols;
}

//------------------------------------------------------------------------------
/** \brief Find the first element for which no other element is better.

    The values are either the elements of a single vector or the arguments. Nan is ignored.
      \return Its position or -1 if the vector is empty
  */
template <typename TBetter>
static int FindExtremum(const ICallback &fun, ptr_val_type *stack, int argc, TBetter better, float_type &best)
{
    const int num = GetElementCount(stack, argc);
    int pos = -1;
    Value buf;
    best = 0;
    for (int i = 0; i < num; ++i)
    {
        const IValue &elem = GetElement(stack, argc, i, buf);
        if (!elem.IsNonComplexScalar())
        {
            ErrorContext err;
            err.Errc = ecTYPE_CONFLICT_FUN;
            err.Ident = fun.GetIdent();
            err.Arg = (num == argc) ? i + 1 : 1;
            err.Type1 = elem.GetType();
            err.Type2 = 'f';
            throw ParserError(err);
        }

        const float_type val = elem.GetFloat();
        if (i == 0 || better(val, best) || (std::isnan(best) && !std::isnan(val)))
        {
            best = val;
            pos = i;
        }
    }

    return pos;
}

//------------------------------------------------------------------------------
/** \brief The same for two real numbers. */
template <typename TBetter> static float_type Extremum(const float_type *const *pArg)
{
    const float_type best = *pArg[0], val = *pArg[1];
    return (TBetter()(val, best) || std::isnan(best)) ? val : best;
}

//------------------------------------------------------------------------------
//
// Max Function
//
//------------------------------------------------------------------------------

FunMax::FunMax()
    : ICallback(cmFUNC, "max", -1, 2)
{
    SetRealForm(roREDUCE, Extremum<std::greater<float_type>>, false);
}

//------------------------------------------------------------------------------
void FunMax::Eval(ptr_val_type *stack, int argc, int nret)
{
    if (argc < 1)
        throw ParserError(ErrorContext(ecTOO_FEW_PARAMS, GetExprPos(), GetIdent()));

    if (EvalColumnwise(stack, argc, nret) || (argc > 1 && nret == 1 && EvalElementwise(stack, argc)))
        return;

    float_type val;
    const int pos = FindExtremum(*this, stack, argc, std::greater<float_type>(), val);
    if (pos < 0)
    {
        const matrix_type empty(stack[0]->GetRows(), stack[0]->GetCols());
        Return(stack, 0, empty);
        if (nret > 1)
            Return(stack, 1, empty);

        return;
    }

    Return(stack, 0, val);
    if (nret > 1)
        Return(stack, 1, (float_type)(pos + GetParent()->GetOptions().indexBase));
}

//------------------------------------------------------------------------------
const char *FunMax::GetDesc() const
{
    return "max(x, y, ...), max(v), [m, k] = max(v) - Returns the maximum value and its position. A matrix is "
           "evaluated by columns.";
}

//------------------------------------------------------------------------------
IToken *FunMax::Clone() const { return new FunMax(*this); }

//------------------------------------------------------------------------------
//
// Min Function
//
//------------------------------------------------------------------------------

FunMin::FunMin()
    : ICallback(cmFUNC, "min", -1, 2)
{
    SetRealForm(roREDUCE, Extremum<std::less<float_type>>, false);
}

//------------------------------------------------------------------------------
/** \brief Returns the minimum value of all values.
      \param stack Stack position of the first argument and of the return value
      \param argc Number of arguments
  */
void FunMin::Eval(ptr_val_type *stack, int argc, int nret)
{
    if (argc < 1)
        throw ParserError(ErrorContext(ecTOO_FEW_PARAMS, GetExprPos(), GetIdent()));

    if (EvalColumnwise(stack, argc, nret) || (argc > 1 && nret == 1 && EvalElementwise(stack, argc)))
        return;

    float_type val;
    const int pos = FindExtremum(*this, stack, argc, std::less<float_type>(), val);
    if (pos < 0)
    {
        const matrix_type empty(stack[0]->GetRows(), stack[0]->GetCols());
        Return(stack, 0, empty);
        if (nret > 1)
            Return(stack, 1, empty);

        return;
    }

    Return(stack, 0, val);
    if (nret > 1)
        Return(stack, 1, (float_type)(pos + GetParent()->GetOptions().indexBase));
}

//------------------------------------------------------------------------------
const char *FunMin::GetDesc() const
{
    return "min(x, y, ...), min(v), [m, k] = min(v) - Returns the minimum value and its position. A matrix is "
           "evaluated by columns.";
}

//------------------------------------------------------------------------------
IToken *FunMin::Clone() const { return new FunMin(*this); }

//------------------------------------------------------------------------------
/** \brief Combine all elements of a vector or all arguments.
      \param res Start value
  */
template <typename TOp>
static float_type Accumulate(const ICallback &fun, ptr_val_type *stack, int argc, float_type res, TOp op)
{
    if (argc < 1)
        throw ParserError(ErrorContext(ecTOO_FEW_PARAMS, fun.GetExprPos(), fun.GetIdent()));

    Value buf;
    const int num = GetElementCount(stack, argc);
    for (int i = 0; i < num; ++i)
    {
        const IValue &elem = GetElement(stack, argc, i, buf);
        switch (elem.GetType())
        {
        case 'f':
        case 'i':
        case 'b': res = op(res, elem.GetFloat()); break; // true counts as 1
        default:
        {
            ErrorContext err;
            err.Errc = ecTYPE_CONFLICT_FUN;
            err.Ident = fun.GetIdent();
            err.Arg = (num == argc) ? i + 1 : 1;
            err.Type1 = elem.GetType();
            err.Type2 = 'f';
            throw ParserError(err);
        }
        }
    }

    return res;
}

//------------------------------------------------------------------------------
//
// class FunSum
//
//------------------------------------------------------------------------------

FunSum::FunSum()
    : ICallback(cmFUNC, "sum", -1)
{
    SetRealForm(roADD);
}

//------------------------------------------------------------------------------
void FunSum::Eval(ptr_val_type *stack, int argc, int nret)
{
    if (EvalColumnwise(stack, argc, nret))
        return;

    Return(stack, 0, Accumulate(*this, stack, argc, 0, std::plus<float_type>()));
}

//------------------------------------------------------------------------------
const char *FunSum::GetDesc() const
{
    return "sum(x, y, ...), sum(v) - Returns the sum of all arguments or of all elements of a vector.";
}

//------------------------------------------------------------------------------
IToken *FunSum::Clone() const { return new FunSum(*this); }

//------------------------------------------------------------------------------
//
// class FunCumsum
//
//------------------------------------------------------------------------------

FunCumsum::FunCumsum()
    : ICallback(cmFUNC, "cumsum", 1)
{}

//------------------------------------------------------------------------------
void FunCumsum::Eval(ptr_val_type *stack, int argc, int nret)
{
    if (EvalColumnwise(stack, argc, nret))
        return;

    std::vector<float_type> sums;
    Accumulate(*this, stack, argc, 0, [&](float_type res, float_type val) {
        sums.push_back(res + val);
        return res + val;
    });
    Return(stack, 0, matrix_type(stack[0]->GetRows(), stack[0]->GetCols(), std::move(sums)));
}

//------------------------------------------------------------------------------
const char *FunCumsum::GetDesc() const
{
    return "cumsum(v) - Returns the cumulative sums of the elements of a vector.";
}

//------------------------------------------------------------------------------
IToken *FunCumsum::Clone() const { return new FunCumsum(*this); }

//------------------------------------------------------------------------------
//
// class FunProd
//
//------------------------------------------------------------------------------

FunProd::FunProd()
    : ICallback(cmFUNC, "prod", -1)
{
    SetRealForm(roMUL);
}

//------------------------------------------------------------------------------
void FunProd::Eval(ptr_val_type *stack, int argc, int nret)
{
    if (EvalColumnwise(stack, argc, nret))
        return;

    Return(stack, 0, Accumulate(*this, stack, argc, 1, std::multiplies<float_type>()));
}

//------------------------------------------------------------------------------
const char *FunProd::GetDesc() const
{
    return "prod(x, y, ...), prod(v) - Returns the product of all arguments or of all elements of a vector.";
}

//------------------------------------------------------------------------------
IToken *FunProd::Clone() const { return new FunProd(*this); }

//------------------------------------------------------------------------------
//
// class FunMean
//
//------------------------------------------------------------------------------

FunMean::FunMean()
    : ICallback(cmFUNC, "mean", -1)
{}

//------------------------------------------------------------------------------
void FunMean::Eval(ptr_val_type *stack, int argc, int nret)
{
    if (EvalColumnwise(stack, argc, nret))
        return;

    // The mean value of an empty vector is 0/0
    const float_type sum = Accumulate(*this, stack, argc, 0, std::plus<float_type>());
    Return(stack, 0, sum / GetElementCount(stack, argc));
}

//------------------------------------------------------------------------------
const char *FunMean::GetDesc() const
{
    return "mean(x, y, ...), mean(v) - Returns the mean value of all arguments or of all elements of a vector.";
}

//------------------------------------------------------------------------------
IToken *FunMean::Clone() const { return new FunMean(*this); }

//------------------------------------------------------------------------------
//
// class FunMedian
//
//------------------------------------------------------------------------------

FunMedian::FunMedian()
    : ICallback(cmFUNC, "median", -1)
{}

//------------------------------------------------------------------------------
void FunMedian::Eval(ptr_val_type *stack, int argc, int nret)
{
    if (EvalColumnwise(stack, argc, nret))
        return;

    std::vector<float_type> elems;
    const float_type sum = Accumulate(*this, stack, argc, 0, [&](float_type res, float_type val) {
        elems.push_back(val);
        return res + val;
    });

    const bool bNan = std::any_of(elems.begin(), elems.end(), [](float_type val) { return std::isnan(val); });
    if (bNan || elems.empty())
    {
        Return(stack, 0, bNan ? sum : std::numeric_limits<float_type>::quiet_NaN());
        return;
    }

    const auto mid = elems.begin() + elems.size() / 2;
    std::nth_element(elems.begin(), mid, elems.end());
    Return(stack, 0, (elems.size() % 2) ? *mid : (*std::max_element(elems.begin(), mid) + *mid) / 2);
}

//------------------------------------------------------------------------------
const char *FunMedian::GetDesc() const
{
    return "median(x, y, ...), median(v) - Returns the median of all arguments or of all elements of a vector.";
}

//------------------------------------------------------------------------------
IToken *FunMedian::Clone() const { return new FunMedian(*this); }

//------------------------------------------------------------------------------
/** \brief Variance of the elements of a vector, the divisor is the number of elements minus one. */
static float_type Variance(const ICallback &fun, ptr_val_type *stack, int argc)
{
    const int num = GetElementCount(stack, argc);
    if (num == 0)
        return std::numeric_limits<float_type>::quiet_NaN();

    const float_type mean = Accumulate(fun, stack, argc, 0, std::plus<float_type>()) / num;
    const float_type sum = Accumulate(
        fun, stack, argc, 0, [mean](float_type res, float_type val) { return res + (val - mean) * (val - mean); });
    return sum / std::max(num - 1, 1);
}

//------------------------------------------------------------------------------
//
// class FunVar
//
//------------------------------------------------------------------------------

FunVar::FunVar()
    : ICallback(cmFUNC, "var", 1)
{}

//------------------------------------------------------------------------------
void FunVar::Eval(ptr_val_type *stack, int argc, int nret)
{
    if (EvalColumnwise(stack, argc, nret))
        return;

    Return(stack, 0, Variance(*this, stack, argc));
}

//------------------------------------------------------------------------------
const char *FunVar::GetDesc() const
{
    return "var(v) - Returns the variance of the elements of a vector, divides by the number of elements minus one.";
}

//------------------------------------------------------------------------------
IToken *FunVar::Clone() const { return new FunVar(*this); }

//------------------------------------------------------------------------------
//
// class FunStd
//
//------------------------------------------------------------------------------

FunStd::FunStd()
    : ICallback(cmFUNC, "std", 1)
{}

//------------------------------------------------------------------------------
void FunStd::Eval(ptr_val_type *stack, int argc, int nret)
{
    if (EvalColumnwise(stack, argc, nret))
        return;

    Return(stack, 0, std::sqrt(Variance(*this, stack, argc)));
}

//------------------------------------------------------------------------------
const char *FunStd::GetDesc() const
{
    return "std(v) - Returns the standard deviation of the elements of a vector, divides by the number of elements "
           "minus one.";
}

//------------------------------------------------------------------------------
IToken *FunStd::Clone() const { return new FunStd(*this); }

//------------------------------------------------------------------------------
//
// class FunNorm
//
//------------------------------------------------------------------------------

FunNorm::FunNorm()
    : ICallback(cmFUNC, "norm", 1)
{}

//------------------------------------------------------------------------------
void FunNorm::Eval(ptr_val_type *stack, int argc, int /*nret*/)
{
    float_type res = 0;
    Value buf;
    const int num = GetElementCount(stack, argc);
    for (int i = 0; i < num; ++i)
        res = std::hypot(res, std::abs(GetElement(stack, argc, i, buf).GetComplex()));

    Return(stack, 0, res);
}

//------------------------------------------------------------------------------
const char *FunNorm::GetDesc() const { return "norm(v) - Returns the length of a vector."; }

//------------------------------------------------------------------------------
IToken *FunNorm::Clone() const { return new FunNorm(*this); }

//------------------------------------------------------------------------------
/** \brief Product of two numbers. Real ones are treated separately, the complex product of inf and 0 is different. */
static cmplx_type Multiply(const cmplx_type &a, const cmplx_type &b)
{
    return (a.imag() == 0 && b.imag() == 0) ? cmplx_type(a.real() * b.real()) : a * b;
}

//------------------------------------------------------------------------------
static Value ToValue(const cmplx_type &val) { return (val.imag() == 0) ? Value(val.real()) : Value(val); }

//------------------------------------------------------------------------------
/** \brief Get the elements of two vectors of the same length, rows and columns can be combined. */
static std::vector<cmplx_type> GetVector(ptr_val_type *stack, int arg)
{
    const int num = GetElementCount(stack + arg, 1);
    if (num != GetElementCount(stack, 1))
        throw MatrixError("Matrix dimension mismatch");

    Value buf;
    std::vector<cmplx_type> res(num);
    for (int i = 0; i < num; ++i)
        res[i] = GetElement(stack + arg, 1, i, buf).GetComplex();

    return res;
}

//------------------------------------------------------------------------------
//
// class FunDot
//
//------------------------------------------------------------------------------

FunDot::FunDot()
    : ICallback(cmFUNC, "dot", 2)
{}

//------------------------------------------------------------------------------
void FunDot::Eval(ptr_val_type *stack, int /*argc*/, int /*nret*/)
{
    const std::vector<cmplx_type> a = GetVector(stack, 0), b = GetVector(stack, 1);
    cmplx_type res = 0;
    for (std::size_t i = 0; i < a.size(); ++i)
        res += Multiply(std::conj(a[i]), b[i]);

    if (res.imag() == 0)
        Return(stack, 0, res.real());
    else
        Return(stack, 0, res);
}

//------------------------------------------------------------------------------
const char *FunDot::GetDesc() const { return "dot(a, b) - Returns the scalar product of two vectors."; }

//------------------------------------------------------------------------------
IToken *FunDot::Clone() const { return new FunDot(*this); }

//------------------------------------------------------------------------------
//
// class FunCross
//
//------------------------------------------------------------------------------

FunCross::FunCross()
    : ICallback(cmFUNC, "cross", 2)
{}

//------------------------------------------------------------------------------
void FunCross::Eval(ptr_val_type *stack, int /*argc*/, int /*nret*/)
{
    const std::vector<cmplx_type> a = GetVector(stack, 0), b = GetVector(stack, 1);
    if (a.size() != 3)
        throw MatrixError("Vectors with three elements expected");

    // The result has the shape of the first argument
    matrix_type res(stack[0]->GetRows(), stack[0]->GetCols(), 0.0);
    for (int i = 0; i < 3; ++i)
    {
        const int j = (i + 1) % 3, k = (i + 2) % 3;
        res.Set(i % res.GetRows(), i / res.GetRows(), ToValue(Multiply(a[j], b[k]) - Multiply(a[k], b[j])));
    }

    Return(stack, 0, res);
}

//------------------------------------------------------------------------------
const char *FunCross::GetDesc() const
{
    return "cross(a, b) - Returns the cross product of two vectors with three elements.";
}

//------------------------------------------------------------------------------
IToken *FunCross::Clone() const { return new FunCross(*this); }

//------------------------------------------------------------------------------
//
// class FunNumel
//
//------------------------------------------------------------------------------

FunNumel::FunNumel()
    : ICallback(cmFUNC, "numel", 1)
{}

//------------------------------------------------------------------------------
void FunNumel::Eval(ptr_val_type *stack, int /*argc*/, int /*nret*/)
{
    Return(stack, 0, (float_type)stack[0]->GetRows() * stack[0]->GetCols());
}

//------------------------------------------------------------------------------
const char *FunNumel::GetDesc() const { return "numel(a) - Returns the number of elements in a."; }

//------------------------------------------------------------------------------
IToken *FunNumel::Clone() const { return new FunNumel(*this); }

//------------------------------------------------------------------------------
//
// class FunIsNan
//
//------------------------------------------------------------------------------

FunIsNan::FunIsNan()
    : ICallback(cmFUNC, "isnan", 1)
{
    SetRealForm(roCOMPARE, MUP_REAL_FUNC(std::isnan));
}

//------------------------------------------------------------------------------
void FunIsNan::Eval(ptr_val_type *stack, int argc, int /*nret*/)
{
    if (EvalElementwise(stack, argc))
        return;

    const cmplx_type val = stack[0]->GetComplex();
    Return(stack, 0, std::isnan(val.real()) || std::isnan(val.imag()));
}

//------------------------------------------------------------------------------
const char *FunIsNan::GetDesc() const { return "isnan(x) - Returns true if x is not a number."; }

//------------------------------------------------------------------------------
IToken *FunIsNan::Clone() const { return new FunIsNan(*this); }

//------------------------------------------------------------------------------
//
// class FunIsInf
//
//------------------------------------------------------------------------------

FunIsInf::FunIsInf()
    : ICallback(cmFUNC, "isinf", 1)
{
    SetRealForm(roCOMPARE, MUP_REAL_FUNC(std::isinf));
}

//------------------------------------------------------------------------------
void FunIsInf::Eval(ptr_val_type *stack, int argc, int /*nret*/)
{
    if (EvalElementwise(stack, argc))
        return;

    const cmplx_type val = stack[0]->GetComplex();
    Return(stack, 0, std::isinf(val.real()) || std::isinf(val.imag()));
}

//------------------------------------------------------------------------------
const char *FunIsInf::GetDesc() const { return "isinf(x) - Returns true if x is infinite."; }

//------------------------------------------------------------------------------
IToken *FunIsInf::Clone() const { return new FunIsInf(*this); }

//------------------------------------------------------------------------------
/** \brief Functions of integers report an error if one of the arguments is not an integer. */
static void CheckIntegers(const ICallback &fun, const ptr_val_type *stack, int argc)
{
    for (int i = 0; i < argc; ++i)
    {
        if (!stack[i]->IsInteger())
            throw ParserError(
                ErrorContext(ecTYPE_CONFLICT_FUN, fun.GetExprPos(), fun.GetIdent(), stack[i]->GetType(), 'i', i + 1));
    }
}

//------------------------------------------------------------------------------
//
// Greatest common divisor
//
//------------------------------------------------------------------------------

FunGcd::FunGcd()
    : ICallback(cmFUNC, "gcd", 2, 3)
{}

//------------------------------------------------------------------------------
void FunGcd::Eval(ptr_val_type *stack, int argc, int /*nret*/)
{
    CheckIntegers(*this, stack, argc);

    // Extended euclidean algorithm. At any time: g = u*a + v*b and g1 = u1*a + v1*b
    float_type g = stack[0]->GetFloat(), u = 1, v = 0, g1 = stack[1]->GetFloat(), u1 = 0, v1 = 1;
    while (g1 != 0)
    {
        const float_type rest = std::fmod(g, g1), q = (g - rest) / g1;
        const float_type u2 = u - q * u1, v2 = v - q * v1;
        g = g1;
        u = u1;
        v = v1;
        g1 = rest;
        u1 = u2;
        v1 = v2;
    }

    const float_type sign = (g < 0) ? -1 : 1;
    Return(stack, 0, sign * g);
    Return(stack, 1, sign * u);
    Return(stack, 2, sign * v);
}

//------------------------------------------------------------------------------
const char *FunGcd::GetDesc() const
{
    return "gcd(a, b), [g, u, v] = gcd(a, b) - Returns the greatest common divisor g and factors with g=u*a+v*b.";
}

//------------------------------------------------------------------------------
IToken *FunGcd::Clone() const { return new FunGcd(*this); }

//------------------------------------------------------------------------------
//
// class FunLcm
//
//------------------------------------------------------------------------------

FunLcm::FunLcm()
    : ICallback(cmFUNC, "lcm", 2)
{}

//------------------------------------------------------------------------------
void FunLcm::Eval(ptr_val_type *stack, int argc, int /*nret*/)
{
    if (EvalElementwise(stack, argc))
        return;

    CheckIntegers(*this, stack, argc);
    const float_type a = stack[0]->GetFloat(), b = stack[1]->GetFloat();
    float_type g = a, rest = b;
    while (rest != 0)
        g = std::exchange(rest, std::fmod(g, rest));

    Return(stack, 0, (g == 0) ? 0 : std::fabs(a / g * b));
}

//------------------------------------------------------------------------------
const char *FunLcm::GetDesc() const { return "lcm(a, b) - Returns the least common multiple of two integers."; }

//------------------------------------------------------------------------------
IToken *FunLcm::Clone() const { return new FunLcm(*this); }

//------------------------------------------------------------------------------
//
// class FunNchoosek
//
//------------------------------------------------------------------------------

FunNchoosek::FunNchoosek()
    : ICallback(cmFUNC, "nchoosek", 2)
{}

//------------------------------------------------------------------------------
void FunNchoosek::Eval(ptr_val_type *stack, int argc, int /*nret*/)
{
    CheckIntegers(*this, stack, argc);
    const float_type n = stack[0]->GetFloat(), k = stack[1]->GetFloat();
    if (k < 0 || k > n)
        throw ParserError(ErrorContext(ecDOMAIN_ERROR, GetExprPos(), GetIdent()));

    // Each step is a binomial coefficient itself, there are no fractions
    const float_type num = std::min(k, n - k);
    float_type res = 1;
    for (float_type i = 1; i <= num && !std::isinf(res); ++i)
        res = res * (n - num + i) / i;

    Return(stack, 0, res);
}

//------------------------------------------------------------------------------
const char *FunNchoosek::GetDesc() const
{
    return "nchoosek(n, k) - Returns the number of ways to choose k of n elements.";
}

//------------------------------------------------------------------------------
IToken *FunNchoosek::Clone() const { return new FunNchoosek(*this); }

//------------------------------------------------------------------------------
//
// class FunBitXor
//
//------------------------------------------------------------------------------

FunBitXor::FunBitXor()
    : ICallback(cmFUNC, "bitxor", 2)
{}

//------------------------------------------------------------------------------
void FunBitXor::Eval(ptr_val_type *stack, int argc, int /*nret*/)
{
    if (EvalElementwise(stack, argc))
        return;

    CheckIntegers(*this, stack, argc);
    Return(stack, 0, (float_type)(stack[0]->GetInteger() ^ stack[1]->GetInteger()));
}

//------------------------------------------------------------------------------
const char *FunBitXor::GetDesc() const { return "bitxor(a, b) - Returns the bitwise exclusive or of two integers."; }

//------------------------------------------------------------------------------
IToken *FunBitXor::Clone() const { return new FunBitXor(*this); }

//------------------------------------------------------------------------------
//
// class FunBitCmp
//
//------------------------------------------------------------------------------

FunBitCmp::FunBitCmp()
    : ICallback(cmFUNC, "bitcmp", 1)
{}

//------------------------------------------------------------------------------
void FunBitCmp::Eval(ptr_val_type *stack, int argc, int /*nret*/)
{
    if (EvalElementwise(stack, argc))
        return;

    CheckIntegers(*this, stack, argc);
    Return(stack, 0, (float_type)~stack[0]->GetInteger());
}

//------------------------------------------------------------------------------
const char *FunBitCmp::GetDesc() const
{
    return "bitcmp(a) - Returns a signed integer with all bits inverted, the result is -a-1.";
}

//------------------------------------------------------------------------------
IToken *FunBitCmp::Clone() const { return new FunBitCmp(*this); }

//------------------------------------------------------------------------------
//
// Cartesian to polar coordinates
//
//------------------------------------------------------------------------------

FunCart2Pol::FunCart2Pol()
    : ICallback(cmFUNC, "cart2pol", 2, 2)
{}

//------------------------------------------------------------------------------
void FunCart2Pol::Eval(ptr_val_type *stack, int argc, int /*nret*/)
{
    for (int i = 0; i < argc; ++i)
    {
        if (!stack[i]->IsNonComplexScalar())
            throw ParserError(
                ErrorContext(ecTYPE_CONFLICT_FUN, GetExprPos(), GetIdent(), stack[i]->GetType(), 'f', i + 1));
    }

    const float_type x = stack[0]->GetFloat(), y = stack[1]->GetFloat();
    Return(stack, 0, std::atan2(y, x));
    Return(stack, 1, std::hypot(x, y));
}

//------------------------------------------------------------------------------
const char *FunCart2Pol::GetDesc() const
{
    return "[theta, r] = cart2pol(x, y) - Returns the polar coordinates of a point.";
}

//------------------------------------------------------------------------------
IToken *FunCart2Pol::Clone() const { return new FunCart2Pol(*this); }

//------------------------------------------------------------------------------
//
// Polar to cartesian coordinates
//
//------------------------------------------------------------------------------

FunPol2Cart::FunPol2Cart()
    : ICallback(cmFUNC, "pol2cart", 2, 2)
{}

//------------------------------------------------------------------------------
void FunPol2Cart::Eval(ptr_val_type *stack, int argc, int /*nret*/)
{
    for (int i = 0; i < argc; ++i)
    {
        if (!stack[i]->IsNonComplexScalar())
            throw ParserError(
                ErrorContext(ecTYPE_CONFLICT_FUN, GetExprPos(), GetIdent(), stack[i]->GetType(), 'f', i + 1));
    }

    const float_type theta = stack[0]->GetFloat(), r = stack[1]->GetFloat();
    Return(stack, 0, r * std::cos(theta));
    Return(stack, 1, r * std::sin(theta));
}

//------------------------------------------------------------------------------
const char *FunPol2Cart::GetDesc() const
{
    return "[x, y] = pol2cart(theta, r) - Returns the cartesian coordinates of a point.";
}

//------------------------------------------------------------------------------
IToken *FunPol2Cart::Clone() const { return new FunPol2Cart(*this); }

//------------------------------------------------------------------------------
/** \brief Count the elements of a boolean vector that are true. */
static int CountTrue(ptr_val_type *stack, int num)
{
    int count = 0;
    Value buf;
    for (int i = 0; i < num; ++i)
        count += GetElement(stack, 1, i, buf).GetBool() ? 1 : 0;

    return count;
}

//------------------------------------------------------------------------------
//
// class FunAny
//
//------------------------------------------------------------------------------

FunAny::FunAny()
    : ICallback(cmFUNC, "any", 1)
{}

//------------------------------------------------------------------------------
void FunAny::Eval(ptr_val_type *stack, int argc, int nret)
{
    if (EvalColumnwise(stack, argc, nret))
        return;

    const int num = GetElementCount(stack, argc);
    Return(stack, 0, CountTrue(stack, num) > 0);
}

//------------------------------------------------------------------------------
const char *FunAny::GetDesc() const
{
    return "any(v) - Returns true if at least one element of a boolean vector is true.";
}

//------------------------------------------------------------------------------
IToken *FunAny::Clone() const { return new FunAny(*this); }

//------------------------------------------------------------------------------
//
// class FunAll
//
//------------------------------------------------------------------------------

FunAll::FunAll()
    : ICallback(cmFUNC, "all", 1)
{}

//------------------------------------------------------------------------------
void FunAll::Eval(ptr_val_type *stack, int argc, int nret)
{
    if (EvalColumnwise(stack, argc, nret))
        return;

    const int num = GetElementCount(stack, argc);
    Return(stack, 0, CountTrue(stack, num) == num);
}

//------------------------------------------------------------------------------
const char *FunAll::GetDesc() const { return "all(v) - Returns true if all elements of a boolean vector are true."; }

//------------------------------------------------------------------------------
IToken *FunAll::Clone() const { return new FunAll(*this); }

} // namespace mup
