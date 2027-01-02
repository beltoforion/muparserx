/** \file
    \brief Implementation of the muParserX variable class.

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
#include "muparserx/Variable.h"
#include "muparserx/Error.h"

#include "muparserx/Value.h"

namespace mup
{

//-----------------------------------------------------------------------------------------------
/** \brief Create a variable and bind a value to it.
      \param pVal Pointer of the value to bind to this variable.

    It is possible to create an empty variable object by setting pVal to nullptr.
    Such variable objects must be bound later in order to be of any use. The parser
    does NOT assume ownership over the pointer!
  */
Variable::Variable(IValue *pVal)
    : IValue(cmVAL)
    , m_pVal(pVal)
{
    AddFlags(IToken::flVOLATILE);
}

//-----------------------------------------------------------------------------------------------
/** \brief Create a variable and bind a double to it.
      \param pVal Pointer to the double, it must exist as long as the variable is used.

    The value can be changed between two evaluations without calling the parser. Assigning
    anything but a real number to the variable is an error.
  */
Variable::Variable(float_type *pVal)
    : IValue(cmVAL)
    , m_pReal(pVal)
    , m_pCopy(pVal ? new Value : nullptr)
{
    m_pVal = m_pCopy.get();
    AddFlags(IToken::flVOLATILE);
}

//-----------------------------------------------------------------------------------------------
Variable::Variable(const Variable &obj)
    : IValue(obj) // with name, position and flags
{
    Assign(obj);
    AddFlags(IToken::flVOLATILE);
}

//-----------------------------------------------------------------------------------------------
Variable &Variable::operator=(const Variable &obj)
{
    Assign(obj);
    return *this;
}

//-----------------------------------------------------------------------------------------------
/** \brief Assign a value to the variable.
      \param ref Reference to the value to be assigned
  */
IValue &Variable::operator=(const Value &ref)
{
    return Set([&](IValue &target) { target = ref; });
}

//-----------------------------------------------------------------------------------------------
IValue &Variable::operator=(int_type val)
{
    return Set([&](IValue &target) { target = val; });
}

//-----------------------------------------------------------------------------------------------
IValue &Variable::operator=(float_type val)
{
    return Set([&](IValue &target) { target = val; });
}

//-----------------------------------------------------------------------------------------------
IValue &Variable::operator=(std::string val)
{
    return Set([&](IValue &target) { target = val; });
}

//-----------------------------------------------------------------------------------------------
IValue &Variable::operator=(bool val)
{
    return Set([&](IValue &target) { target = val; });
}

//-----------------------------------------------------------------------------------------------
IValue &Variable::operator=(const matrix_type &val)
{
    return Set([&](IValue &target) { target = val; });
}

//-----------------------------------------------------------------------------------------------
IValue &Variable::operator=(const cmplx_type &val)
{
    return Set([&](IValue &target) { target = val; });
}

//-----------------------------------------------------------------------------------------------
IValue &Variable::operator+=(const IValue &val)
{
    return Set([&](IValue &target) { target += val; });
}

//-----------------------------------------------------------------------------------------------
IValue &Variable::operator-=(const IValue &val)
{
    return Set([&](IValue &target) { target -= val; });
}

//-----------------------------------------------------------------------------------------------
IValue &Variable::operator*=(const IValue &val)
{
    return Set([&](IValue &target) { target *= val; });
}

//-----------------------------------------------------------------------------------------------
IValue &Variable::At(int nRow, int nCol) { return GetPtr()->At(nRow, nCol); }

//-----------------------------------------------------------------------------------------------
IValue &Variable::At(const IValue &row, const IValue &col)
{
    try
    {
        return GetPtr()->At(row, col);
    }
    catch (ParserError &exc)
    {
        // add the identifier to the error context
        exc.GetContext().Ident = GetIdent();
        throw exc;
    }
}

//-----------------------------------------------------------------------------------------------
Variable::~Variable() {}

//-----------------------------------------------------------------------------------------------
void Variable::Assign(const Variable &ref)
{
    if (this == &ref)
        return;

    m_pReal = ref.m_pReal;
    m_pCopy.reset(m_pReal ? new Value : nullptr);
    m_pVal = m_pReal ? m_pCopy.get() : ref.m_pVal;
}

//-----------------------------------------------------------------------------------------------
/** \brief Returns a character representing the type of the variable.
      \throw nothrow
  */
