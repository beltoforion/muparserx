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
static float_type Rint(float_type x) { return std::floor(x + (float_type)0.5) + 0; }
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
        SetRealForm(roFUNCTION, MUP_REAL_FUNC(FUNC));             \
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
MUP_UNARY_FUNC(FunSin, "sin", std::sin, "sine function")
MUP_UNARY_FUNC(FunCos, "cos", std::cos, "cosine function")
MUP_UNARY_FUNC(FunTan, "tan", std::tan, "tangens function")
MUP_UNARY_FUNC(FunCot, "cot", 1 / std::tan, "cotangens function")
// arcus functions
MUP_UNARY_FUNC(FunASin, "asin", std::asin, "arcus sine")
MUP_UNARY_FUNC(FunACos, "acos", std::acos, "arcus cosine")
MUP_UNARY_FUNC(FunATan, "atan", std::atan, "arcus tangens")
// hyperbolic functions
MUP_UNARY_FUNC(FunSinH, "sinh", std::sinh, "hyperbolic sine")
MUP_UNARY_FUNC(FunCosH, "cosh", std::cosh, "hyperbolic cosine")
MUP_UNARY_FUNC(FunTanH, "tanh", std::tanh, "hyperbolic tangens")
MUP_UNARY_FUNC(FunCotH, "coth", 1 / std::tanh, "hyperbolic cotangens")
// hyperbolic arcus functions
MUP_UNARY_FUNC(FunASinH, "asinh", std::asinh, "hyperbolic arcus sine")
MUP_UNARY_FUNC(FunACosH, "acosh", std::acosh, "hyperbolic arcus cosine")
MUP_UNARY_FUNC(FunATanH, "atanh", std::atanh, "hyperbolic arcus tangens")
// logarithm functions
MUP_UNARY_FUNC(FunLog, "log", std::log, "Natural logarithm")
MUP_UNARY_FUNC(FunLog10, "log10", std::log10, "Logarithm base 10")
MUP_UNARY_FUNC(FunLog2, "log2", std::log2, "Logarithm base 2")
MUP_UNARY_FUNC(FunLn, "ln", std::log, "Natural logarithm")
// square root
MUP_UNARY_FUNC(FunSqrt, "sqrt", std::sqrt, "sqrt(x) - square root of x")
MUP_UNARY_FUNC(FunCbrt, "cbrt", std::cbrt, "cbrt(x) - cubic root of x")
MUP_UNARY_FUNC(FunExp, "exp", std::exp, "exp(x) - e to the power of x")
MUP_UNARY_FUNC(FunAbs, "abs", std::fabs, "abs(x) - absolute value of x")
// rounding
MUP_UNARY_FUNC(FunRound, "round", Round, "round(x) - Rounds to the nearest integer, 0.5 is rounded away from zero.")
MUP_UNARY_FUNC(FunRint, "rint", Rint, "rint(x) - Rounds to the nearest integer, 0.5 is rounded up.")
MUP_UNARY_FUNC(FunFloor, "floor", Floor, "floor(x) - Rounds towards negative infinity.")
MUP_UNARY_FUNC(FunCeil, "ceil", Ceil, "ceil(x) - Rounds towards positive infinity.")
MUP_UNARY_FUNC(FunFix, "fix", Fix, "fix(x) - Rounds towards zero.")
MUP_UNARY_FUNC(FunSign, "sign", Sign, "sign(x) - Returns -1, 0 or 1.")
// error function and gamma function
MUP_UNARY_FUNC(FunErf, "erf", std::erf, "erf(x) - error function")
MUP_UNARY_FUNC(FunErfc, "erfc", std::erfc, "erfc(x) - complementary error function, 1-erf(x)")
MUP_UNARY_FUNC(FunGamma, "gamma", std::tgamma, "gamma(x) - gamma function, (x-1)! for positive integers")
#undef MUP_UNARY_FUNC

#define MUP_BINARY_FUNC(CLASS, IDENT, FUNC, DESC)                                                                    \
    CLASS::CLASS()                                                                                                   \
        : ICallback(cmFUNC, IDENT, 2)                                                                                \
    {                                                                                                                \
        SetRealForm(roFUNCTION, [](const float_type *const *pArg) { return (float_type)FUNC(*pArg[0], *pArg[1]); }); \
    }                                                                                                                \
                                                                                                                     \
    void CLASS::Eval(ptr_val_type *stack, int argc, int /*nret*/)                                                    \
    {                                                                                                                \
        if (!EvalElementwise(stack, argc))                                                                           \
            Return(stack, 0, FUNC(GetReal(*this, stack, 0), GetReal(*this, stack, 1)));                              \
    }                                                                                                                \
                                                                                                                     \
    const char *CLASS::GetDesc() const { return DESC; }                                                              \
                                                                                                                     \
    IToken *CLASS::Clone() const { return new CLASS(*this); }

MUP_BINARY_FUNC(FunPow, "pow", std::pow, "pow(x, y) - raise x to the power of y")
MUP_BINARY_FUNC(FunHypot, "hypot", std::hypot, "hypot(x, y) - compute the length of the vector x,y")
MUP_BINARY_FUNC(FunAtan2, "atan2", std::atan2, "arcus tangens with quadrant fix")
MUP_BINARY_FUNC(FunFmod, "fmod", std::fmod, "fmod(x, y) - floating point remainder of x / y")
MUP_BINARY_FUNC(FunRemainder, "remainder", std::remainder, "remainder(x, y) - IEEE remainder of x / y")
MUP_BINARY_FUNC(FunMod, "mod", Mod, "mod(x, y) - remainder of x / y with the sign of y")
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
                "normpdf(x [, mu, sigma]) - probability density of the normal distribution")
MUP_NORMAL_DIST(FunNormCdf, "normcdf", std::erfc(-x / std::numbers::sqrt2_v<float_type>) / 2,
                "normcdf(x [, mu, sigma]) - cumulative distribution function of the normal distribution")
#undef MUP_NORMAL_DIST

} // namespace mup
