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

    OprtIndex::OprtIndex(const std::vector<bool> &whole)
        :ICallback(cmIC, _T("Index operator"), -1)
        ,m_whole(whole)
    {}

    //-----------------------------------------------------------------------------------------------
    /** \brief Convert a one based index into a zero based matrix position. */
    static int ToMatrixPos(const IValue &idx, int size)
    {
        // The result of a condition applied to a single value: x(x>1)
        if (idx.GetType() == 'b' && size == 1)
        {
            if (!idx.GetBool())
                throw ParserError(ErrorContext(ecEMPTY_MATRIX));

            return 0;
        }

        if (!idx.IsInteger())
        {
            ErrorContext errc(ecTYPE_CONFLICT_IDX);
            errc.Type1 = idx.GetType();
            errc.Type2 = 'i';
            throw ParserError(errc);
        }

        int_type i = idx.GetInteger();
        if (i < 1 || i > size)
            throw ParserError(ErrorContext(ecINDEX_OUT_OF_BOUNDS));

        return (int)i - 1;
    }

    //-----------------------------------------------------------------------------------------------
    /** \brief Returns true for matrices with boolean elements. They select the elements at the 
               positions of the true values. */
    static bool IsMask(const IValue &idx)
    {
        return idx.IsMatrix() && idx.GetArray().At(0, 0).GetType() == 'b';
    }

    //-----------------------------------------------------------------------------------------------
    /** \brief Get the zero based positions selected by an index. 
        \param idx A scalar or a matrix
        \param whole If true all positions are selected, idx is ignored
        \param size Number of positions available
    */
    static std::vector<int> GetPositions(const IValue &idx, bool whole, int size)
    {
        std::vector<int> pos;
        if (whole)
        {
            for (int i = 0; i < size; ++i)
                pos.push_back(i);
        }
        else if (idx.IsMatrix())
        {
            const matrix_type &m = idx.GetArray();
            const bool bMask = IsMask(idx);
            if (bMask && m.GetRows() * m.GetCols() != size)
                throw MatrixError("Matrix dimension mismatch");

            for (int col = 0; col < m.GetCols(); ++col)
            {
                for (int row = 0; row < m.GetRows(); ++row)
                {
                    if (!bMask)
                        pos.push_back(ToMatrixPos(m.At(row, col), size));
                    else if (m.At(row, col).GetBool())
                        pos.push_back(col * m.GetRows() + row);
                }
            }

            if (pos.empty())
                throw ParserError(ErrorContext(ecEMPTY_MATRIX));
        }
        else
            pos.push_back(ToMatrixPos(idx, size));

        return pos;
    }

    //-----------------------------------------------------------------------------------------------
    /** \brief Index operator implementation
    \param stack The indexed value followed by the indices. Indices are one based.
    \param argc One more than the number of indices (=dimension) used in the expression. There must 
            be 1 or 2 indices since three dimensional data structures are not supported by muParserX.

    A single index counts the elements column by column. Indices may be vectors, "v([1,3])" selects 
    two elements. A matrix with boolean elements selects the elements at the positions of the true values.
    */
    void OprtIndex::Eval(ptr_val_type *stack, int argc, int /*nret*/)
    {
        try
        {
            if (argc < 2 || argc > 3)
                throw ParserError(ErrorContext(ecINDEX_DIMENSION, -1, GetIdent()));

            const int rows = stack[0]->GetRows();
            const int cols = stack[0]->GetCols();
            const IValue &idx1 = *stack[1];

            bool bElement = !m_whole[0] && !idx1.IsMatrix();
            if (argc == 3)
                bElement = bElement && !m_whole[1] && !stack[2]->IsMatrix();

            if (bElement)
            {
                int row, col;
                if (argc == 3)
                {
                    row = ToMatrixPos(idx1, rows);
                    col = ToMatrixPos(*stack[2], cols);
                }
                else
                {
                    int pos = ToMatrixPos(idx1, rows * cols);
                    row = pos % rows;
                    col = pos / rows;
                }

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

                return;
            }

            // More than one element: the return value is a copy
            matrix_type m;
            if (argc == 3)
            {
                const std::vector<int> vRow = GetPositions(idx1, m_whole[0], rows);
                const std::vector<int> vCol = GetPositions(*stack[2], m_whole[1], cols);

                m = matrix_type((int)vRow.size(), (int)vCol.size());
                for (int i = 0; i < m.GetRows(); ++i)
                {
                    for (int j = 0; j < m.GetCols(); ++j)
                        m.At(i, j) = stack[0]->At(vRow[i], vCol[j]);
                }
            }
            else
            {
                const std::vector<int> vPos = GetPositions(idx1, m_whole[0], rows * cols);
                const int num = (int)vPos.size();

                // v(:) is a column. Elements of a vector have the orientation of this vector, 
                // in all other cases the result has the shape of the index.
                int outRows = num, outCols = 1;
                if (!m_whole[0])
                {
                    const bool bMask = IsMask(idx1);
                    bool bVectorIdx = bMask || idx1.GetRows() == 1 || idx1.GetCols() == 1;
                    if (bVectorIdx && rows == 1 && cols > 1)
                    {
                        outRows = 1;
                        outCols = num;
                    }
                    else if (!bVectorIdx || cols > 1 || rows == 1)
                    {
                        outRows = !bMask ? idx1.GetRows() : (idx1.GetRows() == 1) ? 1 : num;
                        outCols = num / outRows;
                    }
                }

                m = matrix_type(outRows, outCols);
                for (int i = 0; i < num; ++i)
                    m.At(i % outRows, i / outRows) = stack[0]->At(vPos[i] % rows, vPos[i] / rows);
            }

            Return(stack, 0, m);
        }
        catch(ParserError &exc)
        {
            exc.GetContext().Pos = GetExprPos();
            exc.GetContext().Ident = stack[0]->GetIdent();
            throw exc;
        }
        catch(MatrixError &)
        {
            throw ParserError(ErrorContext(ecMATRIX_DIMENSION_MISMATCH, GetExprPos(), GetIdent()));
        }
    }

    //-----------------------------------------------------------------------------------------------
    const char_type* OprtIndex::GetDesc() const
    {
        return _T("(,) - The index operator.");
    }

    //-----------------------------------------------------------------------------------------------
    IToken* OprtIndex::Clone() const
    {
        return new OprtIndex(*this); 
    }

    //-----------------------------------------------------------------------------------------------
    //
    //  class  TokenIndexLast
    //
    //-----------------------------------------------------------------------------------------------

    TokenIndexLast::TokenIndexLast(int idx)
        :IToken(cmIDX_LAST, _T("end"))
        ,m_idx(idx)
        ,m_count(1)
    {}

    //-----------------------------------------------------------------------------------------------
    IToken* TokenIndexLast::Clone() const
    {
        return new TokenIndexLast(*this);
    }

    //-----------------------------------------------------------------------------------------------
    /** \brief Set the number of indices used by the index operator containing this token. */
    void TokenIndexLast::SetIndexCount(int count)
    {
        m_count = count;
    }

    //-----------------------------------------------------------------------------------------------
    int TokenIndexLast::GetLast(const IValue &indexed) const
    {
        if (m_count == 1)
            return indexed.GetRows() * indexed.GetCols();

        return (m_idx == 0) ? indexed.GetRows() : indexed.GetCols();
    }
MUP_NAMESPACE_END
