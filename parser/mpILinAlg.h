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
#ifndef MUP_ILINALG_H
#define MUP_ILINALG_H

//--- Standard includes ----------------------------------------------------
#include <cstddef>
#include <vector>

//--- Parser framework -----------------------------------------------------
#include "mpTypes.h"
#include "mpMatrixError.h"


MUP_NAMESPACE_START

  //------------------------------------------------------------------------------
  /** \brief A matrix of plain numbers, stored column by column without gaps. 

    This is the memory layout expected by LAPACK and by Eigen.
  */
  template<typename T>
  class DenseMatrix
  {
  public:
    DenseMatrix(int rows, int cols)
      :m_nRows(rows)
      ,m_nCols(cols)
      ,m_vData(static_cast<std::size_t>(rows) * cols)
    {}

    int GetRows() const { return m_nRows; }
    int GetCols() const { return m_nCols; }

    T* Data()             { return m_vData.data(); }
    const T* Data() const { return m_vData.data(); }

    T& At(int row, int col)             { return m_vData[static_cast<std::size_t>(col) * m_nRows + row]; }
    const T& At(int row, int col) const { return m_vData[static_cast<std::size_t>(col) * m_nRows + row]; }

  private:
    int m_nRows;
    int m_nCols;
    std::vector<T> m_vData;
  };

  //------------------------------------------------------------------------------
  /** \brief To be thrown by ILinAlg::Solve if there is no unique solution. */
  class SingularMatrixError : public MatrixError
  {
  public:
    SingularMatrixError()
      :MatrixError("Singular matrix")
    {}
  };

  //------------------------------------------------------------------------------
  /** \brief Interface for the linear algebra used by A\b, inv, det and A^-1. 

    Implement this interface to use the library of your choice and activate it 
    with ParserXBase::SetLinAlg. Copies of a parser share the object, its methods 
    may be called from several threads at the same time.
  */
  class ILinAlg
  {
  public:
    virtual ~ILinAlg() = default;

    /** \brief Solve A*X = B.
        \param X [out] The solution, has the proper size already.
        \throw SingularMatrixError if A is singular, close to singular or if it does not have full rank.

      A and B have the same number of rows. If A is not a square matrix the solution 
      must minimize the squared error.
    */
    virtual void Solve(const DenseMatrix<float_type> &A, const DenseMatrix<float_type> &B, DenseMatrix<float_type> &X) const = 0;
    virtual void Solve(const DenseMatrix<cmplx_type> &A, const DenseMatrix<cmplx_type> &B, DenseMatrix<cmplx_type> &X) const = 0;

    /** \brief Returns the determinant of a square matrix. */
    virtual float_type Det(const DenseMatrix<float_type> &A) const = 0;
    virtual cmplx_type Det(const DenseMatrix<cmplx_type> &A) const = 0;
  };

MUP_NAMESPACE_END

#endif
