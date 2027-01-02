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
#pragma once

#include "muparserx/ICallback.h"

namespace mup
{

//-----------------------------------------------------------------------
/** \brief Parser callback object for returning the real part of a complex number.
    \ingroup functions
*/
class FunCmplxReal : public ICallback
{
public:
    FunCmplxReal();
    void Eval(ptr_val_type *stack, int argc, int nret) override;
    const char *GetDesc() const override;
    IToken *Clone() const override;
};

//-----------------------------------------------------------------------
/** \brief Parser callback object for returning the imaginary part of a complex number.
    \ingroup functions
*/
class FunCmplxImag : public ICallback
{
public:
    FunCmplxImag();
    void Eval(ptr_val_type *stack, int argc, int nret) override;
    const char *GetDesc() const override;
    IToken *Clone() const override;
};

//-----------------------------------------------------------------------
/** \brief Parser callback object for returning the complex conjugate of
           the complex number.
    \ingroup functions
*/
class FunCmplxConj : public ICallback
{
public:
    FunCmplxConj();
    void Eval(ptr_val_type *stack, int argc, int nret) override;
    const char *GetDesc() const override;
    IToken *Clone() const override;
};

//-----------------------------------------------------------------------
/** \brief Parser callback object for returning the phase angle
           (or angular component) of a complex number, expressed in radians.
    \ingroup functions
*/
class FunCmplxArg : public ICallback
{
public:
    FunCmplxArg();
    void Eval(ptr_val_type *stack, int argc, int nret) override;
    const char *GetDesc() const override;
    IToken *Clone() const override;
};

//-----------------------------------------------------------------------
class FunCmplxCos : public ICallback
{
public:
    FunCmplxCos();
    void Eval(ptr_val_type *stack, int argc, int nret) override;
    const char *GetDesc() const override;
    IToken *Clone() const override;
};

//-----------------------------------------------------------------------
class FunCmplxSin : public ICallback
{
public:
    FunCmplxSin();
    void Eval(ptr_val_type *stack, int argc, int nret) override;
    const char *GetDesc() const override;
    IToken *Clone() const override;
};

//-----------------------------------------------------------------------
class FunCmplxCosH : public ICallback
{
public:
    FunCmplxCosH();
    void Eval(ptr_val_type *stack, int argc, int nret) override;
    const char *GetDesc() const override;
    IToken *Clone() const override;
};

//-----------------------------------------------------------------------
class FunCmplxSinH : public ICallback
{
public:
    FunCmplxSinH();
    void Eval(ptr_val_type *stack, int argc, int nret) override;
    const char *GetDesc() const override;
    IToken *Clone() const override;
};

//-----------------------------------------------------------------------
class FunCmplxTan : public ICallback
{
public:
    FunCmplxTan();
    void Eval(ptr_val_type *stack, int argc, int nret) override;
    const char *GetDesc() const override;
    IToken *Clone() const override;
};

//-----------------------------------------------------------------------
class FunCmplxTanH : public ICallback
{
public:
    FunCmplxTanH();
    void Eval(ptr_val_type *stack, int argc, int nret) override;
    const char *GetDesc() const override;
    IToken *Clone() const override;
};

//-----------------------------------------------------------------------
/** \brief Parser callback for calculating the arcus sine of a complex number.
    \ingroup functions
*/
class FunCmplxASin : public ICallback
{
public:
    FunCmplxASin();
    void Eval(ptr_val_type *stack, int argc, int nret) override;
    const char *GetDesc() const override;
    IToken *Clone() const override;
};

//-----------------------------------------------------------------------
/** \brief Parser callback for calculating the arcus cosine of a complex number.
    \ingroup functions
*/
class FunCmplxACos : public ICallback
{
public:
    FunCmplxACos();
    void Eval(ptr_val_type *stack, int argc, int nret) override;
    const char *GetDesc() const override;
    IToken *Clone() const override;
};

//-----------------------------------------------------------------------
/** \brief Parser callback for calculating the arcus tangens of a complex number.
    \ingroup functions
*/
class FunCmplxATan : public ICallback
{
public:
    FunCmplxATan();
    void Eval(ptr_val_type *stack, int argc, int nret) override;
    const char *GetDesc() const override;
    IToken *Clone() const override;
};

//-----------------------------------------------------------------------
/** \brief Parser callback for calculating the hyperbolic arcus sine of a complex number.
    \ingroup functions
*/
class FunCmplxASinH : public ICallback
{
public:
    FunCmplxASinH();
    void Eval(ptr_val_type *stack, int argc, int nret) override;
    const char *GetDesc() const override;
    IToken *Clone() const override;
};

//-----------------------------------------------------------------------
/** \brief Parser callback for calculating the hyperbolic arcus cosine of a complex number.
    \ingroup functions
*/
class FunCmplxACosH : public ICallback
{
public:
    FunCmplxACosH();
    void Eval(ptr_val_type *stack, int argc, int nret) override;
    const char *GetDesc() const override;
    IToken *Clone() const override;
};

//-----------------------------------------------------------------------
/** \brief Parser callback for calculating the hyperbolic arcus tangens of a complex number.
    \ingroup functions
*/
class FunCmplxATanH : public ICallback
{
public:
    FunCmplxATanH();
    void Eval(ptr_val_type *stack, int argc, int nret) override;
    const char *GetDesc() const override;
    IToken *Clone() const override;
};

//-----------------------------------------------------------------------
class FunCmplxSqrt : public ICallback
{
public:
    FunCmplxSqrt();
    void Eval(ptr_val_type *stack, int argc, int nret) override;
    const char *GetDesc() const override;
    IToken *Clone() const override;
};

//-----------------------------------------------------------------------
class FunCmplxExp : public ICallback
{
public:
    FunCmplxExp();
    void Eval(ptr_val_type *stack, int argc, int nret) override;
    const char *GetDesc() const override;
    IToken *Clone() const override;
};

//-----------------------------------------------------------------------
class FunCmplxLn : public ICallback
{
public:
    FunCmplxLn();
    void Eval(ptr_val_type *stack, int argc, int nret) override;
    const char *GetDesc() const override;
    IToken *Clone() const override;
};

//-----------------------------------------------------------------------
class FunCmplxLog : public ICallback
{
public:
    FunCmplxLog();
    void Eval(ptr_val_type *stack, int argc, int nret) override;
    const char *GetDesc() const override;
    IToken *Clone() const override;
};

//-----------------------------------------------------------------------
class FunCmplxLog10 : public ICallback
{
public:
    FunCmplxLog10();
    void Eval(ptr_val_type *stack, int argc, int nret) override;
    const char *GetDesc() const override;
    IToken *Clone() const override;
};

//-----------------------------------------------------------------------
class FunCmplxLog2 : public ICallback
{
public:
    FunCmplxLog2();
    void Eval(ptr_val_type *stack, int argc, int nret) override;
    const char *GetDesc() const override;
    IToken *Clone() const override;
};

//-----------------------------------------------------------------------
class FunCmplxAbs : public ICallback
{
public:
    FunCmplxAbs();
    void Eval(ptr_val_type *stack, int argc, int nret) override;
    const char *GetDesc() const override;
    IToken *Clone() const override;
};

//-----------------------------------------------------------------------
class FunCmplxPow : public ICallback
{
public:
    FunCmplxPow();
    void Eval(ptr_val_type *stack, int argc, int nret) override;
    const char *GetDesc() const override;
    IToken *Clone() const override;
};

} // namespace mup
