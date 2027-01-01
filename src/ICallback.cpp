/** \file
    \brief Implementation of the interface for parser callback objects.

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
#include "muparserx/ICallback.h"
#include <algorithm>
#include <cassert>

#include "muparserx/ParserBase.h"
#include "muparserx/ValueCache.h"

namespace mup
{

//------------------------------------------------------------------------------
ICallback::ICallback(ECmdCode a_iCode, const char *a_szName, int a_nArgc, int a_nRetc)
    : IToken(a_iCode, a_szName)
    , m_pParent(nullptr)
    , m_nArgc(a_nArgc)
    , m_nArgsPresent(-1)
    , m_nRetc(a_nRetc)
    , m_nRetsPresent(1)
    , m_pCache(nullptr)
{}

//------------------------------------------------------------------------------
ICallback::~ICallback() {}

//---------------------------------------------------------------------------
ICallback *ICallback::AsICallback() { return this; }

//---------------------------------------------------------------------------
IValue *ICallback::AsIValue() { return nullptr; }

//------------------------------------------------------------------------------
/** \brief Returns a pointer to the parser object owning this callback.
      \pre [assert] m_pParent must be defined
  */
ParserXBase *ICallback::GetParent()
{
    assert(m_pParent);
    return m_pParent;
}

//------------------------------------------------------------------------------
void ICallback::SetArgc(int argc) { m_nArgc = argc; }

//------------------------------------------------------------------------------
/** \brief Returns the m´number of arguments required by this callback.
      \return Number of arguments or -1 if the number of arguments is variable.
  */
int ICallback::GetArgc() const { return m_nArgc; }

//------------------------------------------------------------------------------
/** \brief Assign a parser object to the callback.
      \param a_pParent The parser that belongs to this callback object.

    The parent object can be used in order to access internals of the parser
    from within a callback object. Thus enabling callbacks to delete
    variables or functions if this is desired.
  */
void ICallback::SetParent(parent_type *a_pParent)
{
    assert(a_pParent);
    m_pParent = a_pParent;
}

//------------------------------------------------------------------------------
std::string ICallback::AsciiDump() const
{
    std::stringstream ss;

    ss << g_sCmdCode[(int)GetCode()];
    ss << " [addr=0x" << std::hex << this << std::dec;
    ss << "; pos=" << GetExprPos();
    ss << "; id=\"" << GetIdent() << "\"";
    ss << "; argc=" << GetArgc() << " (found: " << m_nArgsPresent << ")";
    ss << "]";

    return ss.str();
}

//------------------------------------------------------------------------------
void ICallback::SetNumArgsPresent(int argc) { m_nArgsPresent = argc; }

//------------------------------------------------------------------------------
/** \brief Returns the maximum number of values returned by this callback. */
int ICallback::GetRetc() const { return m_nRetc; }

//------------------------------------------------------------------------------
void ICallback::SetNumRetsPresent(int nret) { m_nRetsPresent = nret; }

//------------------------------------------------------------------------------
/** \brief Evaluate the callback with the numbers 0 and 1 in place of boolean values.
    \sa Dialect::numericBool
  */
void ICallback::EvalNumericBool(ptr_val_type *stack, int argc, int nret)
{
    const ECmdCode eCode = GetCode();
    const IPrecedence *pPrec = AsIPrecedence();
    const bool bAssign = eCode == cmOPRT_BIN && pPrec != nullptr && pPrec->GetPri() == prASSIGN;

    // A boolean matrix can select elements. It remains one if it is only stored or rearranged.
    const bool bKeepMatrix = bAssign || eCode == cmOPRT_POSTFIX;
    const int first = (eCode == cmIC || eCode == cmSBC) ? argc : bAssign ? argc - 1 : 0;
    for (int i = first; i < argc; ++i)
    {
        if (stack[i]->GetType() == 'b')
            Return(stack, i, stack[i]->GetFloat());
        else if (!bKeepMatrix && stack[i]->IsMatrix() && stack[i]->GetArray().GetType() == 'b')
        {
            const matrix_type &m = stack[i]->GetArray();
            std::vector<float_type> data;
            for (int col = 0; col < m.GetCols(); ++col)
            {
                for (int row = 0; row < m.GetRows(); ++row)
                    data.push_back(m.At(row, col).GetFloat());
            }
            Return(stack, i, matrix_type(m.GetRows(), m.GetCols(), std::move(data)));
        }
    }

    Eval(stack, argc, nret);

    for (int i = 0; i < nret; ++i)
    {
        if (stack[i]->GetType() == 'b' && !stack[i]->IsVariable())
            Return(stack, i, stack[i]->GetFloat());
    }
}

