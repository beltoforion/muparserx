/** \file
    \brief Implementation of basic functions used by muParserX.

<pre>
               __________                                 ____  ___
    _____  __ _\______   \_____ _______  ______ __________\   \/  /
   /     \|  |  \     ___/\__  \\_  __ \/  ___// __ \_  __ \     /
  |  Y Y  \  |  /    |     / __ \|  | \/\___ \\  ___/|  | \/     \
  |__|_|  /____/|____|    (____  /__|  /____  >\___  >__| /___/\  \
        \/                     \/           \/     \/           \_/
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
#include "muparserx/FuncNonCmplx.h"

//--- Standard includes ----------------------------------------------------
#include <cmath>
#include <cassert>
#include <iostream>
#include <limits>
#include <numbers>

//--- muParserX framework --------------------------------------------------
#include "muparserx/Value.h"
#include "muparserx/Error.h"

#undef log
#undef log2

namespace mup
{

//------------------------------------------------------------------------------
/** \brief Get an argument, the imaginary part must not be lost. */
static float_type GetReal(const ICallback &fun, const ptr_val_type *stack, int arg)
{
    if (stack[arg]->IsComplex())
        throw ParserError(ErrorContext(ecTYPE_CONFLICT_FUN, fun.GetExprPos(), fun.GetIdent(), 'c', 'f', arg + 1));

    return stack[arg]->GetFloat();
}

//------------------------------------------------------------------------------
// Adding zero turns -0 into 0
static float_type Round(float_type x) { return std::round(x) + 0; }
static float_type Floor(float_type x) { return std::floor(x) + 0; }
static float_type Ceil(float_type x) { return std::ceil(x) + 0; }
static float_type Fix(float_type x) { return std::trunc(x) + 0; }
static float_type Sign(float_type x) { return std::isnan(x) ? x : (float_type)((x > 0) - (x < 0)); }

//------------------------------------------------------------------------------
/** \brief Remainder with the sign of the divisor. */
static float_type Mod(float_type x, float_type y)
{
    if (y == 0)
        return x;

    const float_type rest = std::fmod(x, y);
    return (rest != 0 && (rest < 0) != (y < 0)) ? rest + y : rest + 0;
}

#define MUP_UNARY_FUNC(CLASS, IDENT, FUNC, DESC)                  \
    CLASS::CLASS()                                                \
        : ICallback(cmFUNC, IDENT, 1)                             \
    {                                                             \
        SetRealForm(roFUNCTION, MUP_REAL_FUNC(FUNC), false);      \
    }                                                             \
                                                                  \
    void CLASS::Eval(ptr_val_type *stack, int argc, int /*nret*/) \
    {                                                             \
        if (!EvalElementwise(stack, argc))                        \
            Return(stack, 0, FUNC(GetReal(*this, stack, 0)));     \
    }                                                             \
                                                                  \
    const char *CLASS::GetDesc() const { return DESC; }           \
                                                                  \
    IToken *CLASS::Clone() const { return new CLASS(*this); }

// trigonometric functions
MUP_UNARY_FUNC(FunSin, "sin", std::sin, "sin(x) - Returns the sine of x.")
MUP_UNARY_FUNC(FunCos, "cos", std::cos, "cos(x) - Returns the cosine of x.")
MUP_UNARY_FUNC(FunTan, "tan", std::tan, "tan(x) - Returns the tangent of x.")
// arcus functions
MUP_UNARY_FUNC(FunASin, "asin", std::asin, "asin(x) - Returns the arc sine of x.")
MUP_UNARY_FUNC(FunACos, "acos", std::acos, "acos(x) - Returns the arc cosine of x.")
MUP_UNARY_FUNC(FunATan, "atan", std::atan, "atan(x) - Returns the arc tangent of x.")
// hyperbolic functions
MUP_UNARY_FUNC(FunSinH, "sinh", std::sinh, "sinh(x) - Returns the hyperbolic sine of x.")
MUP_UNARY_FUNC(FunCosH, "cosh", std::cosh, "cosh(x) - Returns the hyperbolic cosine of x.")
MUP_UNARY_FUNC(FunTanH, "tanh", std::tanh, "tanh(x) - Returns the hyperbolic tangent of x.")
// hyperbolic arcus functions
MUP_UNARY_FUNC(FunASinH, "asinh", std::asinh, "asinh(x) - Returns the inverse hyperbolic sine of x.")
MUP_UNARY_FUNC(FunACosH, "acosh", std::acosh, "acosh(x) - Returns the inverse hyperbolic cosine of x.")
MUP_UNARY_FUNC(FunATanH, "atanh", std::atanh, "atanh(x) - Returns the inverse hyperbolic tangent of x.")
// logarithm functions
MUP_UNARY_FUNC(FunLog, "log", std::log, "log(x) - Returns the natural logarithm of x.")
MUP_UNARY_FUNC(FunLog10, "log10", std::log10, "log10(x) - Returns the base 10 logarithm of x.")
MUP_UNARY_FUNC(FunLog2, "log2", std::log2, "log2(x) - Returns the base 2 logarithm of x.")
MUP_UNARY_FUNC(FunLn, "ln", std::log, "ln(x) - Returns the natural logarithm of x.")
MUP_UNARY_FUNC(FunLog1p, "log1p", std::log1p, "log1p(x) - Returns log(1+x), accurate for small x too.")
// square root
MUP_UNARY_FUNC(FunSqrt, "sqrt", std::sqrt, "sqrt(x) - Returns the square root of x.")
MUP_UNARY_FUNC(FunCbrt, "cbrt", std::cbrt, "cbrt(x) - Returns the cube root of x.")
MUP_UNARY_FUNC(FunExp, "exp", std::exp, "exp(x) - Returns e to the power of x.")
MUP_UNARY_FUNC(FunExpm1, "expm1", std::expm1, "expm1(x) - Returns exp(x)-1, accurate for small x too.")
MUP_UNARY_FUNC(FunAbs, "abs", std::fabs, "abs(x) - Returns the absolute value of x.")
// rounding
MUP_UNARY_FUNC(FunRound, "round", Round,
               "round(x) - Returns x rounded to the nearest integer, 0.5 is rounded away from zero.")
