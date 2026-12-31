/*
               __________                                 ____  ___
    _____  __ _\______   \_____ _______  ______ __________\   \/  /
   /     \|  |  \     ___/\__  \\_  __ \/  ___// __ \_  __ \     / 
  |  Y Y  \  |  /    |     / __ \|  | \/\___ \\  ___/|  | \/     \ 
  |__|_|  /____/|____|    (____  /__|  /____  >\___  >__| /___/\  \
        \/                     \/           \/     \/           \_/
                                       Copyright (C) 2026 Ingo Berg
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
#include "muparserx/OprtNonCmplx.h"
#include "muparserx/LinAlg.h"
#include "muparserx/ParserBase.h"

MUP_NAMESPACE_START

  //------------------------------------------------------------------------------
  //
  //  Sign operator
  //
  //------------------------------------------------------------------------------

  OprtSign::OprtSign()
    :IOprtInfix( _T("-"), prINFIX)
  {}

  //------------------------------------------------------------------------------
  void OprtSign::Eval(ptr_val_type *stack, int a_iArgc, int /*nret*/)
  { 
      MUP_VERIFY(a_iArgc == 1);

    if (stack[0]->IsScalar())
    {
      Return(stack, 0, -stack[0]->GetFloat());
    }
    else if (!EvalElementwise(stack, a_iArgc))
    {
        ErrorContext err;
        err.Errc = ecINVALID_TYPE;
        err.Type1 = stack[0]->GetType();
        err.Type2 = 's';
        throw ParserError(err);
    }
  }

  //------------------------------------------------------------------------------
  const char_type* OprtSign::GetDesc() const 
  { 
    return _T("-x - negative sign operator"); 
  }

  //------------------------------------------------------------------------------
  IToken* OprtSign::Clone() const 
  { 
    return new OprtSign(*this); 
  }

  //------------------------------------------------------------------------------
  //
  //  Sign operator
  //
  //------------------------------------------------------------------------------

  OprtSignPos::OprtSignPos()
    :IOprtInfix( _T("+"), prINFIX)
  {}

  //------------------------------------------------------------------------------
  void OprtSignPos::Eval(ptr_val_type *stack, int a_iArgc, int /*nret*/)
  { 
      MUP_VERIFY(a_iArgc == 1);

    if (stack[0]->IsScalar())
    {
      Return(stack, 0, stack[0]->GetFloat());
    }
    else if (!EvalElementwise(stack, a_iArgc))
    {
        ErrorContext err;
        err.Errc = ecINVALID_TYPE;
        err.Type1 = stack[0]->GetType();
        err.Type2 = 's';
        throw ParserError(err);
    }
  }

  //------------------------------------------------------------------------------
  const char_type* OprtSignPos::GetDesc() const 
  { 
    return _T("+x - positive sign operator"); 
  }

  //------------------------------------------------------------------------------
  IToken* OprtSignPos::Clone() const 
  { 
    return new OprtSignPos(*this); 
  }

//-----------------------------------------------------------
//
// class OprtAdd
//
//-----------------------------------------------------------

  OprtAdd::OprtAdd() 
    :IOprtBin(_T("+"), (int)prADD_SUB, oaLEFT) 
  {}

  //-----------------------------------------------------------
  void OprtAdd::Eval(ptr_val_type *stack, [[maybe_unused]] int argc, int /*nret*/)
  {
    assert(argc==2);

    if (EvalElementwise(stack, argc))
      return;

    if (!stack[0]->IsNonComplexScalar())
      throw ParserError( ErrorContext(ecTYPE_CONFLICT_FUN, -1, GetIdent(), stack[0]->GetType(), 'f', 1)); 

    if (!stack[1]->IsNonComplexScalar())
      throw ParserError( ErrorContext(ecTYPE_CONFLICT_FUN, -1, GetIdent(), stack[1]->GetType(), 'f', 2)); 

    Return(stack, 0, stack[0]->GetFloat() + stack[1]->GetFloat()); 
  }

  //-----------------------------------------------------------
  const char_type* OprtAdd::GetDesc() const 
  { 
    return _T("x+y - Addition for noncomplex values"); 
  }
  
  //-----------------------------------------------------------
  IToken* OprtAdd::Clone() const
  { 
    return new OprtAdd(*this); 
  }

//-----------------------------------------------------------
//
// class OprtSub
//
//-----------------------------------------------------------

  OprtSub::OprtSub() 
    :IOprtBin(_T("-"), (int)prADD_SUB, oaLEFT) 
  {}

  //-----------------------------------------------------------
  void OprtSub::Eval(ptr_val_type *stack, [[maybe_unused]] int argc, int /*nret*/)
  {
    assert(argc==2);

    if (EvalElementwise(stack, argc))
      return;

    if (!stack[0]->IsNonComplexScalar())
      throw ParserError( ErrorContext(ecTYPE_CONFLICT_FUN, -1, GetIdent(), stack[0]->GetType(), 'f', 1)); 

    if (!stack[1]->IsNonComplexScalar())
      throw ParserError( ErrorContext(ecTYPE_CONFLICT_FUN, -1, GetIdent(), stack[1]->GetType(), 'f', 2)); 

    Return(stack, 0, stack[0]->GetFloat() - stack[1]->GetFloat()); 
  }

  //-----------------------------------------------------------
  const char_type* OprtSub::GetDesc() const 
  { 
    return _T("subtraction"); 
  }
  
  //-----------------------------------------------------------
  IToken* OprtSub::Clone() const
  { 
    return new OprtSub(*this); 
  }

