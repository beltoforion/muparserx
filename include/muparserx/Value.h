/** \file
    \brief Definition of basic types used by muParserX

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

//--- Standard includes ------------------------------------------------------------
#include <complex>
#include <list>

//--- Parser framework -------------------------------------------------------------
#include "IValue.h"
#include "Types.h"

namespace mup
{

//------------------------------------------------------------------------------
/** \brief Value class of muParserX

    This class represents a value to be used with muParserX. It's a Variant like
    class able to store a variety of types.
  */
class Value : public IValue
{
public:
    explicit Value(char cType = 'v');

    Value(int_type val);
    Value(bool val);
    Value(float_type val);
    Value(std::string val);
    Value(const char *val);
    Value(const cmplx_type &v);
    Value(const matrix_type &val);
    template <other_int_type T>
    Value(T val)
        : Value(static_cast<float_type>(val))
    {}
#ifdef MUP_LONG_DOUBLE
    Value(double val)
        : Value(static_cast<float_type>(val))
    {}
#endif

    // Array and Matrix constructors
    Value(int_type m, float_type v);
    Value(int_type m, int_type n, float_type v);

    Value(const Value &a_Val)
        : IValue(cmVAL)
        , m_psVal(nullptr)
        , m_pvVal(nullptr)
        , m_pCache(nullptr)
    {
        Assign(a_Val);
    }

    Value(const IValue &a_Val);
    Value &operator=(const Value &a_Val);

    virtual ~Value();

    IValue &At(int nRow, int nCol = 0) override;
    IValue &At(const IValue &row, const IValue &col) override;
    void SetElements(const std::vector<int> &pos, const IValue &val);

    IValue &operator=(int_type a_iVal) override;
    IValue &operator=(float_type a_fVal) override;
    IValue &operator=(std::string a_sVal) override;
    IValue &operator=(bool val) override;
    IValue &operator=(const matrix_type &a_vVal) override;
    IValue &operator=(const cmplx_type &val) override;
    virtual IValue &operator=(const char *a_szVal);
    template <other_int_type T> IValue &operator=(T val) { return *this = static_cast<float_type>(val); }
#ifdef MUP_LONG_DOUBLE
    IValue &operator=(double val) { return *this = static_cast<float_type>(val); }
#endif
    IValue &operator+=(const IValue &val) override;
    IValue &operator-=(const IValue &val) override;
    IValue &operator*=(const IValue &val) override;

    char GetType() const override;
    int_type GetInteger() const override;
    float_type GetFloat() const override;
    float_type GetImag() const override;
    bool GetBool() const override;
    const cmplx_type &GetComplex() const override;
    const std::string &GetString() const override;
    const matrix_type &GetMatrix() const override;
    int GetRows() const override;
    int GetCols() const override;

    bool IsVariable() const override;

    IToken *Clone() const override;
    Value *AsValue() override;

    std::string AsciiDump() const override;
    void BindToCache(ValueCache *pCache);

    // Direct access for the evaluation of real numbers
    const float_type *GetRealPtr() const { return reinterpret_cast<const float_type *>(&m_val); }
    const char *GetTypePtr() const { return &m_cType; }

    /** \brief Faster than an assignment but the value must not contain a string or matrix. */
    void SetScalar(float_type val, bool bBool)
    {
        m_val = cmplx_type(val, 0);
        m_cType = bBool ? 'b' : (val == ToInteger(val)) ? 'i' : 'f';
    }

    // Conversion operators
    operator cmplx_type() const;
    operator int_type() const;
    operator std::string() const;
    operator float_type() const;
    operator bool() const;

private:
    cmplx_type m_val;     ///< Member variable for storing the value of complex, float, int and boolean values
    std::string *m_psVal; ///< Variable for storing a string value
    matrix_type *m_pvVal; ///< A Vector for storing array variable content
    char m_cType;         ///< A byte indicating the type os the represented value
    EFlags m_iFlags;      ///< Additional flags
    ValueCache *m_pCache; ///< Pointer to the Value Cache

    void CheckType(char a_cType) const;

    // Keep scalar copies inline. Only strings and matrices need storage management.
    void Assign(const Value &ref)
    {
        if (this == &ref)
            return;

        m_val = ref.m_val;
        m_cType = ref.m_cType;
        m_iFlags = ref.m_iFlags;
        if (m_psVal || m_pvVal || ref.m_psVal || ref.m_pvVal)
            AssignStorage(ref);
    }

    void AssignStorage(const Value &ref);
    void Reset();

    void Release() override;
}; // class Value

} // namespace mup
