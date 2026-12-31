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
    Copyright (C) 2023, Ingo Berg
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
#include "mpLinAlg.h"

//--- Standard includes ----------------------------------------------------
#include <algorithm>
#include <cmath>
#include <complex>
#include <limits>
#include <utility>
#include <vector>

//--- Parser framework -----------------------------------------------------
#include "mpValue.h"
#include "mpError.h"


MUP_NAMESPACE_START

namespace
{
    const float_type c_eps = std::numeric_limits<float_type>::epsilon();

    float_type Conj(float_type v) { return v; }
    cmplx_type Conj(const cmplx_type &v) { return std::conj(v); }

    //-----------------------------------------------------------------------
    template<typename T>
    void SwapRows(DenseMatrix<T> &m, int r1, int r2)
    {
        for (int c = 0; r1 != r2 && c < m.GetCols(); ++c)
            std::swap(m.At(r1, c), m.At(r2, c));
    }

    //-----------------------------------------------------------------------
    /** \brief Largest sum of the absolute values in a column. */
    template<typename T>
    float_type Norm1(const DenseMatrix<T> &m)
    {
        float_type norm = 0;
        for (int c = 0; c < m.GetCols(); ++c)
        {
            float_type sum = 0;
            for (int r = 0; r < m.GetRows(); ++r)
                sum += std::abs(m.At(r, c));

            norm = std::max(norm, sum);
        }

        return norm;
    }

    //-----------------------------------------------------------------------
    /** \brief Solve R*X = B for an upper triangular matrix. The solution replaces the first rows of B. */
    template<typename T>
    void SolveUpper(const DenseMatrix<T> &R, int n, DenseMatrix<T> &B)
    {
        for (int c = 0; c < B.GetCols(); ++c)
        {
            for (int k = n - 1; k >= 0; --k)
            {
                B.At(k, c) /= R.At(k, k);
                for (int r = 0; r < k; ++r)
                    B.At(r, c) -= R.At(r, k) * B.At(k, c);
            }
        }
    }

    //-----------------------------------------------------------------------
    /** \brief LU decomposition of a square matrix with partial pivoting. */
    template<typename T>
    struct LU
    {
        DenseMatrix<T> m;
        std::vector<int> pivot;
        bool singular = false; ///< true if one of the pivot elements is zero
        T det = T(1);

        explicit LU(const DenseMatrix<T> &A)
            :m(A)
            ,pivot(A.GetRows())
        {
            const int n = m.GetRows();
            for (int k = 0; k < n; ++k)
            {
                int p = k;
                for (int r = k + 1; r < n; ++r)
                {
                    if (std::abs(m.At(r, k)) > std::abs(m.At(p, k)))
                        p = r;
                }

                pivot[k] = p;
                SwapRows(m, k, p);
                det *= (p == k) ? m.At(k, k) : -m.At(k, k);
                if (m.At(k, k) == T(0))
                {
                    singular = true;
                    continue;
                }

                for (int r = k + 1; r < n; ++r)
                    m.At(r, k) /= m.At(k, k);

                for (int c = k + 1; c < n; ++c)
                {
                    for (int r = k + 1; r < n; ++r)
                        m.At(r, c) -= m.At(r, k) * m.At(k, c);
                }
            }
        }

        void Solve(DenseMatrix<T> &B) const
        {
            const int n = m.GetRows();
            for (int k = 0; k < n; ++k)
                SwapRows(B, k, pivot[k]);

            for (int c = 0; c < B.GetCols(); ++c)
            {
                for (int k = 0; k < n; ++k)
                {
                    for (int r = k + 1; r < n; ++r)
                        B.At(r, c) -= m.At(r, k) * B.At(k, c);
                }
            }

            SolveUpper(m, n, B);
        }
    };

    //-----------------------------------------------------------------------
    template<typename T>
    void SolveSquare(const DenseMatrix<T> &A, const DenseMatrix<T> &B, DenseMatrix<T> &X)
    {
        const LU<T> lu(A);
        if (lu.singular)
            throw SingularMatrixError();

        // The reciprocal condition number tells if there is a meaningful solution
        DenseMatrix<T> inv(A.GetRows(), A.GetRows());
        for (int i = 0; i < A.GetRows(); ++i)
            inv.At(i, i) = T(1);

        lu.Solve(inv);
        if (1 / Norm1(inv) / Norm1(A) < c_eps)
            throw SingularMatrixError();

        X = B;
        lu.Solve(X);
    }

