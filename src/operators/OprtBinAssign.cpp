/** \file
    \brief This file contains the implementation of binary assignment
           operators used in muParser.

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
#include "OprtBinAssign.h"
#include "OprtIndex.h"

namespace mup
{

//---------------------------------------------------------------------
/** \brief Make sure the left hand side of an assignment is a variable or a part of one. */
static void CheckTarget(const IValue &target, const std::string &ident)
{
    if (!target.IsVariable())
    {
        ErrorContext err;
        err.Arg = 1;
        err.Ident = ident;
        err.Errc = ecASSIGNMENT_TO_VALUE;
        throw ParserError(err);
    }
}

//---------------------------------------------------------------------
static void AssignTo(IValue &target, const IValue &val)
{
    if (IndexedValue *pIndexed = dynamic_cast<IndexedValue *>(&target))
        pIndexed->Store(val);
    else
        target = val;
}

//---------------------------------------------------------------------
//
//  class OprtAssign
//
//---------------------------------------------------------------------

OprtAssign::OprtAssign()
    : IOprtBin("=", (int)prASSIGN, oaLEFT)
{
    SetRealForm(roASSIGN);
}

//---------------------------------------------------------------------
const char *OprtAssign::GetDesc() const { return "x=y - Assigns y to the variable x."; }

//---------------------------------------------------------------------
IToken *OprtAssign::Clone() const { return new OprtAssign(*this); }

//---------------------------------------------------------------------
void OprtAssign::Eval(ptr_val_type *stack, int /*argc*/, int /*nret*/)
{
    CheckTarget(*stack[0], GetIdent());

    AssignTo(*stack[0], *stack[1]);
    Return(stack, 0, *stack[1]);
}

//---------------------------------------------------------------------
//
//  class OprtMultiAssign
//
//---------------------------------------------------------------------

OprtMultiAssign::OprtMultiAssign(const std::vector<ptr_tok_type> &targets)
    : IOprtInfix("[]=", (int)prASSIGN)
    , m_targets(targets)
{}

//---------------------------------------------------------------------
/** \brief The targets of a copy can be bound to other values. */
OprtMultiAssign::OprtMultiAssign(const OprtMultiAssign &ref)
    : IOprtInfix(ref)
{
    for (const ptr_tok_type &target : ref.m_targets)
        m_targets.push_back(ptr_tok_type(target->Clone()));
}

//---------------------------------------------------------------------
int OprtMultiAssign::GetTargetCount() const { return (int)m_targets.size(); }

//---------------------------------------------------------------------
/** \brief Assign the values left on the stack by a function to the target variables.

    The first value remains on the stack, it is the result of the assignment.
  */
void OprtMultiAssign::Eval(ptr_val_type *stack, int /*argc*/, int /*nret*/)
{
    for (std::size_t i = 0; i < m_targets.size(); ++i)
        *m_targets[i]->AsIValue() = *stack[i];
}

//---------------------------------------------------------------------
const char *OprtMultiAssign::GetDesc() const
{
    return "[a, b]=f(x) - Assigns the return values of a function to several variables.";
}

//---------------------------------------------------------------------
IToken *OprtMultiAssign::Clone() const { return new OprtMultiAssign(*this); }

//---------------------------------------------------------------------
//
//  class OprtAssignAdd
//
//---------------------------------------------------------------------

OprtAssignAdd::OprtAssignAdd()
    : IOprtBin("+=", (int)prASSIGN, oaLEFT)
{}

//---------------------------------------------------------------------
void OprtAssignAdd::Eval(ptr_val_type *stack, int /*argc*/, int /*nret*/)
{
    CheckTarget(*stack[0], GetIdent());

    const Value val(cmplx_type(stack[0]->GetFloat() + stack[1]->GetFloat(), stack[0]->GetImag() + stack[1]->GetImag()));
    AssignTo(*stack[0], val);
    Return(stack, 0, val);
}

//---------------------------------------------------------------------
const char *OprtAssignAdd::GetDesc() const { return "x+=y - Adds y to the variable x."; }

//---------------------------------------------------------------------
IToken *OprtAssignAdd::Clone() const { return new OprtAssignAdd(*this); }

//---------------------------------------------------------------------
//
//  class OprtAssignAdd
//
//---------------------------------------------------------------------

OprtAssignSub::OprtAssignSub()
    : IOprtBin("-=", (int)prASSIGN, oaLEFT)
{}

//---------------------------------------------------------------------
void OprtAssignSub::Eval(ptr_val_type *stack, int /*argc*/, int /*nret*/)
{
    CheckTarget(*stack[0], GetIdent());

    const Value val(cmplx_type(stack[0]->GetFloat() - stack[1]->GetFloat(), stack[0]->GetImag() - stack[1]->GetImag()));
    AssignTo(*stack[0], val);
    Return(stack, 0, val);
}

//---------------------------------------------------------------------
const char *OprtAssignSub::GetDesc() const { return "x-=y - Subtracts y from the variable x."; }

//---------------------------------------------------------------------
IToken *OprtAssignSub::Clone() const { return new OprtAssignSub(*this); }

//---------------------------------------------------------------------
//
//  class OprtAssignAdd
//
//---------------------------------------------------------------------

OprtAssignMul::OprtAssignMul()
    : IOprtBin("*=", (int)prASSIGN, oaLEFT)
{}

//---------------------------------------------------------------------
void OprtAssignMul::Eval(ptr_val_type *stack, int /*argc*/, int /*nret*/)
{
    CheckTarget(*stack[0], GetIdent());

    float_type a = stack[0]->GetFloat(), b = stack[0]->GetImag(), c = stack[1]->GetFloat(), d = stack[1]->GetImag();

    // fix for #107:
    const Value val(cmplx_type(a * c - b * d, a * d + b * c));
    AssignTo(*stack[0], val);
    Return(stack, 0, val);
}

//---------------------------------------------------------------------
const char *OprtAssignMul::GetDesc() const { return "x*=y - Multiplies the variable x by y."; }

//---------------------------------------------------------------------
IToken *OprtAssignMul::Clone() const { return new OprtAssignMul(*this); }

//---------------------------------------------------------------------
//
//  class OprtAssignDiv
//
//---------------------------------------------------------------------

OprtAssignDiv::OprtAssignDiv()
    : IOprtBin("/=", (int)prASSIGN, oaLEFT)
{}

//------------------------------------------------------------------------------
void OprtAssignDiv::Eval(ptr_val_type *stack, int /*argc*/, int /*nret*/)
{
    CheckTarget(*stack[0], GetIdent());

    float_type a = stack[0]->GetFloat(), b = stack[0]->GetImag(), c = stack[1]->GetFloat(), d = stack[1]->GetImag(),
               n = c * c + d * d;
    const Value val(cmplx_type((a * c + b * d) / n, (b * c - a * d) / n));
    AssignTo(*stack[0], val);
    Return(stack, 0, val);
}

//------------------------------------------------------------------------------
const char *OprtAssignDiv::GetDesc() const { return "x/=y - Divides the variable x by y."; }

//------------------------------------------------------------------------------
IToken *OprtAssignDiv::Clone() const { return new OprtAssignDiv(*this); }
} // namespace mup
