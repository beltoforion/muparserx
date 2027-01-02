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
#pragma once

#include "muparserx/ICallback.h"

namespace mup
{

//------------------------------------------------------------------------------
/** \brief Parser function callback for determining the size of an array.
      \ingroup functions
  */
class FunParserID : public ICallback
{
public:
    FunParserID();
    void Eval(ptr_val_type *stack, int argc, int nret) override;
    const char *GetDesc() const override;
    IToken *Clone() const override;
}; // class FunParserID

//------------------------------------------------------------------------------
/** \brief Determine maximal value from the parameter list.
      \ingroup functions
  */
class FunMax : public ICallback
{
public:
    FunMax();
    void Eval(ptr_val_type *stack, int argc, int nret) override;
    const char *GetDesc() const override;
    IToken *Clone() const override;
}; // class FunMax

//------------------------------------------------------------------------------
/** \brief Determine minimal value from the parameter list.
      \ingroup functions
  */
class FunMin : public ICallback
{
public:
    FunMin();
    void Eval(ptr_val_type *stack, int argc, int nret) override;
    const char *GetDesc() const override;
    IToken *Clone() const override;
}; // class FunMin

//------------------------------------------------------------------------------
/** \brief Parser callback for summing up all function arguments.
      \ingroup functions
  */
class FunSum : public ICallback
{
public:
    FunSum();
    void Eval(ptr_val_type *stack, int argc, int nret) override;
    const char *GetDesc() const override;
    IToken *Clone() const override;
}; // class FunSum

//------------------------------------------------------------------------------
/** \brief Cumulated sums of the elements of a vector.
      \ingroup functions
  */
class FunCumsum : public ICallback
{
public:
    FunCumsum();
    void Eval(ptr_val_type *stack, int argc, int nret) override;
    const char *GetDesc() const override;
    IToken *Clone() const override;
}; // class FunCumsum

//------------------------------------------------------------------------------
/** \brief Parser callback for multiplying all function arguments.
      \ingroup functions
  */
class FunProd : public ICallback
{
public:
    FunProd();
    void Eval(ptr_val_type *stack, int argc, int nret) override;
    const char *GetDesc() const override;
    IToken *Clone() const override;
}; // class FunProd

//------------------------------------------------------------------------------
/** \brief Mean value of all function arguments.
      \ingroup functions
  */
class FunMean : public ICallback
{
public:
    FunMean();
    void Eval(ptr_val_type *stack, int argc, int nret) override;
    const char *GetDesc() const override;
    IToken *Clone() const override;
}; // class FunMean

//------------------------------------------------------------------------------
/** \brief Median of all function arguments.
      \ingroup functions
  */
class FunMedian : public ICallback
{
public:
    FunMedian();
    void Eval(ptr_val_type *stack, int argc, int nret) override;
    const char *GetDesc() const override;
    IToken *Clone() const override;
}; // class FunMedian

//------------------------------------------------------------------------------
/** \brief Variance of the elements of a vector.
      \ingroup functions
  */
class FunVar : public ICallback
{
public:
    FunVar();
    void Eval(ptr_val_type *stack, int argc, int nret) override;
    const char *GetDesc() const override;
    IToken *Clone() const override;
}; // class FunVar

//------------------------------------------------------------------------------
/** \brief Standard deviation of the elements of a vector.
      \ingroup functions
  */
class FunStd : public ICallback
{
public:
    FunStd();
    void Eval(ptr_val_type *stack, int argc, int nret) override;
    const char *GetDesc() const override;
    IToken *Clone() const override;
}; // class FunStd

//------------------------------------------------------------------------------
/** \brief Length of a vector.
      \ingroup functions
  */
class FunNorm : public ICallback
{
public:
    FunNorm();
    void Eval(ptr_val_type *stack, int argc, int nret) override;
    const char *GetDesc() const override;
    IToken *Clone() const override;
}; // class FunNorm

//------------------------------------------------------------------------------
/** \brief Scalar product of two vectors.
      \ingroup functions
  */
class FunDot : public ICallback
{
public:
    FunDot();
    void Eval(ptr_val_type *stack, int argc, int nret) override;
    const char *GetDesc() const override;
    IToken *Clone() const override;
}; // class FunDot

//------------------------------------------------------------------------------
/** \brief Cross product of two vectors with three elements.
      \ingroup functions
  */
class FunCross : public ICallback
{
public:
    FunCross();
    void Eval(ptr_val_type *stack, int argc, int nret) override;
    const char *GetDesc() const override;
    IToken *Clone() const override;
}; // class FunCross

//------------------------------------------------------------------------------
/** \brief Parser function callback for determining the number of elements of an array.
      \ingroup functions
  */
class FunNumel : public ICallback
{
public:
    FunNumel();
    void Eval(ptr_val_type *stack, int argc, int nret) override;
    const char *GetDesc() const override;
    IToken *Clone() const override;
}; // class FunNumel

//------------------------------------------------------------------------------
/** \brief Check if a value is not a number.
      \ingroup functions
  */
class FunIsNan : public ICallback
{
public:
    FunIsNan();
    void Eval(ptr_val_type *stack, int argc, int nret) override;
    const char *GetDesc() const override;
    IToken *Clone() const override;
}; // class FunIsNan

//------------------------------------------------------------------------------
/** \brief Check if a value is infinite.
      \ingroup functions
  */
class FunIsInf : public ICallback
{
public:
    FunIsInf();
    void Eval(ptr_val_type *stack, int argc, int nret) override;
    const char *GetDesc() const override;
    IToken *Clone() const override;
}; // class FunIsInf

//------------------------------------------------------------------------------
/** \brief Greatest common divisor and Bezout coefficients.
      \ingroup functions
  */
class FunGcd : public ICallback
{
public:
    FunGcd();
    void Eval(ptr_val_type *stack, int argc, int nret) override;
    const char *GetDesc() const override;
    IToken *Clone() const override;
}; // class FunGcd

//------------------------------------------------------------------------------
/** \brief Least common multiple.
      \ingroup functions
  */
class FunLcm : public ICallback
{
public:
    FunLcm();
    void Eval(ptr_val_type *stack, int argc, int nret) override;
    const char *GetDesc() const override;
    IToken *Clone() const override;
}; // class FunLcm

//------------------------------------------------------------------------------
/** \brief Binomial coefficient.
      \ingroup functions
  */
class FunNchoosek : public ICallback
{
public:
    FunNchoosek();
    void Eval(ptr_val_type *stack, int argc, int nret) override;
    const char *GetDesc() const override;
    IToken *Clone() const override;
}; // class FunNchoosek

//------------------------------------------------------------------------------
/** \brief Bitwise exclusive or.
      \ingroup functions
  */
class FunBitXor : public ICallback
{
public:
    FunBitXor();
    void Eval(ptr_val_type *stack, int argc, int nret) override;
    const char *GetDesc() const override;
    IToken *Clone() const override;
}; // class FunBitXor

//------------------------------------------------------------------------------
/** \brief Bitwise complement.
      \ingroup functions
  */
class FunBitCmp : public ICallback
{
public:
    FunBitCmp();
    void Eval(ptr_val_type *stack, int argc, int nret) override;
    const char *GetDesc() const override;
    IToken *Clone() const override;
}; // class FunBitCmp

//------------------------------------------------------------------------------
/** \brief Convert cartesian into polar coordinates.
      \ingroup functions
  */
class FunCart2Pol : public ICallback
{
public:
    FunCart2Pol();
    void Eval(ptr_val_type *stack, int argc, int nret) override;
    const char *GetDesc() const override;
    IToken *Clone() const override;
}; // class FunCart2Pol

//------------------------------------------------------------------------------
/** \brief Convert polar into cartesian coordinates.
      \ingroup functions
  */
class FunPol2Cart : public ICallback
{
public:
    FunPol2Cart();
    void Eval(ptr_val_type *stack, int argc, int nret) override;
    const char *GetDesc() const override;
    IToken *Clone() const override;
}; // class FunPol2Cart

//------------------------------------------------------------------------------
/** \brief Check if any element of a boolean vector is true.
      \ingroup functions
  */
class FunAny : public ICallback
{
public:
    FunAny();
    void Eval(ptr_val_type *stack, int argc, int nret) override;
    const char *GetDesc() const override;
    IToken *Clone() const override;
}; // class FunAny

//------------------------------------------------------------------------------
/** \brief Check if all elements of a boolean vector are true.
      \ingroup functions
  */
class FunAll : public ICallback
{
public:
    FunAll();
    void Eval(ptr_val_type *stack, int argc, int nret) override;
    const char *GetDesc() const override;
    IToken *Clone() const override;
}; // class FunAll

} // namespace mup
