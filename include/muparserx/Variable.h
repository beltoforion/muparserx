/** \file
    \brief Definition of the muParserX variable class.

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

#include <memory>

#include "IValue.h"
#include "Types.h"

namespace mup
{

//------------------------------------------------------------------------------
/** \brief The variable class represents a parser variable.

    This class stores a pointer to a value object and refers all
    operations to this value object. A variable can also be bound
    to a double. It is the fastest type of variable but it can
    only store real numbers.
  */
class Variable : public IValue
{
public:
    Variable(IValue *pVal = nullptr);
    Variable(float_type *pVal);

    Variable(const Variable &a_Var);
    Variable &operator=(const Variable &a_Var);

    IValue &At(int nRow, int nCol) override;
    IValue &At(const IValue &nRows, const IValue &nCols) override;

    virtual IValue &operator=(const Value &val);
    IValue &operator=(const matrix_type &val) override;
    IValue &operator=(const cmplx_type &val) override;
    IValue &operator=(int_type val) override;
    IValue &operator=(float_type val) override;
    IValue &operator=(std::string val) override;
    IValue &operator=(bool val) override;
    template <other_int_type T> IValue &operator=(T val) { return *this = static_cast<float_type>(val); }
#ifdef MUP_LONG_DOUBLE
    IValue &operator=(double val) { return *this = static_cast<float_type>(val); }
#endif
    IValue &operator+=(const IValue &ref) override;
    IValue &operator-=(const IValue &ref) override;
    IValue &operator*=(const IValue &val) override;

    virtual ~Variable();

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

    void Bind(IValue *pValue);

    IValue *GetPtr() const;
    float_type *GetRealPtr() const;
    bool HasValue() const { return m_pReal != nullptr || (m_pVal != nullptr && m_pVal->GetType() != 'v'); }
    void StoreReal();
    std::string AsciiDump() const override;

private:
    IValue *m_pVal;                 ///< Pointer to the value object bound to this variable
    float_type *m_pReal = nullptr;  ///< Pointer to the double bound to this variable
    std::unique_ptr<Value> m_pCopy; ///< The value object representing the double

    void Assign(const Variable &a_Var);
    void CheckType(char a_cType) const;

    template <typename TGetter> decltype(auto) Get(TGetter getter) const;
    template <typename TSetter> IValue &Set(TSetter setter);
}; // class Variable

} // namespace mup
