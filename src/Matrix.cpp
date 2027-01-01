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
#include "muparserx/Matrix.h"

//--- Standard includes ----------------------------------------------------
#include <algorithm>
#include <cassert>
#include <climits>
#include <type_traits>

//--- Parser framework -----------------------------------------------------
#include "muparserx/Error.h"
#include "muparserx/Value.h"

namespace mup
{

//-----------------------------------------------------------------------------------------------
Matrix::Matrix()
    : Matrix(1, 1)
{}

//-----------------------------------------------------------------------------------------------
/** \brief Creates a matrix filled with zeros. */
Matrix::Matrix(int rows, int cols)
    : m_nRows(rows)
    , m_nCols(cols)
    , m_data(std::vector<float_type>(CheckedSize(rows, cols)))
{}

//-----------------------------------------------------------------------------------------------
Matrix::Matrix(int rows, const Value &value)
    : Matrix(rows, 1, value)
{}

//-----------------------------------------------------------------------------------------------
Matrix::Matrix(int rows, int cols, const Value &value)
    : m_nRows(rows)
    , m_nCols(cols)
    , m_data()
{
    const std::size_t size = CheckedSize(rows, cols);
    switch (StorageFor(value))
    {
    case stBOOL: m_data = std::vector<bool>(size, value.GetBool()); break;
    case stREAL: m_data = std::vector<float_type>(size, value.GetFloat()); break;
    case stCMPLX: m_data = std::vector<cmplx_type>(size, value.GetComplex()); break;
    case stMIXED: m_data = std::vector<Value>(size, value); break;
    }
}

//-----------------------------------------------------------------------------------------------
Matrix::Matrix(const std::vector<Value> &column)
    : m_nRows(static_cast<int>(column.size()))
    , m_nCols(1)
    , m_data(column)
{
    *this = Pack();
}

//-----------------------------------------------------------------------------------------------
Matrix::Matrix(int rows, int cols, std::vector<float_type> data)
    : m_nRows(rows)
    , m_nCols(cols)
    , m_data(std::move(data))
{
    if (std::get<stREAL>(m_data).size() != CheckedSize(rows, cols))
        throw MatrixError("Invalid matrix dimensions");
}

//-----------------------------------------------------------------------------------------------
Matrix::Matrix(int rows, int cols, std::vector<cmplx_type> data)
    : m_nRows(rows)
    , m_nCols(cols)
    , m_data(std::move(data))
{
    if (std::get<stCMPLX>(m_data).size() != CheckedSize(rows, cols))
        throw MatrixError("Invalid matrix dimensions");

    Narrow();
}

//-----------------------------------------------------------------------------------------------
// These functions require the complete type Value
Matrix::Matrix(const Matrix &ref) = default;
Matrix::Matrix(Matrix &&ref) noexcept = default;
Matrix &Matrix::operator=(const Matrix &ref) = default;
Matrix &Matrix::operator=(Matrix &&ref) noexcept = default;
Matrix::~Matrix() = default;

//-----------------------------------------------------------------------------------------------
std::size_t Matrix::CheckedSize(int rows, int cols)
{
    if (rows < 0 || cols < 0)
        throw MatrixError("Invalid matrix dimensions");

    if (cols > 0 && rows > MAX_ELEMENTS / cols)
        throw ParserError(ErrorContext(ecMATRIX_TOO_LARGE));

    return static_cast<std::size_t>(rows) * static_cast<std::size_t>(cols);
}

//-----------------------------------------------------------------------------------------------
Matrix::EStorage Matrix::StorageFor(const IValue &val)
{
    switch (val.GetType())
    {
    case 'b': return stBOOL;
    case 'i':
    case 'f': return stREAL;
    case 'c': return val.IsComplex() ? stCMPLX : stREAL;
    default: return stMIXED;
    }
}

//-----------------------------------------------------------------------------------------------
std::size_t Matrix::ToIndex(int row, int col) const
{
    assert(row >= 0 && row < m_nRows && col >= 0 && col < m_nCols);
    return static_cast<std::size_t>(col) * m_nRows + row;
}

//-----------------------------------------------------------------------------------------------
/** \brief Make sure the matrix is able to store elements of a certain type. */
void Matrix::Widen(EStorage storage)
{
    if (GetStorage() >= storage)
        return;

    // The matrix must not change if there is not enough memory
    data_type out;
    std::visit(
        [&](const auto &src) {
            typedef typename std::decay_t<decltype(src)>::value_type T;
            if constexpr (std::is_same_v<T, bool>)
            {
                if (storage == stREAL)
                    out = std::vector<float_type>(src.begin(), src.end());
            }

            if constexpr (std::is_same_v<T, bool> || std::is_same_v<T, float_type>)
            {
                if (storage == stCMPLX)
                {
                    std::vector<cmplx_type> buf(src.size());
                    for (std::size_t i = 0; i < src.size(); ++i)
                        buf[i] = static_cast<float_type>(src[i]);

                    out = std::move(buf);
                }
            }

            if constexpr (!std::is_same_v<T, Value>)
            {
                if (storage == stMIXED)
                {
                    std::vector<Value> buf;
                    buf.reserve(src.size());
                    for (std::size_t i = 0; i < src.size(); ++i)
                        buf.push_back(Value(static_cast<T>(src[i])));

                    out = std::move(buf);
                }
            }
        },
        m_data);

    m_data = std::move(out);
}

//-----------------------------------------------------------------------------------------------
/** \brief Turn a complex matrix into a real one if there are no imaginary parts. */
void Matrix::Narrow()
{
    const std::vector<cmplx_type> *pData = std::get_if<stCMPLX>(&m_data);
    if (!pData || std::any_of(pData->begin(), pData->end(), [](const cmplx_type &v) { return v.imag() != 0; }))
        return;

    std::vector<float_type> out(pData->size());
    for (std::size_t i = 0; i < out.size(); ++i)
        out[i] = (*pData)[i].real();

    m_data = std::move(out);
}

//-----------------------------------------------------------------------------------------------
/** \brief Write an element, requires a suitable storage. */
void Matrix::Store(std::size_t idx, const IValue &val)
{
    switch (GetStorage())
    {
    case stBOOL: std::get<stBOOL>(m_data)[idx] = val.GetBool(); break;
    case stREAL: std::get<stREAL>(m_data)[idx] = val.GetFloat(); break;
    case stCMPLX:
        std::get<stCMPLX>(m_data)[idx] = (val.GetType() == 'c') ? val.GetComplex() : cmplx_type(val.GetFloat());
        break;
    case stMIXED: std::get<stMIXED>(m_data)[idx] = Value(val); break;
    }
}

//-----------------------------------------------------------------------------------------------
int Matrix::GetDim() const
{
    if (m_nCols == 1)
        return (m_nRows == 1) ? 0 : 1;

    return 2;
}

//-----------------------------------------------------------------------------------------------
char Matrix::GetType() const
{
    static const char types[] = {'b', 'f', 'c', 'm'};
    return types[GetStorage()];
}

//-----------------------------------------------------------------------------------------------
/** \brief Returns a copy of an element. */
const Value Matrix::At(int row, int col) const
{
    const std::size_t idx = ToIndex(row, col);
    return std::visit(
        [&](const auto &data) {
            typedef typename std::decay_t<decltype(data)>::value_type T;
            return Value(static_cast<const T &>(data[idx]));
        },
        m_data);
}

//-----------------------------------------------------------------------------------------------
/** \brief Copy an element to an existing value. */
void Matrix::Get(int row, int col, IValue &out) const
{
    const std::size_t idx = ToIndex(row, col);
    std::visit(
        [&](const auto &data) {
            typedef typename std::decay_t<decltype(data)>::value_type T;
            if constexpr (std::is_same_v<T, Value>)
                out = static_cast<const IValue &>(data[idx]);
            else
                out = static_cast<T>(data[idx]);
        },
        m_data);
}

//-----------------------------------------------------------------------------------------------
/** \brief Change an element. The storage of the matrix is changed if necessary. */
void Matrix::Set(int row, int col, const IValue &val)
{
    if (val.IsMatrix())
        throw MatrixError("A matrix can not be an element of another matrix");

    Widen(StorageFor(val));
    Store(ToIndex(row, col), val);
}

//-----------------------------------------------------------------------------------------------
/** \brief Returns a reference to an element.

  There are no such objects in packed matrices. The matrix will use a Value for each element from
  now on, this requires more memory and is slower. Use Set to avoid this.
  The reference remains valid unless the size of the matrix is changed or the matrix is modified
  with the operators of this class. Expressions assigning values to the matrix or to some of its
  elements do not invalidate the reference.
*/
Value &Matrix::Cell(int row, int col)
{
    Widen(stMIXED);
    return std::get<stMIXED>(m_data)[ToIndex(row, col)];
}

//-----------------------------------------------------------------------------------------------
/** \brief Copy the content of another matrix but do not invalidate references returned by Cell. */
void Matrix::Replace(const Matrix &ref)
{
    if (GetStorage() != stMIXED || m_nRows != ref.m_nRows || m_nCols != ref.m_nCols)
    {
        *this = ref;
        return;
    }

    for (int col = 0; col < m_nCols; ++col)
    {
        for (int row = 0; row < m_nRows; ++row)
            Store(ToIndex(row, col), ref.At(row, col));
    }
}

//-----------------------------------------------------------------------------------------------
/** \brief Returns a copy using packed storage if the elements permit it. */
Matrix Matrix::Pack() const
{
    const std::vector<Value> *pData = std::get_if<stMIXED>(&m_data);
    if (!pData)
        return *this;

    EStorage storage = stBOOL;
    for (const Value &val : *pData)
        storage = std::max(storage, StorageFor(val));

    if (storage == stMIXED)
        return *this;

    Matrix out(m_nRows, m_nCols, Value(false));
    out.Widen(storage);
    for (std::size_t i = 0; i < pData->size(); ++i)
        out.Store(i, (*pData)[i]);

    return out;
}

//-----------------------------------------------------------------------------------------------
/** \brief Create a matrix from selected elements.
    \param pos The positions of the elements, zero based and counted column by column
*/
Matrix Matrix::Select(const std::vector<int> &pos, int rows, int cols) const
{
    Matrix out(0, 0);
    std::visit(
        [&](const auto &src) {
            std::decay_t<decltype(src)> buf;
            buf.reserve(pos.size());
            for (int p : pos)
                buf.push_back(src[p]);

            out.m_data = std::move(buf);
        },
        m_data);

    assert(CheckedSize(rows, cols) == pos.size());
    out.m_nRows = rows;
    out.m_nCols = cols;
    out.Narrow();
    return out;
}

//-----------------------------------------------------------------------------------------------
/** \brief Change selected elements.
    \param pos The positions of the elements, zero based and counted column by column
    \param val Either a single value for all elements or a matrix with one value for each of them
*/
void Matrix::SetElements(const std::vector<int> &pos, const IValue &val)
{
    if (pos.empty())
        return;

    // val may refer to this matrix: v([3 1 2]) = v
    const Matrix src = val.IsMatrix() ? val.GetMatrix().Pack() : Matrix(1, 1, Value(val));
    const std::size_t size = CheckedSize(src.m_nRows, src.m_nCols);
    if (size != 1 && size != pos.size())
        throw MatrixError("Matrix dimension mismatch");

    bool bMixesTypes = false;
    if (std::vector<Value> *pData = std::get_if<stMIXED>(&m_data))
        bMixesTypes = ((*pData)[pos[0]].GetType() == 'b') != (src.GetStorage() == stBOOL);

    Widen(src.GetStorage());
    if (size == 1)
    {
        const Value elem = src.At(0);
        for (int p : pos)
            Store(p, elem);
    }
    else
    {
        for (std::size_t i = 0; i < pos.size(); ++i)
            Store(pos[i], src.At(static_cast<int>(i % src.m_nRows), static_cast<int>(i / src.m_nRows)));
    }

    // Packed matrices do this on their own: boolean values become numbers if there are other numbers
    if (bMixesTypes && Pack().GetStorage() > stBOOL && Pack().GetStorage() < stMIXED)
    {
        for (Value &v : std::get<stMIXED>(m_data))
        {
            if (v.GetType() == 'b')
                v = v.GetFloat();
        }
    }
}

//-----------------------------------------------------------------------------------------------
bool Matrix::operator==(const Matrix &rhs) const
{
    if (m_nRows != rhs.m_nRows || m_nCols != rhs.m_nCols)
        return false;

    const std::vector<float_type> *p1 = std::get_if<stREAL>(&m_data), *p2 = std::get_if<stREAL>(&rhs.m_data);
    if (p1 && p2)
        return *p1 == *p2;

    for (int col = 0; col < m_nCols; ++col)
    {
        for (int row = 0; row < m_nRows; ++row)
        {
            if (At(row, col) != rhs.At(row, col))
                return false;
        }
    }

    return true;
}

//-----------------------------------------------------------------------------------------------
/** \brief Apply an operator to the elements of two matrices having the same size. */
template <typename TOp> void Matrix::Combine(const Matrix &rhs, TOp op)
{
    if (m_nRows != rhs.m_nRows || m_nCols != rhs.m_nCols)
        throw MatrixError("Matrix dimension mismatch");

    *this = Pack();
    Matrix buf = rhs.Pack();

    // Only numbers can be calculated with. The operators of Value deal with everything else.
    EStorage storage = std::max(GetStorage(), buf.GetStorage());
    if (GetStorage() == stBOOL || buf.GetStorage() == stBOOL)
        storage = stMIXED;

    Widen(storage);
    buf.Widen(storage);
    std::visit(
        [&](auto &dst) {
            typedef std::decay_t<decltype(dst)> vec_type;
            if constexpr (!std::is_same_v<vec_type, std::vector<bool>>)
            {
                const vec_type &src = std::get<vec_type>(buf.m_data);
                for (std::size_t i = 0; i < dst.size(); ++i)
                    op(dst[i], src[i]);
            }
        },
        m_data);

    Narrow();
}

//-----------------------------------------------------------------------------------------------
Matrix &Matrix::operator+=(const Matrix &rhs)
{
    Combine(rhs, [](auto &a, const auto &b) { a += b; });
    return *this;
}

//-----------------------------------------------------------------------------------------------
Matrix &Matrix::operator-=(const Matrix &rhs)
{
    Combine(rhs, [](auto &a, const auto &b) { a -= b; });
    return *this;
}

//-----------------------------------------------------------------------------------------------
Matrix &Matrix::operator*=(const IValue &scalar)
{
    *this = Pack();

    const EStorage storage = StorageFor(scalar);
    if (GetStorage() == stBOOL || storage == stBOOL || storage == stMIXED)
        Widen(stMIXED);
    else
        Widen(storage);

    std::visit(
        [&](auto &data) {
            typedef typename std::decay_t<decltype(data)>::value_type T;
            if constexpr (std::is_same_v<T, Value>)
            {
                for (Value &v : data)
                    v *= scalar;
            }
            else if constexpr (std::is_same_v<T, cmplx_type>)
            {
                for (cmplx_type &v : data)
                {
                    if (storage == stCMPLX)
                        v *= scalar.GetComplex();
                    else
                        v *= scalar.GetFloat();
                }
            }
            else if constexpr (std::is_same_v<T, float_type>)
            {
                const float_type factor = scalar.GetFloat();
                for (float_type &v : data)
                    v *= factor;
            }
        },
        m_data);

    Narrow();
    return *this;
}

//-----------------------------------------------------------------------------------------------
/** \brief Matrix multiplication. */
Matrix &Matrix::operator*=(const Matrix &rhs)
{
    if (m_nCols != rhs.m_nRows)
        throw MatrixError("Matrix dimensions don't allow multiplication");

    *this = Pack();
    Matrix buf = rhs.Pack();

    EStorage storage = std::max(GetStorage(), buf.GetStorage());
    if (GetStorage() == stBOOL || buf.GetStorage() == stBOOL)
        storage = stMIXED;

    Widen(storage);
    buf.Widen(storage);
    std::visit(
        [&](auto &a) {
            typedef std::decay_t<decltype(a)> vec_type;
            using T = typename vec_type::value_type;
            if constexpr (!std::is_same_v<T, bool>)
            {
                const vec_type &b = std::get<vec_type>(buf.m_data);
                const std::size_t rows = m_nRows, num = m_nCols, cols = buf.m_nCols;

                // The innermost loop runs along the columns, this is the order in memory
                vec_type out(CheckedSize(m_nRows, buf.m_nCols), T(0.0));
                for (std::size_t c = 0; c < cols; ++c)
                {
                    for (std::size_t k = 0; k < num; ++k)
                    {
                        const T &factor = b[c * num + k];
                        for (std::size_t r = 0; r < rows; ++r)
                            out[c * rows + r] += a[k * rows + r] * factor;
                    }
                }

                a = std::move(out);
            }
        },
        m_data);

    m_nCols = buf.m_nCols;
    Narrow();
    return *this;
}

//-----------------------------------------------------------------------------------------------
/** \brief Raise a square matrix to the power of a non negative integer. */
Matrix &Matrix::Pow(unsigned long long exponent)
{
    if (m_nRows != m_nCols)
        throw MatrixError("Square matrix expected");

    Matrix base(*this);
    Matrix out(m_nRows, m_nCols);
    for (int i = 0; i < m_nRows; ++i)
        out.Set(i, i, Value(1.0));

    // Exponentiation by squaring
    while (exponent > 0)
    {
        if (exponent & 1)
            out *= base;

        exponent >>= 1;
        if (exponent > 0)
            base *= base;
    }

    return *this = std::move(out);
}

//-----------------------------------------------------------------------------------------------
Matrix &Matrix::Transpose()
{
    // The elements of a vector do not have to be moved
    if (m_nRows != 1 && m_nCols != 1)
    {
        std::visit(
            [&](auto &data) {
                const auto src = data;
                std::size_t idx = 0;
                for (int row = 0; row < m_nRows; ++row)
                {
                    for (int col = 0; col < m_nCols; ++col)
                        data[idx++] = src[ToIndex(row, col)];
                }
            },
            m_data);
    }

    std::swap(m_nRows, m_nCols);
    return *this;
}

//-----------------------------------------------------------------------------------------------
/** \brief Replace complex values with their conjugate.

  Real values are left alone. Their imaginary part would become -0, this changes the result
  of functions like sqrt.
*/
Matrix &Matrix::Conjugate()
{
    std::visit(
        [&](auto &data) {
            typedef typename std::decay_t<decltype(data)>::value_type T;
            if constexpr (std::is_same_v<T, cmplx_type>)
            {
                for (cmplx_type &v : data)
                {
                    if (v.imag() != 0)
                        v = std::conj(v);
                }
            }
            else if constexpr (std::is_same_v<T, Value>)
            {
                for (Value &v : data)
                {
                    if (v.IsComplex())
                        v = std::conj(v.GetComplex());
                }
            }
        },
        m_data);

    return *this;
}

} // namespace mup