MUP_UNARY_FUNC(FunFloor, "floor", Floor, "floor(x) - Returns x rounded towards negative infinity.")
MUP_UNARY_FUNC(FunCeil, "ceil", Ceil, "ceil(x) - Returns x rounded towards positive infinity.")
MUP_UNARY_FUNC(FunFix, "fix", Fix, "fix(x) - Returns x rounded towards zero.")
MUP_UNARY_FUNC(FunSign, "sign", Sign, "sign(x) - Returns the sign of x: -1, 0 or 1.")
// error function and gamma function
MUP_UNARY_FUNC(FunErf, "erf", std::erf, "erf(x) - Returns the error function of x.")
MUP_UNARY_FUNC(FunErfc, "erfc", std::erfc, "erfc(x) - Returns the complementary error function of x, 1-erf(x).")
MUP_UNARY_FUNC(FunGamma, "gamma", std::tgamma,
               "gamma(x) - Returns the gamma function of x, (x-1)! for positive integers.")
MUP_UNARY_FUNC(FunGammaLn, "gammaln", std::lgamma,
               "gammaln(x) - Returns the natural logarithm of the absolute value of gamma(x).")
#undef MUP_UNARY_FUNC

#define MUP_BINARY_FUNC(CLASS, IDENT, FUNC, DESC)                                                                   \
    CLASS::CLASS()                                                                                                  \
        : ICallback(cmFUNC, IDENT, 2)                                                                               \
    {                                                                                                               \
        SetRealForm(                                                                                                \
            roFUNCTION, [](const float_type *const *pArg) { return (float_type)FUNC(*pArg[0], *pArg[1]); }, false); \
    }                                                                                                               \
                                                                                                                    \
    void CLASS::Eval(ptr_val_type *stack, int argc, int /*nret*/)                                                   \
    {                                                                                                               \
        if (!EvalElementwise(stack, argc))                                                                          \
            Return(stack, 0, FUNC(GetReal(*this, stack, 0), GetReal(*this, stack, 1)));                             \
    }                                                                                                               \
                                                                                                                    \
    const char *CLASS::GetDesc() const { return DESC; }                                                             \
                                                                                                                    \
    IToken *CLASS::Clone() const { return new CLASS(*this); }

MUP_BINARY_FUNC(FunPow, "pow", std::pow, "pow(x, y) - Returns x to the power of y.")
MUP_BINARY_FUNC(FunHypot, "hypot", std::hypot, "hypot(x, y) - Returns the length of the vector [x y].")
MUP_BINARY_FUNC(FunAtan2, "atan2", std::atan2,
                "atan2(y, x) - Returns the angle of the point (x, y) in radians, from -pi to pi.")
MUP_BINARY_FUNC(FunFmod, "rem", std::fmod, "rem(x, y) - Returns the remainder of x/y with the sign of x.")
MUP_BINARY_FUNC(FunMod, "mod", Mod, "mod(x, y) - Returns the remainder of x/y with the sign of y.")
#undef MUP_BINARY_FUNC

// EXPR calculates the result from the standardized value "x" and the standard deviation "sigma"
#define MUP_NORMAL_DIST(CLASS, IDENT, EXPR, DESC)                                                        \
    CLASS::CLASS()                                                                                       \
        : ICallback(cmFUNC, IDENT, -1)                                                                   \
    {}                                                                                                   \
                                                                                                         \
    void CLASS::Eval(ptr_val_type *stack, int argc, int /*nret*/)                                        \
    {                                                                                                    \
        if (argc < 1 || argc > 3)                                                                        \
            throw ParserError(ErrorContext(ecINVALID_NUMBER_OF_PARAMETERS, GetExprPos(), GetIdent()));   \
                                                                                                         \
        if (EvalElementwise(stack, argc))                                                                \
            return;                                                                                      \
                                                                                                         \
        const float_type mu = (argc > 1) ? GetReal(*this, stack, 1) : 0;                                 \
        const float_type sigma = (argc > 2) ? GetReal(*this, stack, 2) : 1;                              \
        const float_type x = (GetReal(*this, stack, 0) - mu) / sigma;                                    \
        Return(stack, 0, sigma > 0 ? (float_type)(EXPR) : std::numeric_limits<float_type>::quiet_NaN()); \
    }                                                                                                    \
                                                                                                         \
    const char *CLASS::GetDesc() const { return DESC; }                                                  \
                                                                                                         \
    IToken *CLASS::Clone() const { return new CLASS(*this); }

MUP_NORMAL_DIST(FunNormPdf, "normpdf", std::exp(-x *x / 2) / (sigma * std::sqrt(2 * std::numbers::pi_v<float_type>)),
                "normpdf(x [, mu, sigma]) - Returns the probability density of the normal distribution.")
MUP_NORMAL_DIST(FunNormCdf, "normcdf", std::erfc(-x / std::numbers::sqrt2_v<float_type>) / 2,
                "normcdf(x [, mu, sigma]) - Returns the cumulative distribution function of the normal distribution.")
#undef MUP_NORMAL_DIST

} // namespace mup