char Variable::GetType() const { return (m_pVal) ? GetPtr()->GetType() : 'v'; }

//-----------------------------------------------------------------------------------------------
/** \brief Returns the Value pointer bound to this variable.
        \throw nothrow
    */
IValue *Variable::GetPtr() const
{
    if (m_pReal)
        *m_pVal = *m_pReal;

    return m_pVal;
}

//-----------------------------------------------------------------------------------------------
/** \brief Returns the double bound to this variable or a null pointer.
        \throw nothrow
    */
float_type *Variable::GetRealPtr() const { return m_pReal; }

//-----------------------------------------------------------------------------------------------
/** \brief Write the value object back into the double bound to this variable. */
void Variable::StoreReal()
{
    if (!m_pReal)
        return;

    if (!m_pVal->IsNonComplexScalar())
    {
        ErrorContext err(ecTYPE_CONFLICT, -1, m_pVal->ToString());
        err.Type1 = m_pVal->GetType();
        err.Type2 = 'f';
        throw ParserError(err);
    }

    *m_pReal = m_pVal->GetFloat();
}

//-----------------------------------------------------------------------------------------------
/** \brief Change the bound value. */
template <typename TSetter> IValue &Variable::Set(TSetter setter)
{
    assert(m_pVal);
    setter(*GetPtr());
    StoreReal();
    return *this;
}

//-----------------------------------------------------------------------------------------------
/** \brief Call a getter of the bound value, adds the name of the variable to its errors. */
template <typename TGetter> decltype(auto) Variable::Get(TGetter getter) const
{
    try
    {
        return getter(*GetPtr());
    }
    catch (ParserError &exc)
    {
        exc.GetContext().Ident = GetIdent();
        throw;
    }
}

//-----------------------------------------------------------------------------------------------
int_type Variable::GetInteger() const
{
    return Get([](const IValue &val) -> decltype(auto) { return val.GetInteger(); });
}
float_type Variable::GetFloat() const
{
    return Get([](const IValue &val) -> decltype(auto) { return val.GetFloat(); });
}
float_type Variable::GetImag() const
{
    return Get([](const IValue &val) -> decltype(auto) { return val.GetImag(); });
}
const cmplx_type &Variable::GetComplex() const
{
    return Get([](const IValue &val) -> decltype(auto) { return val.GetComplex(); });
}
const std::string &Variable::GetString() const
{
    return Get([](const IValue &val) -> decltype(auto) { return val.GetString(); });
}
bool Variable::GetBool() const
{
    return Get([](const IValue &val) -> decltype(auto) { return val.GetBool(); });
}
const matrix_type &Variable::GetMatrix() const
{
    return Get([](const IValue &val) -> decltype(auto) { return val.GetMatrix(); });
}
int Variable::GetRows() const
{
    return Get([](const IValue &val) -> decltype(auto) { return val.GetRows(); });
}
int Variable::GetCols() const
{
    return Get([](const IValue &val) -> decltype(auto) { return val.GetCols(); });
}

//-----------------------------------------------------------------------------------------------
void Variable::Bind(IValue *pValue)
{
    m_pReal = nullptr;
    m_pCopy.reset();
    m_pVal = pValue;
}

//---------------------------------------------------------------------------
bool Variable::IsVariable() const { return true; }

//-----------------------------------------------------------------------------------------------
IToken *Variable::Clone() const { return new Variable(*this); }

//-----------------------------------------------------------------------------------------------
Value *Variable::AsValue() { return nullptr; }

//-----------------------------------------------------------------------------------------------
std::string Variable::AsciiDump() const
{
    std::stringstream ss;

    ss << g_sCmdCode[(int)GetCode()];
    ss << " [addr=0x" << std::hex << this << std::dec;
    ss << "; pos=" << GetExprPos();
    ss << "; id=\"" << GetIdent() << "\"";
    ss << "; type=\"" << GetType() << "\"";
    ss << "; val=";

    switch (GetType())
    {
    case 'i': ss << ToInteger(GetFloat()); break;
    case 'f': ss << GetFloat(); break;
    case 'm': ss << "(array)"; break;
    case 's': ss << "\"" << GetString() << "\""; break;
    }

    ss << ((IsFlagSet(IToken::flVOLATILE)) ? "; " : "; not ") << "vol";
    ss << "]";

    return ss.str();
}
} // namespace mup
