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
#include <algorithm>
#include <climits>
#include <cmath>
#include <limits>

#include "muparserx/OprtMatrix.h"
#include "muparserx/LinAlg.h"
#include "muparserx/ParserBase.h"


MUP_NAMESPACE_START

//-------------------------------------------------------------------------------------------------
//
//  class  OprtTranspose
//
//-------------------------------------------------------------------------------------------------

  OprtTranspose::OprtTranspose(const char_type *a_szIdent, bool a_bConjugate)
    :IOprtPostfix(a_szIdent)
    ,m_bConjugate(a_bConjugate)
  {}

  //-------------------------------------------------------------------------------------------------
  void OprtTranspose::Eval(ptr_val_type *stack, int /*a_iArgc*/, int /*nret*/)
  {
    if (stack[0]->IsMatrix())
    {
      matrix_type matrix = stack[0]->GetArray();
      matrix.Transpose();
      if (m_bConjugate)
        matrix.Conjugate();

      Return(stack, 0, matrix);
    }
    else if (m_bConjugate && stack[0]->IsComplex())
      Return(stack, 0, std::conj(stack[0]->GetComplex()));
    else
      Return(stack, 0, *stack[0]);
  }

  //-------------------------------------------------------------------------------------------------
  const char_type* OprtTranspose::GetDesc() const
  {
    return m_bConjugate ? _T("foo' - Complex conjugate transpose of a matrix.") 
                        : _T("foo.' - Transpose of a matrix.");
  }

  //-------------------------------------------------------------------------------------------------
  IToken* OprtTranspose::Clone() const
  {
    return new OprtTranspose(*this); 
  }

  //-----------------------------------------------------------------------------------------------
  //
  //  class  OprtCreateArray
  //
  //-----------------------------------------------------------------------------------------------

  OprtCreateArray::OprtCreateArray(const std::vector<int> &rows)
      :ICallback(cmSBC, _T("Array constructor"), -1)
      ,m_rows(rows)
  {}

  //-----------------------------------------------------------------------------------------------
  void OprtCreateArray::Eval(ptr_val_type *stack, int /*argc*/, int /*nret*/)
  {
	  // Determine the dimension of the result. All elements of a row must have the same height,
	  // all rows must have the same width.
	  int height = 0, width = 0, idx = 0;
	  for (std::size_t r = 0; r < m_rows.size(); ++r)
	  {
		  int rowHeight = stack[idx]->GetRows(), rowWidth = 0;
		  for (int i = 0; i < m_rows[r]; ++i, ++idx)
		  {
			  if (stack[idx]->GetRows() != rowHeight)
				  throw MatrixError("Matrix dimension mismatch");

			  rowWidth += stack[idx]->GetCols();
		  }

		  if (r > 0 && rowWidth != width)
			  throw MatrixError("Matrix dimension mismatch");

		  width = rowWidth;
		  height += rowHeight;
	  }

	  // A single string prevents the conversion of all other elements
	  Value first(false);
	  for (int i = 0; i < idx; ++i)
	  {
		  const char_type type = stack[i]->IsMatrix() ? stack[i]->GetArray().Pack().GetType() : stack[i]->GetType();
		  if (type == 'm' || type == 's' || type == 'v')
			  first = _T("");
	  }

	  matrix_type m(height, width, first);
	  int row = 0;
	  idx = 0;
	  for (int elements : m_rows)
	  {
		  int rowHeight = stack[idx]->GetRows(), col = 0;
		  for (int i = 0; i < elements; ++i, ++idx)
		  {
			  const IValue &elem = *stack[idx];
			  if (elem.IsMatrix())
			  {
				  const matrix_type &src = elem.GetArray();
				  for (int y = 0; y < src.GetRows(); ++y)
				  {
					  for (int x = 0; x < src.GetCols(); ++x)
						  m.Set(row + y, col + x, src.At(y, x));
				  }
			  }
			  else
				  m.Set(row, col, elem);

			  col += elem.GetCols();
		  }

		  row += rowHeight;
	  }

	  Return(stack, 0, m);
  }

  //-----------------------------------------------------------------------------------------------
  const char_type* OprtCreateArray::GetDesc() const
  {
	  return _T("[,;] - Array construction operator.");
  }

  //-----------------------------------------------------------------------------------------------
  IToken* OprtCreateArray::Clone() const
  {
	  return new OprtCreateArray(*this);
  }

