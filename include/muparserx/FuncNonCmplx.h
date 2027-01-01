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
#pragma once

#include "ICallback.h"

/** \defgroup functions Function callback objects.

  This group lists the objects representing parser functions.
*/

namespace mup
{

#define MUP_UNARY_FUNC_DEF(CLASS)                                    \
    class CLASS : public ICallback                                   \
    {                                                                \
    public:                                                          \
        CLASS();                                                     \
        void Eval(ptr_val_type *stack, int argc, int nret) override; \
        const char *GetDesc() const override;                        \
        IToken *Clone() const override;                              \
    };

MUP_UNARY_FUNC_DEF(FunSin)
MUP_UNARY_FUNC_DEF(FunCos)
MUP_UNARY_FUNC_DEF(FunTan)
MUP_UNARY_FUNC_DEF(FunCot)
// arcus functions
MUP_UNARY_FUNC_DEF(FunASin)
MUP_UNARY_FUNC_DEF(FunACos)
MUP_UNARY_FUNC_DEF(FunATan)
// hyperbolic functions
MUP_UNARY_FUNC_DEF(FunSinH)
MUP_UNARY_FUNC_DEF(FunCosH)
MUP_UNARY_FUNC_DEF(FunTanH)
MUP_UNARY_FUNC_DEF(FunCotH)
// hyperbolic arcus functions
MUP_UNARY_FUNC_DEF(FunASinH)
MUP_UNARY_FUNC_DEF(FunACosH)
MUP_UNARY_FUNC_DEF(FunATanH)
// logarithm functions
MUP_UNARY_FUNC_DEF(FunLog)
MUP_UNARY_FUNC_DEF(FunLog10)
MUP_UNARY_FUNC_DEF(FunLog2)
MUP_UNARY_FUNC_DEF(FunLn)
// square root
MUP_UNARY_FUNC_DEF(FunSqrt)
MUP_UNARY_FUNC_DEF(FunCbrt)
MUP_UNARY_FUNC_DEF(FunExp)
MUP_UNARY_FUNC_DEF(FunAbs)
// rounding
MUP_UNARY_FUNC_DEF(FunRound)
MUP_UNARY_FUNC_DEF(FunRint)
MUP_UNARY_FUNC_DEF(FunFloor)
MUP_UNARY_FUNC_DEF(FunCeil)
MUP_UNARY_FUNC_DEF(FunFix)
MUP_UNARY_FUNC_DEF(FunSign)
// normal distribution
MUP_UNARY_FUNC_DEF(FunErf)
MUP_UNARY_FUNC_DEF(FunErfc)
MUP_UNARY_FUNC_DEF(FunGamma)
MUP_UNARY_FUNC_DEF(FunNormPdf)
MUP_UNARY_FUNC_DEF(FunNormCdf)
#undef MUP_UNARY_FUNC_DEF

#define MUP_BINARY_FUNC_DEF(CLASS)                                   \
    class CLASS : public ICallback                                   \
    {                                                                \
    public:                                                          \
        CLASS();                                                     \
        void Eval(ptr_val_type *stack, int argc, int nret) override; \
        const char *GetDesc() const override;                        \
        IToken *Clone() const override;                              \
    };

MUP_BINARY_FUNC_DEF(FunPow)
MUP_BINARY_FUNC_DEF(FunHypot)
MUP_BINARY_FUNC_DEF(FunAtan2)
MUP_BINARY_FUNC_DEF(FunFmod)
MUP_BINARY_FUNC_DEF(FunRemainder)
MUP_BINARY_FUNC_DEF(FunMod)
#undef MUP_BINARY_FUNC_DEF

} // namespace mup