//------------------------------------------------------------------------------
void ICallback::EvalElements(ptr_val_type *stack, int argc)
{
    int rows = 1, cols = 1;
    for (int i = 0; i < argc; ++i)
    {
        const int r = stack[i]->GetRows(), c = stack[i]->GetCols();
        if (r == 1 && c == 1)
            continue;

        if ((rows != 1 || cols != 1) && (rows != r || cols != c))
            throw MatrixError("Matrix dimension mismatch");

        rows = r;
        cols = c;
    }

    if (rows == 0 || cols == 0)
        throw ParserError(ErrorContext(ecEMPTY_MATRIX));

    matrix_type out;
    std::vector<ptr_val_type> args(std::max(argc, GetRetc()));
    for (ptr_val_type &arg : args)
        arg.Reset(CreateValue());

    for (int row = 0; row < rows; ++row)
    {
        for (int col = 0; col < cols; ++col)
        {
            for (int i = 0; i < argc; ++i)
            {
                if (!stack[i]->IsMatrix())
                {
                    *args[i] = *stack[i];
                    continue;
                }

                const matrix_type &m = stack[i]->GetArray();
                m.Get(row % m.GetRows(), col % m.GetCols(), *args[i]);
                if (args[i]->IsMatrix())
                    throw MatrixError("A matrix can not be an element of another matrix");
            }

            Eval(args.data(), argc, 1);
            if (row == 0 && col == 0)
                out = matrix_type(rows, cols, Value(*args[0]));
            else
                out.Set(row, col, *args[0]);
        }
    }

    Return(stack, 0, out);
}

//------------------------------------------------------------------------------
void ICallback::EvalColumns(ptr_val_type *stack, int nret)
{
    const matrix_type &m = stack[0]->GetArray();
    const int rows = m.GetRows(), cols = m.GetCols();

    std::vector<matrix_type> out(nret);
    std::vector<ptr_val_type> args(GetRetc());
    for (ptr_val_type &arg : args)
        arg.Reset(CreateValue());

    Value buf;
    for (int col = 0; col < cols; ++col)
    {
        // The type of the elements is kept
        m.Get(0, col, buf);
        matrix_type column(rows, 1, buf);
        for (int row = 1; row < rows; ++row)
        {
            m.Get(row, col, buf);
            column.Set(row, 0, buf);
        }

        Return(args.data(), 0, column);
        Eval(args.data(), 1, nret);
        for (int i = 0; i < nret; ++i)
        {
            const int num = args[i]->GetRows();
            for (int row = 0; row < num; ++row)
            {
                if (args[i]->IsMatrix())
                    args[i]->GetArray().Get(row, 0, buf);
                else
                    buf = *args[i];

                if (row == 0 && col == 0)
                    out[i] = matrix_type(num, cols, buf);
                else
                    out[i].Set(row, col, buf);
            }
        }
    }

    for (int i = 0; i < nret; ++i)
        Return(stack, i, out[i]);
}

//------------------------------------------------------------------------------
void ICallback::Assign(IValue &target, const IValue &val)
{
    if (val.IsMatrix())
        Assign(target, val.GetArray());
    else
        target = val;
}

//------------------------------------------------------------------------------
void ICallback::Assign(IValue &target, const matrix_type &val)
{
    if (val.GetRows() == 1 && val.GetCols() == 1)
        target = static_cast<const IValue &>(val.At(0, 0));
    else
        target = val;
}

//------------------------------------------------------------------------------
void ICallback::Assign(IValue &target, const std::string &val) { target = val; }

//------------------------------------------------------------------------------
void ICallback::BindToCache(ValueCache *pCache) { m_pCache = pCache; }

//------------------------------------------------------------------------------
IValue *ICallback::CreateValue() const { return (m_pCache != nullptr) ? m_pCache->CreateFromCache() : new Value(); }
} // namespace mup
