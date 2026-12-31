/** \file
    \brief Definition of functions for complex valued operations.

<pre>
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
</pre>
*/
#include "muparserx/FuncCmplx.h"

//--- Standard includes ----------------------------------------------------
#include <cmath>
#include <cassert>
#include <complex>
#include <iostream>

//--- Parser framework -----------------------------------------------------
#include "muparserx/Value.h"
#include "muparserx/Error.h"

namespace mup
{

// REAL is the function used for real numbers. If there is no real result EXPR calculates
// it from the argument "x".
#define MUP_CMPLX_FUNC(CLASS, IDENT, REAL, EXPR, DESC)            \
    CLASS::CLASS()                                                \
        : ICallback(cmFUNC, IDENT, 1)                             \
    {                                                             \
        SetRealForm(roFUNCTION, MUP_REAL_FUNC(REAL));             \
    }                                                             \
                                                                  \
    void CLASS::Eval(ptr_val_type *stack, int argc, int /*nret*/) \
    {                                                             \
        const IValue &x = *stack[0];                              \
        if (x.IsNonComplexScalar())                               \
        {                                                         \
            const float_type res = REAL(x.GetFloat());            \
            if (!std::isnan(res))                                 \
            {                                                     \
                Return(stack, 0, res);                            \
                return;                                           \
            }                                                     \
        }                                                         \
                                                                  \
        if (!EvalElementwise(stack, argc))                        \
            Return(stack, 0, EXPR);                               \
    }                                                             \
                                                                  \
    const char *CLASS::GetDesc() const { return DESC; }           \
                                                                  \
    IToken *CLASS::Clone() const { return new CLASS(*this); }

//-----------------------------------------------------------------------
/** \brief Convert into a complex number, unlike GetComplex this is an error for boolean values. */
static cmplx_type ToCmplx(const IValue &val) { return cmplx_type(val.GetFloat(), val.GetImag()); }

//-----------------------------------------------------------------------
MUP_CMPLX_FUNC(FunCmplxReal, "real", (float_type), x.GetFloat(),
               "real(x) - Returns the real part of the complex number x.")
MUP_CMPLX_FUNC(FunCmplxImag, "imag", 0 *, x.GetImag(), "imag(x) - Returns the imaginary part of the complex number x.")
MUP_CMPLX_FUNC(FunCmplxConj, "conj", (float_type), cmplx_type(x.GetFloat(), -x.GetImag()),
               "conj(x) - Returns the complex conjugate of the complex number x.")
MUP_CMPLX_FUNC(FunCmplxArg, "arg", std::arg, std::arg(ToCmplx(x)),
               "arg(x) - Returns the phase angle (or angular component) of the complex number x, expressed in radians.")
MUP_CMPLX_FUNC(FunCmplxAbs, "abs", std::abs, std::abs(ToCmplx(x)), "abs(x) - Returns the absolute value of x.")
MUP_CMPLX_FUNC(FunCmplxCos, "cos", std::cos, std::cos(ToCmplx(x)), "cos(x) - Returns the cosine of the number x.")
MUP_CMPLX_FUNC(FunCmplxSin, "sin", std::sin, std::sin(ToCmplx(x)), "sin(x) - Returns the sine of the number x.")
MUP_CMPLX_FUNC(FunCmplxTan, "tan", std::tan, std::tan(ToCmplx(x)), "tan(x) - Returns the tangens of the number x.")
MUP_CMPLX_FUNC(FunCmplxCosH, "cosh", std::cosh, std::cosh(ToCmplx(x)),
               "cosh(x) - Returns the hyperbolic cosine of the number x.")
MUP_CMPLX_FUNC(FunCmplxSinH, "sinh", std::sinh, std::sinh(ToCmplx(x)),
               "sinh(x) - Returns the hyperbolic sine of the complex number x.")
MUP_CMPLX_FUNC(FunCmplxTanH, "tanh", std::tanh, std::tanh(ToCmplx(x)),
               "tanh(x) - Returns the hyperbolic tangent of the complex number x.")
MUP_CMPLX_FUNC(FunCmplxSqrt, "sqrt", std::sqrt, std::sqrt(x.GetComplex()), "sqrt(x) - Returns the square root of x.")
MUP_CMPLX_FUNC(FunCmplxExp, "exp", std::exp, std::exp(ToCmplx(x)),
               "exp(x) - Returns the base-e exponential of the complex number x.")
MUP_CMPLX_FUNC(FunCmplxLn, "ln", std::log, std::log(ToCmplx(x)),
               "ln(x) - Returns the natural (base-e) logarithm of the complex number x.")
MUP_CMPLX_FUNC(FunCmplxLog, "log", std::log, std::log(ToCmplx(x)),
               "log(x) - Returns the natural (base-e) logarithm of the complex number x.")
MUP_CMPLX_FUNC(FunCmplxLog10, "log10", std::log10, std::log10(ToCmplx(x)),
               "log10(x) - Common logarithm of x, for values of x greater than zero.")
MUP_CMPLX_FUNC(FunCmplxLog2, "log2", std::log2, std::log(ToCmplx(x)) * (float_type)1.0 / std::log((float_type)2.0),
               "log2(x) - Logarithm to base 2 of x, for values of x greater than zero.")

#undef MUP_CMPLX_FUNC

//-----------------------------------------------------------------------
//
//  class FunCmplxNorm
//
//-----------------------------------------------------------------------

FunCmplxNorm::FunCmplxNorm()
    : ICallback(cmFUNC, "norm", 1)
{}

//-----------------------------------------------------------------------
void FunCmplxNorm::Eval(ptr_val_type *stack, int /*argc*/, int /*nret*/)
{
    cmplx_type v(stack[0]->GetFloat(), stack[0]->GetImag());
    Return(stack, 0, std::norm(v));
}

//-----------------------------------------------------------------------
const char *FunCmplxNorm::GetDesc() const
{
    return "norm(x) - Returns the norm value of the complex number x."
           " The norm value of a complex number is the squared magnitude,"
           " defined as the addition of the square of both the real part"
           " and the imaginary part (without the imaginary unit). This is"
           " the square of abs (x).";
}

//-----------------------------------------------------------------------
IToken *FunCmplxNorm::Clone() const { return new FunCmplxNorm(*this); }

//-----------------------------------------------------------------------
//
//  class FunCmplxPow
//
//-----------------------------------------------------------------------

FunCmplxPow::FunCmplxPow()
    : ICallback(cmFUNC, "pow", 2)
{}

//-----------------------------------------------------------------------
void FunCmplxPow::Eval(ptr_val_type *stack, int /*argc*/, int /*nret*/)
{
    Return(stack, 0, std::pow(stack[0]->GetComplex(), stack[1]->GetComplex()));
}

//-----------------------------------------------------------------------
const char *FunCmplxPow::GetDesc() const { return "pow(x, y) - Raise x to the power of y."; }

//-----------------------------------------------------------------------
IToken *FunCmplxPow::Clone() const { return new FunCmplxPow(*this); }

} // namespace mup
