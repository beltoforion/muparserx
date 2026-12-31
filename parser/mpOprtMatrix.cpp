/*
               __________                                 ____  ___
    _____  __ _\______   \_____ _______  ______ __________\   \/  /
   /     \|  |  \     ___/\__  \\_  __ \/  ___// __ \_  __ \     / 
  |  Y Y  \  |  /    |     / __ \|  | \/\___ \\  ___/|  | \/     \ 
  |__|_|  /____/|____|    (____  /__|  /____  >\___  >__| /___/\  \
        \/                     \/           \/     \/           \_/
                                       Copyright (C) 2023, Ingo Berg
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
#include "mpOprtMatrix.h"


MUP_NAMESPACE_START

//-------------------------------------------------------------------------------------------------
//
//  class  OprtTranspose
//
//-------------------------------------------------------------------------------------------------

  OprtTranspose::OprtTranspose()
    :IOprtPostfix(_T("'"))
  {}

  //-------------------------------------------------------------------------------------------------
  void OprtTranspose::Eval(ptr_val_type *stack, int /*a_iArgc*/, int /*nret*/)
  {
    if (stack[0]->IsMatrix())
    {
      matrix_type matrix = stack[0]->GetArray();
      matrix.Transpose();
     Return(stack, 0, matrix);
    }
    else
      Return(stack, 0, *stack[0]);
  }

  //-------------------------------------------------------------------------------------------------
  const char_type* OprtTranspose::GetDesc() const
  {
    return _T("foo' - An operator for transposing a matrix.");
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

	  matrix_type m(height, width);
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
						  m.At(row + y, col + x) = src.At(y, x);
				  }
			  }
			  else
				  m.At(row, col) = elem;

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
    :IOprtBin(_T("~"), (int)prCOLON, oaLEFT) 
  {}

  //-----------------------------------------------------------
  void OprtColon::Eval(ptr_val_type *stack, int num, int /*nret*/)
  { 
    assert(num==2);

    const IValue *argMin = stack[0].Get();
    const IValue *argMax = stack[1].Get();
  
    if (!argMin->IsNonComplexScalar())
      throw ParserError( ErrorContext(ecTYPE_CONFLICT_FUN, -1, GetIdent(), argMin->GetType(), 'i', 1)); 

    if (!argMax->IsNonComplexScalar())
      throw ParserError( ErrorContext(ecTYPE_CONFLICT_FUN, -1, GetIdent(), argMax->GetType(), 'i', 1)); 

    if (*argMax < *argMin)
      throw ParserError(_T("Colon operator: Maximum value smaller than Minimum!")); 

    int n = (int)(argMax->GetFloat() - argMin->GetFloat()) + 1;
    matrix_type arr(n);
    for (int i=0; i<n; ++i)
      arr.At(i) = argMin->GetFloat() + i;

    Return(stack, 0, arr); 
  }

  //-----------------------------------------------------------
  const char_type* OprtColon::GetDesc() const 
  { 
    return _T(": - Colon operator"); 
  }
  
  //-----------------------------------------------------------
  IToken* OprtColon::Clone() const
  { 
    return new OprtColon(*this); 
  }
MUP_NAMESPACE_END