//-----------------------------------------------------------
//
// class OprtMul
//
//-----------------------------------------------------------
    
  OprtMul::OprtMul() 
    :IOprtBin(_T("*"), (int)prMUL_DIV, oaLEFT) 
  {}

  //-----------------------------------------------------------
  void OprtMul::Eval(ptr_val_type *stack, [[maybe_unused]] int num, int /*nret*/)
  {
    assert(num==2);
    const IValue *arg1 = stack[0].Get();
    const IValue *arg2 = stack[1].Get();
    if (arg1->IsMatrix() || arg2->IsMatrix())
    {
      Return(stack, 0, (*arg1) * (*arg2));
      return;
    }

    if (!arg1->IsNonComplexScalar())
      throw ParserError( ErrorContext(ecTYPE_CONFLICT_FUN, -1, GetIdent(), arg1->GetType(), 'f', 1)); 

    if (!arg2->IsNonComplexScalar())
      throw ParserError( ErrorContext(ecTYPE_CONFLICT_FUN, -1, GetIdent(), arg2->GetType(), 'f', 2)); 

    Return(stack, 0, arg1->GetFloat() * arg2->GetFloat()); 
  }

  //-----------------------------------------------------------
  const char_type* OprtMul::GetDesc() const 
  { 
    return _T("multiplication"); 
  }
  
  //-----------------------------------------------------------
  IToken* OprtMul::Clone() const
  { 
    return new OprtMul(*this); 
  }

//-----------------------------------------------------------
//
// class OprtDiv
//
//-----------------------------------------------------------


  OprtDiv::OprtDiv() 
    :IOprtBin(_T("/"), (int)prMUL_DIV, oaLEFT) 
  {}

  //-----------------------------------------------------------
  /** \brief Implements the Division operator. 
      \throw ParserError in case one of the arguments if 
             nonnumeric or an array.
  
  */
  void OprtDiv::Eval(ptr_val_type *stack, [[maybe_unused]] int num, int /*nret*/)
  { 
    assert(num==2);

    // Dividing by a matrix is not supported
    if (!stack[1]->IsMatrix() && EvalElementwise(stack, num))
      return;

    if (!stack[0]->IsNonComplexScalar())
      throw ParserError( ErrorContext(ecTYPE_CONFLICT_FUN, -1, GetIdent(), stack[0]->GetType(), 'f', 1)); 

    if (!stack[1]->IsNonComplexScalar())
      throw ParserError( ErrorContext(ecTYPE_CONFLICT_FUN, -1, GetIdent(), stack[1]->GetType(), 'f', 2)); 
    
    Return(stack, 0, stack[0]->GetFloat() / stack[1]->GetFloat());
  }

  //-----------------------------------------------------------
  const char_type* OprtDiv::GetDesc() const 
  { 
    return _T("division"); 
  }
  
  //-----------------------------------------------------------
  IToken* OprtDiv::Clone() const
  { 
    return new OprtDiv(*this); 
  }

//-----------------------------------------------------------
//
// class OprtPow
//
//-----------------------------------------------------------

  OprtPow::OprtPow() 
    :IOprtBin(_T("^"), (int)prPOW, oaRIGHT) 
  {}
                                                                        
  //-----------------------------------------------------------
  void OprtPow::Eval(ptr_val_type *stack, [[maybe_unused]] int argc, int /*nret*/)
  {
    assert(argc==2);

    if (stack[0]->IsMatrix())
    {
      if (!stack[1]->IsInteger())
        throw ParserError(ErrorContext(ecTYPE_CONFLICT_FUN, GetExprPos(), GetIdent(), stack[1]->GetType(), 'i', 2));

      const float_type n = stack[1]->GetFloat();
      matrix_type m = (n < 0) ? LinInverse(GetParent()->GetLinAlg(), *stack[0]) : stack[0]->GetArray();
      Return(stack, 0, m.Pow(static_cast<unsigned long long>(std::abs(n))));
      return;
    }

    float_type a = stack[0]->GetFloat();
    float_type b = stack[1]->GetFloat();
    
    int ib = (int)b;
    if (b-ib==0)
    {
      switch (ib)
      {
      case 1:  Return(stack, 0, a); return;
      case 2:  Return(stack, 0, a*a); return;
      case 3:  Return(stack, 0, a*a*a); return;
      case 4:  Return(stack, 0, a*a*a*a); return;
      case 5:  Return(stack, 0, a*a*a*a*a); return;
      default: Return(stack, 0, std::pow(a, ib)); return;
      }
    }
    else
      Return(stack, 0, std::pow(a, b));
  }

  //-----------------------------------------------------------
  const char_type* OprtPow::GetDesc() const 
  { 
    return _T("x^y - Raises x to the power of y. x may be a square matrix if y is an integer.");
  }

  //-----------------------------------------------------------
  IToken* OprtPow::Clone() const            
  { 
    return new OprtPow(*this); 
  }
}
