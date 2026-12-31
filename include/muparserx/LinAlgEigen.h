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
#pragma once

/** \file
    \brief Adapter for the Eigen library (https://eigen.tuxfamily.org).

  This file is not used by muparserx itself. Include it in your own code if you
  want to use Eigen:

  \code
    ParserX p;
    p.SetLinAlg(std::make_shared<LinAlgEigen>());
  \endcode
*/

#include <algorithm>
#include <limits>
#include <Eigen/Dense>

#include "ILinAlg.h"

namespace mup
{

//------------------------------------------------------------------------------
/** \brief Linear algebra based on Eigen. */
class LinAlgEigen : public ILinAlg
{
public:
    virtual void Solve(const DenseMatrix<float_type> &A, const DenseMatrix<float_type> &B,
                       DenseMatrix<float_type> &X) const override
    {
        SolveAny(A, B, X);
    }

    virtual void Solve(const DenseMatrix<cmplx_type> &A, const DenseMatrix<cmplx_type> &B,
                       DenseMatrix<cmplx_type> &X) const override
    {
        SolveAny(A, B, X);
    }

    virtual float_type Det(const DenseMatrix<float_type> &A) const override { return ToEigen(A).determinant(); }
    virtual cmplx_type Det(const DenseMatrix<cmplx_type> &A) const override { return ToEigen(A).determinant(); }

private:
    template <typename T> using matrix = Eigen::Matrix<T, Eigen::Dynamic, Eigen::Dynamic>;

    template <typename T> static Eigen::Map<const matrix<T>> ToEigen(const DenseMatrix<T> &m)
    {
        return Eigen::Map<const matrix<T>>(m.Data(), m.GetRows(), m.GetCols());
    }

    template <typename T> static void SolveAny(const DenseMatrix<T> &A, const DenseMatrix<T> &B, DenseMatrix<T> &X)
    {
        Eigen::Map<matrix<T>> x(X.Data(), X.GetRows(), X.GetCols());

        if (A.GetRows() == A.GetCols())
        {
            const Eigen::PartialPivLU<matrix<T>> lu(ToEigen(A));
            if ((lu.matrixLU().diagonal().array() == T(0)).any() ||
                lu.rcond() < std::numeric_limits<float_type>::epsilon())
                throw SingularMatrixError();

            x = lu.solve(ToEigen(B));
        }
        else
        {
            Eigen::ColPivHouseholderQR<matrix<T>> qr(ToEigen(A));
            qr.setThreshold(std::numeric_limits<float_type>::epsilon() * std::max(A.GetRows(), A.GetCols()));
            if (qr.rank() < std::min(A.GetRows(), A.GetCols()))
                throw SingularMatrixError();

            x = qr.solve(ToEigen(B));
        }
    }
};

} // namespace mup
