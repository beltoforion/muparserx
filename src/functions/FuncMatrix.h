/** \file
    \brief Definition of functions for complex valued operations.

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

#include "muparserx/ICallback.h"

namespace mup
{

//-----------------------------------------------------------------------
/** \brief Parser callback object for creating matrices consisting
             entirely of ones.
      \ingroup functions
  */
class FunMatrixOnes : public ICallback
{
public:
    FunMatrixOnes();
    virtual ~FunMatrixOnes();
    void Eval(ptr_val_type *stack, int argc, int nret) override;
    const char *GetDesc() const override;
    IToken *Clone() const override;
};

//-----------------------------------------------------------------------
/** \brief Parser callback object for creating matrices consisting
             entirely of zeros.
      \ingroup functions
  */
class FunMatrixZeros : public ICallback
{
public:
    FunMatrixZeros();
    virtual ~FunMatrixZeros();
    void Eval(ptr_val_type *stack, int argc, int nret) override;
    const char *GetDesc() const override;
    IToken *Clone() const override;
};

//-----------------------------------------------------------------------
/** \brief Parser callback object for creating unity matrices.
      \ingroup functions
  */
class FunMatrixEye : public ICallback
{
public:
    FunMatrixEye();
    virtual ~FunMatrixEye();
    void Eval(ptr_val_type *stack, int argc, int nret) override;
    const char *GetDesc() const override;
    IToken *Clone() const override;
};

//-----------------------------------------------------------------------
/** \brief Creates random numbers.
      \ingroup functions
  */
class FunMatrixRand : public ICallback
{
public:
    FunMatrixRand();
    void Eval(ptr_val_type *stack, int argc, int nret) override;
    const char *GetDesc() const override;
    IToken *Clone() const override;
}; // class FunMatrixRand

//-----------------------------------------------------------------------
/** \brief Creates normally distributed random numbers.
      \ingroup functions
  */
class FunMatrixRandn : public ICallback
{
public:
    FunMatrixRandn();
    void Eval(ptr_val_type *stack, int argc, int nret) override;
    const char *GetDesc() const override;
    IToken *Clone() const override;
}; // class FunMatrixRandn

//-----------------------------------------------------------------------
/** \brief Creates random integers.
      \ingroup functions
  */
class FunMatrixRandi : public ICallback
{
public:
    FunMatrixRandi();
    void Eval(ptr_val_type *stack, int argc, int nret) override;
    const char *GetDesc() const override;
    IToken *Clone() const override;
}; // class FunMatrixRandi

//-----------------------------------------------------------------------
/** \brief Determines the dimensions of a matrix.
      \ingroup functions
  */
class FunMatrixSize : public ICallback
{
public:
    FunMatrixSize();
    virtual ~FunMatrixSize();
    void Eval(ptr_val_type *stack, int argc, int nret) override;
    const char *GetDesc() const override;
    IToken *Clone() const override;
};

//------------------------------------------------------------------------------
/** \brief Sort the elements of a vector in ascending order.
      \ingroup functions
  */
class FunMatrixSort : public ICallback
{
public:
    FunMatrixSort();
    void Eval(ptr_val_type *stack, int argc, int nret) override;
    const char *GetDesc() const override;
    IToken *Clone() const override;
}; // class FunMatrixSort

//------------------------------------------------------------------------------
/** \brief Positions of all elements that are true or not zero.
      \ingroup functions
  */
class FunMatrixFind : public ICallback
{
public:
    FunMatrixFind();
    void Eval(ptr_val_type *stack, int argc, int nret) override;
    const char *GetDesc() const override;
    IToken *Clone() const override;
}; // class FunMatrixFind

//------------------------------------------------------------------------------
/** \brief Row of evenly spaced numbers.
      \ingroup functions
  */
class FunMatrixLinspace : public ICallback
{
public:
    FunMatrixLinspace();
    void Eval(ptr_val_type *stack, int argc, int nret) override;
    const char *GetDesc() const override;
    IToken *Clone() const override;
}; // class FunMatrixLinspace

//------------------------------------------------------------------------------
/** \brief Computes the inverse of a square matrix.
      \ingroup functions
  */
class FunMatrixInv : public ICallback
{
public:
    FunMatrixInv();
    void Eval(ptr_val_type *stack, int argc, int nret) override;
    const char *GetDesc() const override;
    IToken *Clone() const override;
}; // class FunMatrixInv

//------------------------------------------------------------------------------
/** \brief Computes the determinant of a square matrix.
      \ingroup functions
  */
class FunMatrixDet : public ICallback
{
public:
    FunMatrixDet();
    void Eval(ptr_val_type *stack, int argc, int nret) override;
    const char *GetDesc() const override;
    IToken *Clone() const override;
}; // class FunMatrixDet

} // namespace mup
