/*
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
*/

#include <iostream>
#include <iomanip>
#include <algorithm>

#include "muparserx/RPN.h"
#include "muparserx/IToken.h"
#include "muparserx/ICallback.h"
#include "muparserx/IOprtBinShortcut.h"
#include "muparserx/Error.h"
#include "muparserx/Stack.h"
#include "muparserx/IfThenElse.h"
#include "muparserx/ScriptTokens.h"
#include "muparserx/Value.h"
#include "muparserx/Dialect.h"

namespace mup
{

//---------------------------------------------------------------------------
RPN::RPN()
    : m_vRPN()
    , m_nStackPos(-1)
    , m_nLine(0)
    , m_nMaxStackPos(0)
{}

//---------------------------------------------------------------------------
RPN::~RPN() {}

//---------------------------------------------------------------------------
void RPN::Add(ptr_tok_type tok)
{
    m_vRPN.push_back(tok);
    if (tok->AsIValue() != nullptr || tok->GetCode() == cmIDX_LAST)
    {
        m_nStackPos++;
    }
    else if (tok->AsICallback())
    {
        ICallback *pFun = tok->AsICallback();
        MUP_VERIFY(pFun != nullptr);
        m_nStackPos -= pFun->GetArgsPresent();
        m_nMaxStackPos = std::max(m_nStackPos + pFun->GetRetc(), m_nMaxStackPos);
        m_nStackPos++;
    }

    MUP_VERIFY(m_nStackPos >= 0);
    m_nMaxStackPos = std::max(m_nStackPos, m_nMaxStackPos);
}

//---------------------------------------------------------------------------
void RPN::AddNewline(ptr_tok_type tok, int n)
{
    if (m_vRPN.empty())
        return;

    static_cast<TokenNewline *>(tok.Get())->SetStackOffset(n);
    m_vRPN.push_back(tok);
    m_nStackPos -= n;
    m_nLine++;
}

//---------------------------------------------------------------------------
void RPN::Pop(int num)
{
    if (m_vRPN.size() == 0)
        return;

    for (int i = 0; i < num; ++i)
    {
        ptr_tok_type tok = m_vRPN.back();

        if (tok->AsIValue() != 0)
            m_nStackPos--;

        m_vRPN.pop_back();
    }
}

//---------------------------------------------------------------------------
void RPN::Reset()
{
    m_vRPN.clear();
    m_nStackPos = -1;
    m_nMaxStackPos = 0;
    m_nLine = 0;
}

//---------------------------------------------------------------------------
/** \brief

    At the moment this will only ass the jump distances to the if-else clauses
    found in the expression.
*/
void RPN::Finalize()
{
    // Nothing follows the last separator, the result is the one of the statement in front of it
    while (!m_vRPN.empty() && m_vRPN.back()->GetCode() == cmNEWLINE)
        m_vRPN.pop_back();

    // Determine the if-then-else jump offsets
    Stack<int> stIf, stElse;
    Stack<int> stScBeg;
    int idx;
    for (int i = 0; i < static_cast<int>(m_vRPN.size()); ++i)
    {
        switch (m_vRPN[i]->GetCode())
        {
        case cmIF: stIf.push(i); break;

        case cmELSE:
            stElse.push(i);
            idx = stIf.pop();
            static_cast<TokenIfThenElse *>(m_vRPN[idx].Get())->SetOffset(i - idx);
            break;

        case cmENDIF:
            idx = stElse.pop();
            static_cast<TokenIfThenElse *>(m_vRPN[idx].Get())->SetOffset(i - idx);
            break;

        case cmSHORTCUT_BEGIN: stScBeg.push(i); break;

        case cmSHORTCUT_END:
            idx = stScBeg.pop();
            static_cast<IOprtBinShortcut *>(m_vRPN[idx].Get())->SetOffset(i - idx);
            break;

        default: continue;
        }
    }
}

//---------------------------------------------------------------------------
/** \brief Evaluate a callback in advance.
      \param pFun The callback
      \param pArgs Pointer to its first argument
      \return The result or a null pointer if the callback must be evaluated at runtime
*/
static Value *Precalculate(ICallback *pFun, const ptr_tok_type *pArgs, const Dialect &dialect)
{
    const int argc = pFun->GetArgsPresent();
    std::vector<ptr_val_type> stack(std::max({argc, pFun->GetRetc(), 1}));
    for (int i = 0; i < (int)stack.size(); ++i)
    {
        stack[i].Reset(new Value);
        if (i < argc)
            *stack[i] = *pArgs[i]->AsIValue();
    }

    try
    {
        if (dialect.numericBool)
            pFun->EvalNumericBool(&stack[0], argc, 1);
        else
            pFun->Eval(&stack[0], argc, 1);
    }
    catch (ParserError &)
    {
        return nullptr; // evaluating the expression reports the error
    }
    catch (MatrixError &)
    {
        return nullptr;
    }

    if (!dialect.IsTypeAllowed(stack[0]->GetType()))
        return nullptr;

    Value *pResult = new Value;
    *pResult = *stack[0];
    pResult->SetExprPos(pFun->GetExprPos());
    return pResult;
}

//---------------------------------------------------------------------------
/** \brief Replace callbacks with constant arguments by their result.

    The order of the calculation does not change, "a*2*3" is still (a*2)*3.
*/
void RPN::FoldConstants(const Dialect &dialect)
{
    token_vec_type vRPN;
    vRPN.reserve(m_vRPN.size());
    for (const ptr_tok_type &tok : m_vRPN)
    {
        ICallback *pFun = tok->AsICallback();
        if (pFun != nullptr && (pFun->GetCode() == cmSBC || pFun->IsFlagSet(IToken::flPURE)) &&
            pFun->GetRetsPresent() == 1 && pFun->GetArgsPresent() <= (int)vRPN.size())
        {
            const auto args = vRPN.end() - pFun->GetArgsPresent();
            const bool bConst = std::all_of(args, vRPN.end(), [](const ptr_tok_type &arg) {
                return arg->GetCode() == cmVAL && !arg->AsIValue()->IsVariable();
            });

            Value *pResult = bConst ? Precalculate(pFun, vRPN.data() + (args - vRPN.begin()), dialect) : nullptr;
            if (pResult != nullptr)
            {
                vRPN.erase(args, vRPN.end());
                vRPN.push_back(ptr_tok_type(pResult));
                continue;
            }
        }

        vRPN.push_back(tok);
    }

    m_vRPN.swap(vRPN);
    Finalize(); // the jump offsets have changed
}

//---------------------------------------------------------------------------
std::size_t RPN::GetSize() const { return m_vRPN.size(); }

//---------------------------------------------------------------------------
const token_vec_type &RPN::GetData() const { return m_vRPN; }

//---------------------------------------------------------------------------
int RPN::GetRequiredStackSize() const { return m_nMaxStackPos + 1; }

//---------------------------------------------------------------------------
void RPN::AsciiDump() const
{
    console() << "Number of tokens: " << m_vRPN.size() << "\n";
    console() << "MaxStackPos:       " << m_nMaxStackPos << "\n";
    for (std::size_t i = 0; i < m_vRPN.size(); ++i)
    {
        ptr_tok_type pTok = m_vRPN[i];
        console() << std::setw(2) << i << " : " << std::setw(2) << pTok->GetExprPos() << " : " << pTok->AsciiDump()
                  << std::endl;
    }
}

} // namespace mup
