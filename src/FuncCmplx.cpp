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


MUP_NAMESPACE_START

  #define MUP_FUNC_COMMON(CLASS, IDENT, DESC)                          \
    CLASS::CLASS()                                                     \
      :ICallback(cmFUNC, _T(IDENT), 1)                                 \
    {}                                                                 \
                                                                       \
    const char_type* CLASS::GetDesc() const                            \
    {                                                                  \
      return _T(DESC);                                                 \
    }                                                                  \
                                                                       \
    IToken* CLASS::Clone() const                                       \
    {                                                                  \
      return new CLASS(*this);                                         \
    }

  // EXPR calculates the result from the argument "x"
  #define MUP_CMPLX_FUNC(CLASS, IDENT, EXPR, DESC)                     \
    MUP_FUNC_COMMON(CLASS, IDENT, DESC)                                \
                                                                       \
    void CLASS::Eval(ptr_val_type *stack, int argc, int /*nret*/)      \
    {                                                                  \
      if (EvalElementwise(stack, argc))                                \
        return;                                                        \
                                                                       \
      const IValue &x = *stack[0];                                     \
      Return(stack, 0, EXPR);                                          \
    }

  // Functions with a shortcut for real numbers
  #define MUP_CMPLX_FUNC_REAL(CLASS, IDENT, FUNC, DESC)                \
    MUP_FUNC_COMMON(CLASS, IDENT, DESC)                                \
                                                                       \
    void CLASS::Eval(ptr_val_type *stack, int argc, int /*nret*/)      \
    {                                                                  \
      if (stack[0]->IsNonComplexScalar())                              \
        Return(stack, 0, FUNC(stack[0]->GetFloat()));                  \
      else if (!EvalElementwise(stack, argc))                          \
        Return(stack, 0, FUNC(ToCmplx(*stack[0])));                    \
    }

  //-----------------------------------------------------------------------
  /** \brief Convert into a complex number, unlike GetComplex this is an error for boolean values. */
  static cmplx_type ToCmplx(const IValue &val)
  {
    return cmplx_type(val.GetFloat(), val.GetImag());
  }

  //-----------------------------------------------------------------------
  MUP_CMPLX_FUNC(FunCmplxReal, "real", x.GetFloat(),
    "real(x) - Returns the real part of the complex number x.")
  MUP_CMPLX_FUNC(FunCmplxImag, "imag", x.GetImag(),
    "imag(x) - Returns the imaginary part of the complex number x.")
  MUP_CMPLX_FUNC(FunCmplxConj, "conj", cmplx_type(x.GetFloat(), -x.GetImag()),
    "conj(x) - Returns the complex conjugate of the complex number x.")
  MUP_CMPLX_FUNC(FunCmplxArg, "arg", std::arg(ToCmplx(x)),
    "arg(x) - Returns the phase angle (or angular component) of the complex number x, expressed in radians.")
  MUP_CMPLX_FUNC(FunCmplxAbs, "abs", std::sqrt(x.GetFloat() * x.GetFloat() + x.GetImag() * x.GetImag()),
    "abs(x) - Returns the absolute value of x.")
  MUP_CMPLX_FUNC_REAL(FunCmplxCos, "cos", std::cos,
    "cos(x) - Returns the cosine of the number x.")
  MUP_CMPLX_FUNC_REAL(FunCmplxSin, "sin", std::sin,
    "sin(x) - Returns the sine of the number x.")
  MUP_CMPLX_FUNC_REAL(FunCmplxTan, "tan", std::tan,
    "tan(x) - Returns the tangens of the number x.")
  MUP_CMPLX_FUNC(FunCmplxCosH, "cosh", std::cosh(ToCmplx(x)),
    "cosh(x) - Returns the hyperbolic cosine of the number x.")
  MUP_CMPLX_FUNC(FunCmplxSinH, "sinh", std::sinh(ToCmplx(x)),
    "sinh(x) - Returns the hyperbolic sine of the complex number x.")
  MUP_CMPLX_FUNC(FunCmplxTanH, "tanh", std::tanh(ToCmplx(x)),
    "tanh(x) - Returns the hyperbolic tangent of the complex number x.")
  MUP_CMPLX_FUNC(FunCmplxSqrt, "sqrt", std::sqrt(x.GetComplex()),
    "sqrt(x) - Returns the square root of x.")
  MUP_CMPLX_FUNC(FunCmplxExp, "exp", std::exp(ToCmplx(x)),
    "exp(x) - Returns the base-e exponential of the complex number x.")
  MUP_CMPLX_FUNC(FunCmplxLn, "ln", std::log(ToCmplx(x)),
    "ln(x) - Returns the natural (base-e) logarithm of the complex number x.")
  MUP_CMPLX_FUNC(FunCmplxLog, "log", std::log(ToCmplx(x)),
    "log(x) - Returns the natural (base-e) logarithm of the complex number x.")
  MUP_CMPLX_FUNC(FunCmplxLog10, "log10", std::log10(ToCmplx(x)),
    "log10(x) - Common logarithm of x, for values of x greater than zero.")
  MUP_CMPLX_FUNC(FunCmplxLog2, "log2", std::log(ToCmplx(x)) * (float_type)1.0 / std::log((float_type)2.0),
    "log2(x) - Logarithm to base 2 of x, for values of x greater than zero.")

  #undef MUP_CMPLX_FUNC_REAL
  #undef MUP_CMPLX_FUNC
  #undef MUP_FUNC_COMMON

  //-----------------------------------------------------------------------
  //
  //  class FunCmplxNorm
  //
  //-----------------------------------------------------------------------

  FunCmplxNorm::FunCmplxNorm()
    :ICallback(cmFUNC, _T("norm"), 1)
  {}

  //-----------------------------------------------------------------------
  void FunCmplxNorm::Eval(ptr_val_type *stack, int /*argc*/, int /*nret*/)
  {
    cmplx_type v(stack[0]->GetFloat(), stack[0]->GetImag());
    Return(stack, 0, std::norm(v));
  }

  //-----------------------------------------------------------------------
  const char_type* FunCmplxNorm::GetDesc() const
  {
    return _T("norm(x) - Returns the norm value of the complex number x.")
           _T(" The norm value of a complex number is the squared magnitude,")
           _T(" defined as the addition of the square of both the real part")
           _T(" and the imaginary part (without the imaginary unit). This is")
           _T(" the square of abs (x).");
  }

  //-----------------------------------------------------------------------
  IToken* FunCmplxNorm::Clone() const
  {
    return new FunCmplxNorm(*this);
  }

  //-----------------------------------------------------------------------
  //
  //  class FunCmplxPow
  //
  //-----------------------------------------------------------------------

  FunCmplxPow::FunCmplxPow()
    :ICallback(cmFUNC, _T("pow"), 2)
  {}

  //-----------------------------------------------------------------------
  void FunCmplxPow::Eval(ptr_val_type *stack, int /*argc*/, int /*nret*/)
  {
    Return(stack, 0, std::pow(stack[0]->GetComplex(), stack[1]->GetComplex()));
  }

  //-----------------------------------------------------------------------
  const char_type* FunCmplxPow::GetDesc() const
  {
    return _T("pow(x, y) - Raise x to the power of y.");
  }

  //-----------------------------------------------------------------------
  IToken* FunCmplxPow::Clone() const
  {
    return new FunCmplxPow(*this);
  }


MUP_NAMESPACE_END