//-----------------------------------------------------------
//
// class OprtColon
//
//-----------------------------------------------------------

  OprtColon::OprtColon() 
    :IOprtBin(_T(":"), (int)prCOLON, oaLEFT) 
  {}

  //-----------------------------------------------------------
  /** \brief Turn "a:b" into "a:step:b". 
      \return false if there already is a step
  */
  bool OprtColon::AddStep()
  {
    if (GetArgc() == 3)
      return false;

    SetArgc(3);
    return true;
  }

  //-----------------------------------------------------------
  void OprtColon::Eval(ptr_val_type *stack, int argc, int /*nret*/)
  { 
    for (int i = 0; i < argc; ++i)
    {
      if (!stack[i]->IsNonComplexScalar())
        throw ParserError( ErrorContext(ecTYPE_CONFLICT_FUN, -1, GetIdent(), stack[i]->GetType(), 'f', i + 1)); 
    }

    const float_type first = stack[0]->GetFloat(),
                     step = (argc == 3) ? stack[1]->GetFloat() : 1,
                     last = stack[argc - 1]->GetFloat();

    // Tolerance for rounding errors: 0:0.1:0.3 must have 4 elements
    const float_type tol = 4 * std::numeric_limits<float_type>::epsilon() * std::max(std::fabs(first), std::fabs(last));
    const float_type num = std::floor((last - first) / step + tol / std::fabs(step)) + 1;

    if (step == 0 || num < 1)
      throw ParserError(ErrorContext(ecEMPTY_MATRIX, GetExprPos(), GetIdent()));

    if (std::isnan(num))
      throw ParserError(ErrorContext(ecDOMAIN_ERROR, GetExprPos(), GetIdent()));

    std::vector<float_type> data(matrix_type::CheckedSize(1, (int)std::min(num, (float_type)INT_MAX)));
    for (std::size_t i = 0; i < data.size(); ++i)
    {
      const float_type v = (i == 0) ? first : first + i * step; // step may be infinite
      data[i] = (step > 0) ? std::min(v, last) : std::max(v, last);
    }

    Return(stack, 0, matrix_type(1, (int)num, std::move(data))); 
  }

  //-----------------------------------------------------------
  const char_type* OprtColon::GetDesc() const 
  { 
    return _T("a:b, a:step:b - Creates a row vector from a range"); 
  }
  
  //-----------------------------------------------------------
  IToken* OprtColon::Clone() const
  { 
    return new OprtColon(*this); 
  }

  //-----------------------------------------------------------------------------------------------
  //
  //  class  OprtLeftDiv
  //
  //-----------------------------------------------------------------------------------------------

  OprtLeftDiv::OprtLeftDiv()
    :IOprtBin(_T("\\"), (int)prMUL_DIV, oaLEFT)
  {}

  //-----------------------------------------------------------------------------------------------
  void OprtLeftDiv::Eval(ptr_val_type *stack, int argc, int /*nret*/)
  {
    if (stack[0]->IsMatrix())
      Return(stack, 0, LinSolve(GetParent()->GetLinAlg(), *stack[0], *stack[1]));
    else if (EvalElementwise(stack, argc))
      return;
    else if (stack[0]->IsComplex() || stack[1]->IsComplex())
      Return(stack, 0, stack[1]->GetComplex() / stack[0]->GetComplex());
    else
      Return(stack, 0, stack[1]->GetFloat() / stack[0]->GetFloat());
  }

  //-----------------------------------------------------------------------------------------------
  const char_type* OprtLeftDiv::GetDesc() const
  {
    return _T("A\\b - Solves the linear system A*x = b. Returns the least squares solution if A is not a square matrix.");
  }

  //-----------------------------------------------------------------------------------------------
  IToken* OprtLeftDiv::Clone() const
  {
    return new OprtLeftDiv(*this); 
  }

MUP_NAMESPACE_END
