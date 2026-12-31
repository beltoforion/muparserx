/*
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
*/
#include "muparserx/FuncCommon.h"

#include <cassert>
#include <cmath>
#include <functional>
#include <string>
#include <iostream>

#include "muparserx/Value.h"
#include "muparserx/ParserBase.h"


MUP_NAMESPACE_START

  //------------------------------------------------------------------------------
  //
  // FunParserID
  //
  //------------------------------------------------------------------------------

  FunParserID::FunParserID()
    :ICallback(cmFUNC, _T("parserid"), 0)
  {}

  //------------------------------------------------------------------------------
  void FunParserID::Eval(ptr_val_type *stack, int /*a_iArgc*/, int /*nret*/)
  {
    string_type sVer = _T("muParserX V") + GetParent()->GetVersion();
    Return(stack, 0, sVer);
  }

  //------------------------------------------------------------------------------
  const char_type* FunParserID::GetDesc() const
  {
    return _T("parserid() - muParserX version information");
  }

  //------------------------------------------------------------------------------
  IToken* FunParserID::Clone() const
  {
    return new FunParserID(*this);
  }

  //------------------------------------------------------------------------------
  /** \brief Get an element of a vector or, if there is no vector, one of the arguments. 
      \param buf Used for storing the element of a vector
  */
  static const IValue& GetElement(ptr_val_type *stack, int argc, int i, Value &buf)
  {
    if (argc == 1 && stack[0]->IsMatrix())
    {
      const matrix_type &m = stack[0]->GetArray();
      m.Get(i % m.GetRows(), i / m.GetRows(), buf);
      return buf;
    }

    return *stack[i];
  }

  //------------------------------------------------------------------------------
  /** \brief Get the number of elements accessible with GetElement. */
  static int GetElementCount(ptr_val_type *stack, int argc)
  {
    if (argc != 1)
      return argc;

    if (stack[0]->GetRows() != 1 && stack[0]->GetCols() != 1)
      throw MatrixError("Vector expected");

    return stack[0]->GetRows() * stack[0]->GetCols();
  }

  //------------------------------------------------------------------------------
  /** \brief Find the first element for which no other element is better. 

    The values are either the elements of a single vector or the arguments. Nan is ignored.
  */
  template<typename TBetter>
  static int FindExtremum(ptr_val_type *stack, int argc, TBetter better, float_type &best)
  {
    const int num = GetElementCount(stack, argc);
    if (num == 0)
      throw ParserError(ErrorContext(ecEMPTY_MATRIX));

    int pos = 0;
    Value buf;
    best = 0;
    for (int i = 0; i < num; ++i)
    {
      const IValue &elem = GetElement(stack, argc, i, buf);
      if (!elem.IsNonComplexScalar())
      {
        ErrorContext err;
        err.Errc = ecTYPE_CONFLICT_FUN;
        err.Arg = (num == argc) ? i + 1 : 1;
        err.Type1 = elem.GetType();
        err.Type2 = 'f';
        throw ParserError(err);
      }

      const float_type val = elem.GetFloat();
      if (i == 0 || better(val, best) || (std::isnan(best) && !std::isnan(val)))
      {
        best = val;
        pos = i;
      }
    }

    return pos;
  }

  //------------------------------------------------------------------------------
  //
  // Max Function
  //
  //------------------------------------------------------------------------------

  FunMax::FunMax() : ICallback(cmFUNC, _T("max"), -1, 2)
  {}

  //------------------------------------------------------------------------------
  void FunMax::Eval(ptr_val_type *stack, int argc, int nret)
  {
    if (argc < 1)
        throw ParserError(ErrorContext(ecTOO_FEW_PARAMS, GetExprPos(), GetIdent()));

    float_type val;
    const int pos = FindExtremum(stack, argc, std::greater<float_type>(), val);
    Return(stack, 0, val);
    if (nret > 1)
      Return(stack, 1, (float_type)(pos + GetParent()->GetIndexBase()));
  }

  //------------------------------------------------------------------------------
  const char_type* FunMax::GetDesc() const
  {
    return _T("max(x,y,...,z), max(v) - Returns the maximum value and its position.");
  }

  //------------------------------------------------------------------------------
  IToken* FunMax::Clone() const
  {
    return new FunMax(*this);
  }

  //------------------------------------------------------------------------------
  //
  // Min Function
  //
  //------------------------------------------------------------------------------

  FunMin::FunMin() : ICallback(cmFUNC, _T("min"), -1, 2)
  {}

  //------------------------------------------------------------------------------
  /** \brief Returns the minimum value of all values. 
      \param stack Stack position of the first argument and of the return value
      \param argc Number of arguments
  */
  void FunMin::Eval(ptr_val_type *stack, int argc, int nret)
  {
    if (argc < 1)
        throw ParserError(ErrorContext(ecTOO_FEW_PARAMS, GetExprPos(), GetIdent()));

    float_type val;
    const int pos = FindExtremum(stack, argc, std::less<float_type>(), val);
    Return(stack, 0, val);
    if (nret > 1)
      Return(stack, 1, (float_type)(pos + GetParent()->GetIndexBase()));
  }

  //------------------------------------------------------------------------------
  const char_type* FunMin::GetDesc() const
  {
    return _T("min(x,y,...,z), min(v) - Returns the minimum value and its position.");
  }

  //------------------------------------------------------------------------------
  IToken* FunMin::Clone() const
  {
    return new FunMin(*this);
  }

  //------------------------------------------------------------------------------
  //
  // class FunSum
  //
  //------------------------------------------------------------------------------

  FunSum::FunSum() 
    :ICallback(cmFUNC, _T("sum"), -1)
  {}

  //------------------------------------------------------------------------------
  /** \brief Returns the minimum value of all values. 
      \param stack Stack position of the first argument and of the return value
      \param argc Number of arguments
  */
  void FunSum::Eval(ptr_val_type *stack, int a_iArgc, int /*nret*/)
  {
    if (a_iArgc < 1)
        throw ParserError(ErrorContext(ecTOO_FEW_PARAMS, GetExprPos(), GetIdent()));

    float_type sum(0);
    Value buf;
    const int num = GetElementCount(stack, a_iArgc);

    for (int i=0; i<num; ++i)
    {
      const IValue &elem = GetElement(stack, a_iArgc, i, buf);
      switch(elem.GetType())
      {
      case 'f': 
      case 'i': 
      case 'b': sum += elem.GetFloat();   break; // true counts as 1
      default:
        {
          ErrorContext err;
          err.Errc = ecTYPE_CONFLICT_FUN;
          err.Arg = (num == a_iArgc) ? i+1 : 1;
          err.Type1 = elem.GetType();
          err.Type2 = 'f';
          throw ParserError(err);
        }
      }
    }
    
    Return(stack, 0, sum);
  }

  //------------------------------------------------------------------------------
  const char_type* FunSum::GetDesc() const
  {
    return _T("sum(x,y,...,z), sum(v) - Returns the sum of all arguments or of all elements of a vector.");
  }

  //------------------------------------------------------------------------------
  IToken* FunSum::Clone() const
  {
    return new FunSum(*this);
  }

  //------------------------------------------------------------------------------
  //
  // SizeOf
  //
  //------------------------------------------------------------------------------

  FunSizeOf::FunSizeOf()
    :ICallback(cmFUNC, _T("sizeof"), 1)
  {}

  //------------------------------------------------------------------------------
  FunSizeOf::~FunSizeOf()
  {}

  //------------------------------------------------------------------------------
  /** \brief Returns the number of elements stored in the first parameter. */
  void FunSizeOf::Eval(ptr_val_type *stack, [[maybe_unused]] int a_iArgc, int /*nret*/)
  {
    assert(a_iArgc==1);
    Return(stack, 0, (float_type)stack[0]->GetArray().GetRows());
  }

  //------------------------------------------------------------------------------
  const char_type* FunSizeOf::GetDesc() const
  {
    return _T("sizeof(a) - Returns the number of elements in a.");
  }

  //------------------------------------------------------------------------------
  IToken* FunSizeOf::Clone() const
  {
    return new FunSizeOf(*this);
  }

  //------------------------------------------------------------------------------
  //
  // Greatest common divisor
  //
  //------------------------------------------------------------------------------

  FunGcd::FunGcd()
    :ICallback(cmFUNC, _T("gcd"), 2, 3)
  {}

  //------------------------------------------------------------------------------
  void FunGcd::Eval(ptr_val_type *stack, int argc, int /*nret*/)
  {
    for (int i = 0; i < argc; ++i)
    {
      if (!stack[i]->IsInteger())
        throw ParserError(ErrorContext(ecTYPE_CONFLICT_FUN, GetExprPos(), GetIdent(), stack[i]->GetType(), 'i', i + 1));
    }

    // Extended euclidean algorithm. At any time: g = u*a + v*b and g1 = u1*a + v1*b
    float_type g = stack[0]->GetFloat(), u = 1, v = 0,
               g1 = stack[1]->GetFloat(), u1 = 0, v1 = 1;
    while (g1 != 0)
    {
      const float_type rest = std::fmod(g, g1), q = (g - rest) / g1;
      const float_type u2 = u - q * u1, v2 = v - q * v1;
      g = g1;   u = u1;   v = v1;
      g1 = rest; u1 = u2; v1 = v2;
    }

    const float_type sign = (g < 0) ? -1 : 1;
    Return(stack, 0, sign * g);
    Return(stack, 1, sign * u);
    Return(stack, 2, sign * v);
  }

  //------------------------------------------------------------------------------
  const char_type* FunGcd::GetDesc() const
  {
    return _T("[g,u,v]=gcd(a,b) - Returns the greatest common divisor g and factors with g=u*a+v*b.");
  }

  //------------------------------------------------------------------------------
  IToken* FunGcd::Clone() const
  {
    return new FunGcd(*this);
  }

  //------------------------------------------------------------------------------
  //
  // Cartesian to polar coordinates
  //
  //------------------------------------------------------------------------------

  FunCart2Pol::FunCart2Pol()
    :ICallback(cmFUNC, _T("cart2pol"), 2, 2)
  {}

  //------------------------------------------------------------------------------
  void FunCart2Pol::Eval(ptr_val_type *stack, int argc, int /*nret*/)
  {
    for (int i = 0; i < argc; ++i)
    {
      if (!stack[i]->IsNonComplexScalar())
        throw ParserError(ErrorContext(ecTYPE_CONFLICT_FUN, GetExprPos(), GetIdent(), stack[i]->GetType(), 'f', i + 1));
    }

    const float_type x = stack[0]->GetFloat(), y = stack[1]->GetFloat();
    Return(stack, 0, std::atan2(y, x));
    Return(stack, 1, std::hypot(x, y));
  }

  //------------------------------------------------------------------------------
  const char_type* FunCart2Pol::GetDesc() const
  {
    return _T("[theta,r]=cart2pol(x,y) - Converts cartesian into polar coordinates.");
  }

  //------------------------------------------------------------------------------
  IToken* FunCart2Pol::Clone() const
  {
    return new FunCart2Pol(*this);
  }

  //------------------------------------------------------------------------------
  //
  // Polar to cartesian coordinates
  //
  //------------------------------------------------------------------------------

  FunPol2Cart::FunPol2Cart()
    :ICallback(cmFUNC, _T("pol2cart"), 2, 2)
  {}

  //------------------------------------------------------------------------------
  void FunPol2Cart::Eval(ptr_val_type *stack, int argc, int /*nret*/)
  {
    for (int i = 0; i < argc; ++i)
    {
      if (!stack[i]->IsNonComplexScalar())
        throw ParserError(ErrorContext(ecTYPE_CONFLICT_FUN, GetExprPos(), GetIdent(), stack[i]->GetType(), 'f', i + 1));
    }

    const float_type theta = stack[0]->GetFloat(), r = stack[1]->GetFloat();
    Return(stack, 0, r * std::cos(theta));
    Return(stack, 1, r * std::sin(theta));
  }

  //------------------------------------------------------------------------------
  const char_type* FunPol2Cart::GetDesc() const
  {
    return _T("[x,y]=pol2cart(theta,r) - Converts polar into cartesian coordinates.");
  }

  //------------------------------------------------------------------------------
  IToken* FunPol2Cart::Clone() const
  {
    return new FunPol2Cart(*this);
  }

  //------------------------------------------------------------------------------
  /** \brief Count the elements of a boolean vector that are true. */
  static int CountTrue(ptr_val_type *stack, int num)
  {
    int count = 0;
    Value buf;
    for (int i = 0; i < num; ++i)
      count += GetElement(stack, 1, i, buf).GetBool() ? 1 : 0;

    return count;
  }

  //------------------------------------------------------------------------------
  //
  // class FunAny
  //
  //------------------------------------------------------------------------------

  FunAny::FunAny()
    :ICallback(cmFUNC, _T("any"), 1)
  {}

  //------------------------------------------------------------------------------
  void FunAny::Eval(ptr_val_type *stack, int argc, int /*nret*/)
  {
    const int num = GetElementCount(stack, argc);
    Return(stack, 0, CountTrue(stack, num) > 0);
  }

  //------------------------------------------------------------------------------
  const char_type* FunAny::GetDesc() const
  {
    return _T("any(v) - Returns true if at least one element of a boolean vector is true.");
  }

  //------------------------------------------------------------------------------
  IToken* FunAny::Clone() const
  {
    return new FunAny(*this);
  }

  //------------------------------------------------------------------------------
  //
  // class FunAll
  //
  //------------------------------------------------------------------------------

  FunAll::FunAll()
    :ICallback(cmFUNC, _T("all"), 1)
  {}

  //------------------------------------------------------------------------------
  void FunAll::Eval(ptr_val_type *stack, int argc, int /*nret*/)
  {
    const int num = GetElementCount(stack, argc);
    Return(stack, 0, CountTrue(stack, num) == num);
  }

  //------------------------------------------------------------------------------
  const char_type* FunAll::GetDesc() const
  {
    return _T("all(v) - Returns true if all elements of a boolean vector are true.");
  }

  //------------------------------------------------------------------------------
  IToken* FunAll::Clone() const
  {
    return new FunAll(*this);
  }

MUP_NAMESPACE_END