    //-----------------------------------------------------------------------
    /** \brief Least squares solution using Householder reflections with column pivoting. */
    template<typename T>
    void SolveLeastSquares(DenseMatrix<T> A, DenseMatrix<T> B, DenseMatrix<T> &X)
    {
        const int rows = A.GetRows(), cols = A.GetCols(), num = std::min(rows, cols);
        std::vector<int> perm(cols);
        for (int c = 0; c < cols; ++c)
            perm[c] = c;

        std::vector<T> v(rows);
        float_type maxNorm = 0;
        for (int k = 0; k < num; ++k)
        {
            // Continue with the column having the largest remaining norm
            int p = k;
            float_type norm = -1;
            for (int c = k; c < cols; ++c)
            {
                float_type sum = 0;
                for (int r = k; r < rows; ++r)
                    sum += std::norm(A.At(r, c));

                if (sum > norm)
                {
                    norm = sum;
                    p = c;
                }
            }

            norm = std::sqrt(norm);
            maxNorm = std::max(maxNorm, norm);
            if (norm <= c_eps * std::max(rows, cols) * maxNorm)
                throw SingularMatrixError();

            std::swap(perm[k], perm[p]);
            for (int r = 0; p != k && r < rows; ++r)
                std::swap(A.At(r, k), A.At(r, p));

            // Reflect column k onto the k-th axis
            const T diag = A.At(k, k);
            const float_type absDiag = std::abs(diag);
            const T alpha = (absDiag == 0) ? T(-norm) : -diag / absDiag * norm;
            for (int r = k; r < rows; ++r)
                v[r] = A.At(r, k);

            v[k] -= alpha;
            const float_type scale = norm * (norm + absDiag);

            auto reflect = [&](DenseMatrix<T> &m, int firstCol)
            {
                for (int c = firstCol; c < m.GetCols(); ++c)
                {
                    T sum = T(0);
                    for (int r = k; r < rows; ++r)
                        sum += Conj(v[r]) * m.At(r, c);

                    sum /= scale;
                    for (int r = k; r < rows; ++r)
                        m.At(r, c) -= sum * v[r];
                }
            };

            reflect(A, k + 1);
            reflect(B, 0);
            A.At(k, k) = alpha;
        }

        SolveUpper(A, num, B);

        // Unknowns that are not needed for the solution remain 0
        for (int c = 0; c < B.GetCols(); ++c)
        {
            for (int k = 0; k < num; ++k)
                X.At(perm[k], c) = B.At(k, c);
        }
    }

    //-----------------------------------------------------------------------
    template<typename T>
    void SolveAny(const DenseMatrix<T> &A, const DenseMatrix<T> &B, DenseMatrix<T> &X)
    {
        if (A.GetRows() == A.GetCols())
            SolveSquare(A, B, X);
        else
            SolveLeastSquares(A, B, X);
    }

    //-----------------------------------------------------------------------
    const IValue& GetElement(const IValue &val, int row, int col)
    {
        if (val.IsMatrix())
            return val.GetArray().At(row, col);

        return val;
    }

    //-----------------------------------------------------------------------
    /** \brief Returns true if there are complex elements. All elements must be numbers. */
    bool HasComplex(const IValue &val)
    {
        bool bComplex = false;
        for (int c = 0; c < val.GetCols(); ++c)
        {
            for (int r = 0; r < val.GetRows(); ++r)
            {
                const IValue &elem = GetElement(val, r, c);
                if (!elem.IsScalar())
                    throw ParserError(ErrorContext(ecTYPE_CONFLICT, -1, elem.ToString(), elem.GetType(), 'c', 1));

                bComplex |= elem.IsComplex();
            }
        }

        return bComplex;
    }

