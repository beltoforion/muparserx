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

//--- Standard includes ----------------------------------------------------
#include <cstddef>
#include <utility>
#include <variant>
#include <vector>

//--- Parser framework -----------------------------------------------------
#include "FwdDecl.h"
#include "Types.h"
#include "MatrixError.h"

namespace mup
{

//-----------------------------------------------------------------------------------------------
/** \brief The matrix type of the parser.

  The elements are stored column by column. Matrices of real numbers, complex numbers or boolean
  values are packed, they contain nothing but the plain numbers. Everything else, that is all
  matrices with strings, uses a Value object for each element.

  The storage adapts to its content: A complex number turns a matrix of real numbers into a
  complex matrix, boolean values become 0 or 1 if they are combined with numbers.
*/
class Matrix
{
public:
    Matrix();
    Matrix(int rows, int cols);
    Matrix(int rows, const Value &value);
    Matrix(int rows, int cols, const Value &value);
    explicit Matrix(const std::vector<Value> &column);

    /** \param data The elements column by column, either float_type or cmplx_type */
    Matrix(int rows, int cols, std::vector<float_type> data);
    Matrix(int rows, int cols, std::vector<cmplx_type> data);

    Matrix(const Matrix &ref);
    Matrix(Matrix &&ref) noexcept;
    Matrix &operator=(const Matrix &ref);
    Matrix &operator=(Matrix &&ref) noexcept;
    ~Matrix();

    int GetRows() const { return m_nRows; }
    int GetCols() const { return m_nCols; }
    int GetDim() const;

    /** \brief Returns the kind of storage: 'f' real, 'c' complex, 'b' boolean or 'm' mixed */
    char GetType() const;

    /** \brief Direct access to packed numbers.
        \return The elements column by column or null if the matrix does not store elements of type T.
        \tparam T float_type or cmplx_type
    */
    template <typename T> const T *GetData() const
    {
        const std::vector<T> *pData = std::get_if<std::vector<T>>(&m_data);
        return pData ? pData->data() : nullptr;
    }

    template <typename T> T *GetData() { return const_cast<T *>(std::as_const(*this).template GetData<T>()); }

    const Value At(int row, int col = 0) const;
    void Get(int row, int col, IValue &out) const;
    void Set(int row, int col, const IValue &val);
    Value &Cell(int row, int col = 0);
    void Replace(const Matrix &ref);

    Matrix Pack() const;
    Matrix Select(const std::vector<int> &pos, int rows, int cols) const;
    void SetElements(const std::vector<int> &pos, const IValue &val);

    bool operator==(const Matrix &rhs) const;
    Matrix &operator+=(const Matrix &rhs);
    Matrix &operator-=(const Matrix &rhs);
    Matrix &operator*=(const Matrix &rhs);
    Matrix &operator*=(const IValue &scalar);

    Matrix &Pow(unsigned long long exponent);
    Matrix &Transpose();
    Matrix &Conjugate();

    /** \brief Maximum number of elements. A short expression must not be able to use up all memory. */
    static const int MAX_ELEMENTS = 100000000;

    static std::size_t CheckedSize(int rows, int cols);

private:
    /** \brief The order is significant: each type can store the elements of the previous ones. */
    enum EStorage
    {
        stBOOL,
        stREAL,
        stCMPLX,
        stMIXED
    };
    using data_type =
        std::variant<std::vector<bool>, std::vector<float_type>, std::vector<cmplx_type>, std::vector<Value>>;

    static EStorage StorageFor(const IValue &val);

    EStorage GetStorage() const { return static_cast<EStorage>(m_data.index()); }
    std::size_t ToIndex(int row, int col) const;
    void Widen(EStorage storage);
    void Narrow();
    void Store(std::size_t idx, const IValue &val);

    template <typename TOp> void Combine(const Matrix &rhs, TOp op);

    int m_nRows;
    int m_nCols;
    data_type m_data;
};

//---------------------------------------------------------------------------------------------
inline Matrix operator*(const Matrix &lhs, const Matrix &rhs) { return Matrix(lhs) *= rhs; }

//---------------------------------------------------------------------------------------------
inline Matrix operator+(const Matrix &lhs, const Matrix &rhs) { return Matrix(lhs) += rhs; }

//---------------------------------------------------------------------------------------------
inline Matrix operator-(const Matrix &lhs, const Matrix &rhs) { return Matrix(lhs) -= rhs; }

} // namespace mup
