#pragma once

/** \file
    \brief Definition of the virtual base class used for all parser values.

<pre>
               __________                                 ____  ___
    _____  __ _\______   \_____ _______  ______ __________\   \/  /
   /     \|  |  \     ___/\__  \\_  __ \/  ___// __ \_  __ \     /
  |  Y Y  \  |  /    |     / __ \|  | \/\___ \\  ___/|  | \/     \
  |__|_|  /____/|____|    (____  /__|  /____  >\___  >__| /___/\  \
        \/                     \/           \/     \/           \_/
  Copyright (C) 2026 Ingo Berg, et al.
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
#include "IToken.h"
#include "FwdDecl.h"
#include "Matrix.h"

namespace mup
{

/** \brief Interface to be implemented by all classes representing values.

  IValue is the common base class of both the Value and Variable classes.
*/
class IValue : public IToken
{
    friend std::ostream &operator<<(std::ostream &a_Stream, const IValue &a_Val);
    friend std::wostream &operator<<(std::wostream &a_Stream, const IValue &a_Val);

public:
    explicit IValue(ECmdCode a_iCode);
    IValue(ECmdCode a_iCode, const std::string &a_sIdent);

    bool operator==(const IValue &a_Val) const;
    bool operator!=(const IValue &a_Val) const;
    bool operator<(const IValue &a_Val) const;
    bool operator>(const IValue &a_Val) const;
    bool operator<=(const IValue &a_Val) const;
    bool operator>=(const IValue &a_Val) const;

    ICallback *AsICallback() override;
    IValue *AsIValue() override;
    virtual Value *AsValue() = 0;

    virtual IValue &operator=(int_type val) = 0;
    virtual IValue &operator=(float_type val) = 0;
    virtual IValue &operator=(std::string val) = 0;
    virtual IValue &operator=(bool val) = 0;
    virtual IValue &operator=(const cmplx_type &val) = 0;
    virtual IValue &operator=(const matrix_type &val) = 0;
    IValue &operator=(const IValue &ref);
    template <other_int_type T> IValue &operator=(T val) { return *this = static_cast<float_type>(val); }
#ifdef MUP_LONG_DOUBLE
    IValue &operator=(double val) { return *this = static_cast<float_type>(val); }
#endif

    virtual IValue &operator+=(const IValue &ref) = 0;
    virtual IValue &operator-=(const IValue &ref) = 0;
    virtual IValue &operator*=(const IValue &ref) = 0;

    /** \brief Returns a reference to a matrix element, row and column are zero based.

        The reference permits to modify the element. For this reason the matrix can no longer use
        packed storage. If you just need the value use GetMatrix().At(row, col), large matrices
        should be created with matrix_type and assigned as a whole.
    */
    virtual IValue &At(int nRow, int nCol = 0) = 0;
    virtual IValue &At(const IValue &nRows, const IValue &nCols) = 0;

    virtual int_type GetInteger() const = 0;

    /** \brief Returns the real part of a number, the imaginary part of complex numbers is ignored. */
    virtual float_type GetFloat() const = 0;

    virtual float_type GetImag() const = 0;
    virtual bool GetBool() const = 0;
    virtual const cmplx_type &GetComplex() const = 0;
    virtual const std::string &GetString() const = 0;
    virtual const matrix_type &GetMatrix() const = 0;

    /** \brief Returns a character describing the content.

          - 'i': real number without fractional part that fits into an int_type
          - 'f': any other real number, including infinity and Nan
          - 'c': complex number with an imaginary part that is not zero
          - 'b': boolean value
          - 's': string
          - 'm': matrix
          - 'v': no value

        This depends on the value and not on the C++ type it was created from: Value(2.0) is an 'i'.
        Use IsNonComplexScalar for accepting any real number.
      */
    virtual char GetType() const = 0;

    virtual int GetRows() const = 0;
    virtual int GetCols() const = 0;

    std::string ToString() const override;

    virtual bool IsVariable() const = 0;

    /** \brief Returns true if the type is either floating point or interger.
        \throw nothrow
    */
    inline bool IsNonComplexScalar() const
    {
        char t = GetType();
        return t == 'f' || t == 'i';
    }

    /** \brief Returns true if this value is a number, boolean values are not. \sa IsScalarOrBool
        \throw nothrow
    */
    inline bool IsScalar() const
    {
        char t = GetType();
        return t == 'f' || t == 'i' || t == 'c';
    }

    /** \brief Returns true if this value represents a scalar value or a boolean value.

        Added to fix #117
    */
    inline bool IsScalarOrBool() const
    {
        char t = GetType();
        return IsScalar() || t == 'b';
    }

    /** \brief Returns true if this value is a noncomplex integer.
        \throw nothrow
    */
    inline bool IsInteger() const
    {
        // checking the type is is insufficient. The integer could be disguised
        // as a float or a complex value
        return IsScalar() && GetImag() == 0 && GetFloat() == ToInteger(GetFloat());
    }

    /** \brief Returns true if this value is an array.
        \throw nothrow
    */
    inline bool IsMatrix() const { return GetType() == 'm'; }

    /** \brief Returns true if this value is a complex value.
        \throw nothrow
    */
    inline bool IsComplex() const { return GetType() == 'c' && GetImag() != 0; }

    /** \brief Returns true if this value is a string value.
        \throw nothrow
    */
    inline bool IsString() const { return GetType() == 's'; }

protected:
    ~IValue() override;
}; // class IValue

Value operator+(const IValue &lhs, const IValue &rhs);
Value operator-(const IValue &lhs, const IValue &rhs);
Value operator*(const IValue &lhs, const IValue &rhs);

} // namespace mup
