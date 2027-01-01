/** \file
    \brief Implementation of the virtual base class used for all parser values.

    <pre>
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
    </pre>
    */
#include "muparserx/IValue.h"

//--- Standard includes ------------------------------------------------------
#include <cassert>
#include <functional>
#include <iostream>
#include <iomanip>
#include <limits>

//--- muParserX framework -----------------------------------------------------
#include "muparserx/Value.h"
#include "muparserx/Error.h"
#include "muparserx/Value.h"

namespace mup
{

//---------------------------------------------------------------------------
/** \brief Overloaded streaming operator for outputting the value type
           into an std::ostream.
           \param a_Stream The stream object
           \param a_Val The value object to be streamed

           This function is only present if MUP_USE_WIDE_STRING is not defined.
           */
std::ostream &operator<<(std::ostream &a_Stream, const IValue &a_Val) { return a_Stream << a_Val.ToString(); }

//---------------------------------------------------------------------------------------------
Value operator+(const IValue &lhs, const IValue &rhs) { return Value(lhs) += rhs; }

//---------------------------------------------------------------------------------------------
Value operator-(const IValue &lhs, const IValue &rhs) { return Value(lhs) -= rhs; }

//---------------------------------------------------------------------------------------------
Value operator*(const IValue &lhs, const IValue &rhs) { return Value(lhs) *= rhs; }

//---------------------------------------------------------------------------
IValue::IValue(ECmdCode a_iCode)
    : IToken(a_iCode)
{
    assert(a_iCode == cmVAL);
}

//---------------------------------------------------------------------------
IValue::IValue(ECmdCode a_iCode, const std::string &a_sIdent)
    : IToken(a_iCode, a_sIdent)
{
    assert(a_iCode == cmVAL);
}

//---------------------------------------------------------------------------
IValue::~IValue() {}

//---------------------------------------------------------------------------
ICallback *IValue::AsICallback() { return nullptr; }

//---------------------------------------------------------------------------
IValue *IValue::AsIValue() { return this; }

//---------------------------------------------------------------------------
std::string IValue::ToString() const
{
    std::stringstream ss;
    switch (GetType())
    {
    case 'm':
    {
        const matrix_type &arr(GetMatrix());

        ss << "[";
        for (int i = 0; i < arr.GetRows() && arr.GetCols() > 0; ++i)
        {
            if (i > 0)
                ss << "; ";

            for (int j = 0; j < arr.GetCols(); ++j)
            {
                if (j > 0)
                    ss << ", ";

                ss << arr.At(i, j).ToString();
            }
        }
        ss << "]";
    }
    break;

    case 'c':
    {
        float_type re = GetFloat(), im = GetImag();

        // omit the real part of a purely imaginary number
        if (im == 0 || re != 0 || (im == 0 && re == 0))
            ss << re;

        if (im != 0)
        {
            if (im > 0 && re != 0)
                ss << "+";

            if (im != 1)
                ss << im;

            ss << "i";
        }
    }
    break;

    case 'i':
    case 'f': ss << std::setprecision(std::numeric_limits<float_type>::digits10) << GetFloat(); break;
    case 's': ss << "\"" << GetString() << "\""; break;
    case 'b': ss << ((GetBool() == true) ? "true" : "false"); break;
    case 'v': ss << "void"; break;
    default: ss << "internal error: unknown value type."; break;
    }

    return ss.str();
}

//---------------------------------------------------------------------------
[[noreturn]] static void ThrowTypeConflict(const IValue &a, const IValue &b, const char *ident)
{
    // The argument that is not a number is reported
    const char type1 = a.GetType(), type2 = b.GetType();
    const bool bFirst = type1 != 'f' && type1 != 'i';
    throw ParserError(
        ErrorContext(ecTYPE_CONFLICT_FUN, -1, ident, bFirst ? type1 : type2, bFirst ? type2 : type1, bFirst ? 1 : 2));
}

//---------------------------------------------------------------------------
/** \brief Numbers and boolean values can't be compared. */
static void CheckNoBoolWithNumber(const IValue &a, const IValue &b, const char *ident)
{
    if (a.IsScalarOrBool() && b.IsScalarOrBool() && a.IsScalar() != b.IsScalar())
        ThrowTypeConflict(a, b, ident);
}

//---------------------------------------------------------------------------
bool IValue::operator==(const IValue &a_Val) const
{
    CheckNoBoolWithNumber(*this, a_Val, "==");
    char type1 = GetType(), type2 = a_Val.GetType();

    if (type1 == type2 || (IsScalar() && a_Val.IsScalar()))
    {
        switch (GetType())
        {
        case 'i':
        case 'f':
        case 'c': return GetComplex() == a_Val.GetComplex();
        case 's': return GetString() == a_Val.GetString();
        case 'b': return GetBool() == a_Val.GetBool();
        case 'v': return false;
        case 'm': return GetMatrix() == a_Val.GetMatrix();
        default:
            ErrorContext err;
            err.Errc = ecINTERNAL_ERROR;
            err.Pos = -1;
            err.Type1 = GetType();
            err.Type2 = a_Val.GetType();
            throw ParserError(err);
        } // switch this type
    }
    else
    {
        return false;
    }
}

//---------------------------------------------------------------------------
bool IValue::operator!=(const IValue &a_Val) const
{
    CheckNoBoolWithNumber(*this, a_Val, "!=");
    char type1 = GetType(), type2 = a_Val.GetType();

    if (type1 == type2 || (IsScalar() && a_Val.IsScalar()))
    {
        switch (GetType())
        {
        case 's': return GetString() != a_Val.GetString();
        case 'i':
        case 'f':
        case 'c': return GetComplex() != a_Val.GetComplex();
        case 'b': return GetBool() != a_Val.GetBool();
        case 'v': return true;
        case 'm': return !(GetMatrix() == a_Val.GetMatrix());
        default:
            ErrorContext err;
            err.Errc = ecINTERNAL_ERROR;
            err.Pos = -1;
            err.Type2 = GetType();
            err.Type1 = a_Val.GetType();
            throw ParserError(err);
        } // switch this type
    }
    else
    {
        return true;
    }
}

//---------------------------------------------------------------------------
/** \brief Common implementation of the relational operators. */
template <typename TCompare> static bool Compare(const IValue &a, const IValue &b, const char *ident, TCompare compare)
{
    const char type1 = a.GetType(), type2 = b.GetType();
    if (type1 != type2 && !(a.IsScalar() && b.IsScalar()))
        ThrowTypeConflict(a, b, ident);

    switch (type1)
    {
    case 's': return compare(a.GetString(), b.GetString());
    case 'i':
    case 'f':
    case 'c': return compare(a.GetFloat(), b.GetFloat());
    case 'b': return compare(a.GetBool(), b.GetBool());
    default: throw ParserError(ErrorContext(ecINTERNAL_ERROR, -1, ident, type1, type2, -1));
    }
}

//---------------------------------------------------------------------------
bool IValue::operator<(const IValue &a_Val) const { return Compare(*this, a_Val, "<", std::less<>()); }

//---------------------------------------------------------------------------
bool IValue::operator>(const IValue &a_Val) const { return Compare(*this, a_Val, ">", std::greater<>()); }

//---------------------------------------------------------------------------
bool IValue::operator>=(const IValue &a_Val) const { return Compare(*this, a_Val, ">=", std::greater_equal<>()); }

//---------------------------------------------------------------------------
bool IValue::operator<=(const IValue &a_Val) const { return Compare(*this, a_Val, "<=", std::less_equal<>()); }

//---------------------------------------------------------------------------
IValue &IValue::operator=(const IValue &ref)
{
    if (this == &ref)
        return *this;

    switch (ref.GetType())
    {
    case 'i':
    case 'f':
    case 'c': return *this = cmplx_type(ref.GetFloat(), ref.GetImag());
    case 's': return *this = ref.GetString();
    case 'm': return *this = ref.GetMatrix();
    case 'b': return *this = ref.GetBool();
    case 'v': throw ParserError("Assignment from void type is not possible");

    default:
        throw ParserError("Internal error: unexpected data type identifier in IValue& operator=(const IValue &ref)");
    }
}

} // namespace mup
