/*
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
*/
#ifndef MP_OPRT_MATRIX_H
#define MP_OPRT_MATRIX_H

/** \file 
    \brief Definitions of classes used as callbacks for matrix operators. 
*/


#include <cmath>
#include "mpIOprt.h"
#include "mpValue.h"
#include "mpError.h"


MUP_NAMESPACE_START

  //-----------------------------------------------------------------------------------------------
  class OprtTranspose : public IOprtPostfix
  {
  public:
    /** \param a_bConjugate If true complex values are replaced with their conjugate */
    OprtTranspose(const char_type *a_szIdent = _T("'"), bool a_bConjugate = true);
    virtual void Eval(ptr_val_type *stack, int argc, int nret) override;
    virtual const char_type* GetDesc() const override;
    virtual IToken* Clone() const override;

  private:
    bool m_bConjugate;
  }; 

  //-----------------------------------------------------------------------------------------------
  /** \brief Creates a matrix from a literal such as [1,2;3,4].

    The elements may be matrices too, in this case they are concatenated.
  */
  class OprtCreateArray : public ICallback
  {
  public:
      /** \param rows The number of elements in each row of the literal */
      explicit OprtCreateArray(const std::vector<int> &rows);
	  virtual void Eval(ptr_val_type *stack, int argc, int nret) override;
	  virtual const char_type* GetDesc() const override;
	  virtual IToken* Clone() const override;

  private:
      std::vector<int> m_rows;
  };

  //-----------------------------------------------------------------------------------------------
  /** \brief Creates a row vector from a range, either "a:b" or "a:step:b".
  */
  class OprtColon : public IOprtBin
  {
  public:
    OprtColon();
    bool AddStep();
    virtual void Eval(ptr_val_type *stack, int argc, int nret) override;
    virtual const char_type* GetDesc() const override;
    virtual IToken* Clone() const override;
  }; 

  //-----------------------------------------------------------------------------------------------
  /** \brief Left division, A\b is the solution of A*x = b. 
  */
  class OprtLeftDiv : public IOprtBin
  {
  public:
    OprtLeftDiv();
    virtual void Eval(ptr_val_type *stack, int argc, int nret) override;
    virtual const char_type* GetDesc() const override;
    virtual IToken* Clone() const override;
  }; 
MUP_NAMESPACE_END

#endif
