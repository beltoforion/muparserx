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
#include "mpOprtIndex.h"
#include "mpVariable.h"

MUP_NAMESPACE_START

    //-----------------------------------------------------------------------------------------------
    //
    //  class  OprtIndex
    //
    //-----------------------------------------------------------------------------------------------

    OprtIndex::OprtIndex()
        :ICallback(cmIC, _T("Index operator"), -1)
    {}

    //-----------------------------------------------------------------------------------------------
    /** \brief Convert a one based index into a zero based matrix position. */
    static int ToMatrixPos(const IValue &idx, int size)
    {
        if (!idx.IsInteger())
        {
            ErrorContext errc(ecTYPE_CONFLICT_IDX);
            errc.Type1 = idx.GetType();
            errc.Type2 = 'i';
            throw ParserError(errc);
        }

        int_type i = idx.GetInteger();
        if (i < 1 || i > size)
            throw ParserError(ErrorContext(ecINDEX_OUT_OF_BOUNDS, -1, idx.GetIdent()));

        return (int)i - 1;
    }

    //-----------------------------------------------------------------------------------------------
    /** \brief Index operator implementation
    \param stack The indexed value followed by the indices. Indices are one based.
    \param argc One more than the number of indices (=dimension) used in the expression. There must 
            be 1 or 2 indices since three dimensional data structures are not supported by muParserX.
    */
    void OprtIndex::Eval(ptr_val_type *stack, int argc, int /*nret*/)
    {
        try
        {
            int rows = stack[0]->GetRows();
            int cols = stack[0]->GetCols();
            int row = 0, col = 0;

            if (argc == 3)
            {
                row = ToMatrixPos(*stack[1], rows);
                col = ToMatrixPos(*stack[2], cols);
            }
            else if (argc == 2 && cols == 1)
                row = ToMatrixPos(*stack[1], rows);
            else if (argc == 2 && rows == 1)
                col = ToMatrixPos(*stack[1], cols);
            else
                throw ParserError(ErrorContext(ecINDEX_DIMENSION, -1, GetIdent()));

            // If the index operator is applied to a variable the return value is also a variable
            // pointing to a specific cell in the matrix. If the operator is applied to a value
            // the return value is also a value.
            if (stack[0]->IsVariable())
            {
                Variable *pCell = new Variable(&stack[0]->At(row, col));
                pCell->AddFlags(IToken::flMATRIX_CELL);
                stack[0].Reset(pCell);
            }
            else
                Return(stack, 0, stack[0]->At(row, col));
        }
        catch(ParserError &exc)
        {
            exc.GetContext().Pos = GetExprPos();
            throw exc;
        }
    }

    //-----------------------------------------------------------------------------------------------
    const char_type* OprtIndex::GetDesc() const
    {
        return _T("[,] - The index operator.");
    }

    //-----------------------------------------------------------------------------------------------
    IToken* OprtIndex::Clone() const
    {
        return new OprtIndex(*this); 
    }

MUP_NAMESPACE_END
