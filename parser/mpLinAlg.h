/** \file
    \brief Definition of functions for complex valued operations.

    <pre>
               __________                                 ____  ___
    _____  __ _\______   \_____ _______  ______ __________\   \/  /
    /     \|  |  \     ___/\__  \\_  __ \/  ___// __ \_  __ \     /
    |  Y Y  \  |  /    |     / __ \|  | \/\___ \\  ___/|  | \/     \
    |__|_|  /____/|____|    (____  /__|  /____  >\___  >__| /___/\  \
          \/                     \/           \/     \/           \_/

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
#ifndef MUP_LINALG_H
#define MUP_LINALG_H

#include "mpILinAlg.h"
#include "mpFwdDecl.h"


MUP_NAMESPACE_START

  //------------------------------------------------------------------------------
  /** \brief The built-in linear algebra, it does not depend on other libraries. 

    Square systems are solved with a LU decomposition, all others with a QR 
    decomposition.
  */
  class LinAlg : public ILinAlg
  {
  public:
    virtual void Solve(const DenseMatrix<float_type> &A, const DenseMatrix<float_type> &B, DenseMatrix<float_type> &X) const override;
    virtual void Solve(const DenseMatrix<cmplx_type> &A, const DenseMatrix<cmplx_type> &B, DenseMatrix<cmplx_type> &X) const override;
    virtual float_type Det(const DenseMatrix<float_type> &A) const override;
    virtual cmplx_type Det(const DenseMatrix<cmplx_type> &A) const override;
  };

  //------------------------------------------------------------------------------
  // The connection between the values of the parser and ILinAlg. 
  // Scalars are treated as matrices with a single element.
  matrix_type LinSolve(const ILinAlg &linalg, const IValue &A, const IValue &B);
  matrix_type LinInverse(const ILinAlg &linalg, const IValue &A);
  Value LinDet(const ILinAlg &linalg, const IValue &A);

MUP_NAMESPACE_END

#endif