    //-----------------------------------------------------------------------
    void Assign(float_type &v, const IValue &val) { v = val.GetFloat(); }
    void Assign(cmplx_type &v, const IValue &val) { v = val.GetComplex(); }

    //-----------------------------------------------------------------------
    template<typename T>
    DenseMatrix<T> ToDense(const IValue &val)
    {
        DenseMatrix<T> m(val.GetRows(), val.GetCols());
        for (int c = 0; c < m.GetCols(); ++c)
        {
            for (int r = 0; r < m.GetRows(); ++r)
                Assign(m.At(r, c), GetElement(val, r, c));
        }

        return m;
    }

    //-----------------------------------------------------------------------
    template<typename T>
    matrix_type Solve(const ILinAlg &linalg, const DenseMatrix<T> &A, const DenseMatrix<T> &B)
    {
        DenseMatrix<T> X(A.GetCols(), B.GetCols());
        try
        {
            linalg.Solve(A, B, X);
        }
        catch (SingularMatrixError &)
        {
            throw ParserError(ErrorContext(ecSINGULAR_MATRIX));
        }

        matrix_type out(X.GetRows(), X.GetCols());
        for (int r = 0; r < X.GetRows(); ++r)
        {
            for (int c = 0; c < X.GetCols(); ++c)
                out.At(r, c) = X.At(r, c) + T(0); // turns -0 into 0
        }

        return out;
    }

    //-----------------------------------------------------------------------
    template<typename T>
    matrix_type Inverse(const ILinAlg &linalg, const IValue &A)
    {
        DenseMatrix<T> identity(A.GetRows(), A.GetRows());
        for (int i = 0; i < A.GetRows(); ++i)
            identity.At(i, i) = T(1);

        return Solve(linalg, ToDense<T>(A), identity);
    }

    //-----------------------------------------------------------------------
    void CheckSquare(const IValue &A)
    {
        if (A.GetRows() != A.GetCols())
            throw MatrixError("Square matrix expected");
    }
}

//-----------------------------------------------------------------------
//
//  class LinAlg
//
//-----------------------------------------------------------------------

void LinAlg::Solve(const DenseMatrix<float_type> &A, const DenseMatrix<float_type> &B, DenseMatrix<float_type> &X) const
{
    SolveAny(A, B, X);
}

//-----------------------------------------------------------------------
void LinAlg::Solve(const DenseMatrix<cmplx_type> &A, const DenseMatrix<cmplx_type> &B, DenseMatrix<cmplx_type> &X) const
{
    SolveAny(A, B, X);
}

//-----------------------------------------------------------------------
float_type LinAlg::Det(const DenseMatrix<float_type> &A) const
{
    return LU<float_type>(A).det;
}

//-----------------------------------------------------------------------
cmplx_type LinAlg::Det(const DenseMatrix<cmplx_type> &A) const
{
    return LU<cmplx_type>(A).det;
}

//-----------------------------------------------------------------------
//
//  Connection to the parser
//
//-----------------------------------------------------------------------

/** \brief Solve A*X = B. */
matrix_type LinSolve(const ILinAlg &linalg, const IValue &A, const IValue &B)
{
    const bool bComplexA = HasComplex(A), bComplexB = HasComplex(B);
    if (A.GetRows() != B.GetRows())
        throw MatrixError("Matrix dimension mismatch");

    if (bComplexA || bComplexB)
        return Solve(linalg, ToDense<cmplx_type>(A), ToDense<cmplx_type>(B));

    return Solve(linalg, ToDense<float_type>(A), ToDense<float_type>(B));
}

//-----------------------------------------------------------------------
matrix_type LinInverse(const ILinAlg &linalg, const IValue &A)
{
    CheckSquare(A);
    return HasComplex(A) ? Inverse<cmplx_type>(linalg, A) : Inverse<float_type>(linalg, A);
}

//-----------------------------------------------------------------------
Value LinDet(const ILinAlg &linalg, const IValue &A)
{
    CheckSquare(A);
    if (HasComplex(A))
        return Value(linalg.Det(ToDense<cmplx_type>(A)));

    return Value(linalg.Det(ToDense<float_type>(A)));
}

MUP_NAMESPACE_END
