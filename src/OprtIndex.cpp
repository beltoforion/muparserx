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
#include "muparserx/OprtIndex.h"
#include "muparserx/Variable.h"
#include "muparserx/ParserBase.h"

MUP_NAMESPACE_START

    //-----------------------------------------------------------------------------------------------
    //
    //  class  OprtIndex
    //
    //-----------------------------------------------------------------------------------------------

    OprtIndex::OprtIndex(const std::vector<bool> &whole)
        :ICallback(cmIC, _T("Index operator"), -1)
        ,m_whole(whole)
        ,m_bAssignTarget(false)
    {}

    //-----------------------------------------------------------------------------------------------
    /** \brief Convert an index into a zero based matrix position. 
        \param size Number of positions available
        \param base Index of the first element
    */
    static int ToMatrixPos(const IValue &idx, int size, int base)
    {
        if (!idx.IsInteger())
        {
            ErrorContext errc(ecTYPE_CONFLICT_IDX);
            errc.Type1 = idx.GetType();
            errc.Type2 = 'i';
            throw ParserError(errc);
        }

        int_type i = idx.GetInteger();
        if (i < base || i - base >= size)
            throw ParserError(ErrorContext(ecINDEX_OUT_OF_BOUNDS));

        return (int)i - base;
    }

    //-----------------------------------------------------------------------------------------------
    /** \brief Returns true for matrices with boolean elements. They select the elements at the 
               positions of the true values. */
    static bool IsMask(const IValue &idx)
    {
        return idx.IsMatrix() && idx.GetRows() > 0 && idx.GetCols() > 0 && idx.GetArray().At(0, 0).GetType() == 'b';
    }

    //-----------------------------------------------------------------------------------------------
    /** \brief Get the zero based positions selected by an index. There may be none if it is a condition.
        \param idx A scalar or a matrix
        \param whole If true all positions are selected, idx is ignored
        \param size Number of positions available
        \param base Index of the first element
    */
    static std::vector<int> GetPositions(const IValue &idx, bool whole, int size, int base)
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
                        pos.push_back(ToMatrixPos(m.At(row, col), size, base));
                    else if (m.At(row, col).GetBool())
                        pos.push_back(col * m.GetRows() + row);
                }
            }
        }
        else if (idx.GetType() == 'b' && size == 1)
        {
            // The result of a condition applied to a single value: x(x>1)
            if (idx.GetBool())
                pos.push_back(0);
        }
        else
            pos.push_back(ToMatrixPos(idx, size, base));

        return pos;
    }

    //-----------------------------------------------------------------------------------------------
    /** \brief Index operator implementation
    \param stack The indexed value followed by the indices. The first index is set with ParserXBase::SetIndexStyle.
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
            const int base = GetParent()->GetIndexBase();
            const IValue &idx1 = *stack[1];

            // Shortcut for reading a single element
            const bool bScalarIdx = idx1.IsScalar() && !m_whole[0] && (argc == 2 || (stack[2]->IsScalar() && !m_whole[1]));
            if (bScalarIdx && !m_bAssignTarget && stack[0]->IsMatrix())
            {
                const int pos = ToMatrixPos(idx1, (argc == 3) ? rows : rows * cols, base);
                const int row = (argc == 3) ? pos : pos % rows;
                const int col = (argc == 3) ? ToMatrixPos(*stack[2], cols, base) : pos / rows;
                const Value elem = stack[0]->GetArray().At(row, col);
                Return(stack, 0, elem);
                return;
            }

            // Dimension of the result and the positions of its elements
            int outRows = 1, outCols = 1;
            std::vector<int> vPos;

            const std::vector<int> vIdx1 = GetPositions(idx1, m_whole[0], (argc == 3) ? rows : rows * cols, base);
            if (argc == 3)
            {
                const std::vector<int> vIdx2 = GetPositions(*stack[2], m_whole[1], cols, base);
                outRows = (int)vIdx1.size();
                outCols = (int)vIdx2.size();
                vPos.reserve(matrix_type::CheckedSize(outRows, outCols));
                for (int col : vIdx2)
                {
                    for (int row : vIdx1)
                        vPos.push_back(col * rows + row);
                }
            }
            else
            {
                vPos = vIdx1;

                // v(:) is a column. Elements of a vector have the orientation of this vector, 
                // in all other cases the result has the shape of the index.
                const int num = (int)vPos.size();
                outRows = num;
                if (!m_whole[0] && num > 0)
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
            }

            const bool bAssign = m_bAssignTarget && stack[0]->IsVariable();
            if (vPos.empty() && !bAssign)
                throw ParserError(ErrorContext(ecEMPTY_MATRIX));

            // The return value is a copy
            Value val(_T('v'));
            if (vPos.size() == 1)
                val = stack[0]->IsMatrix() ? Value(stack[0]->GetArray().At(vPos[0] % rows, vPos[0] / rows)) : Value(*stack[0]);
            else if (stack[0]->IsMatrix() && !vPos.empty())
                val = Value(stack[0]->GetArray().Select(vPos, outRows, outCols));
            else if (!vPos.empty())
                val = Value(matrix_type(outRows, outCols, Value(*stack[0])));

            if (bAssign)
            {
                IValue *pSource = stack[0].Get();
                while (Variable *pVar = dynamic_cast<Variable*>(pSource))
                    pSource = pVar->GetPtr();

                stack[0].Reset(new IndexedValue(pSource->AsValue(), vPos, argc == 2, val));
            }
            else
                Return(stack, 0, val);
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
    //  class  IndexedValue
    //
    //-----------------------------------------------------------------------------------------------

    IndexedValue::IndexedValue(Value *source, const std::vector<int> &pos, bool linear, const Value &val)
        :Value(val)
        ,m_pSource(source)
        ,m_rows(source->GetRows())
        ,m_cols(source->GetCols())
        ,m_pos(pos)
        ,m_linear(linear)
    {}

    //-----------------------------------------------------------------------------------------------
    /** \brief Returns true, objects of this class must not be overwritten by return values. */
    bool IndexedValue::IsVariable() const
    {
        return true;
    }

    //-----------------------------------------------------------------------------------------------
    IToken* IndexedValue::Clone() const
    {
        return new IndexedValue(*this);
    }

    //-----------------------------------------------------------------------------------------------
    /** \brief Assign new values to the selected elements of the variable. 
        \param val Either a single value for all elements or a matrix having the same shape
    */
    void IndexedValue::Store(const IValue &val)
    {
        // The variable may have been changed since the index was evaluated: A(3)=(A=1)
        bool bValid = m_pSource->GetRows() == m_rows && m_pSource->GetCols() == m_cols;
        if (bValid && val.IsMatrix())
        {
            // The orientation of vectors does not matter
            const int num = (int)m_pos.size(), rows = val.GetRows(), cols = val.GetCols();
            const bool bVectors = (rows == 1 || cols == 1) && (GetRows() == 1 || GetCols() == 1);
            bValid = rows * cols == num && num > 1 && (m_linear || bVectors || (rows == GetRows() && cols == GetCols()));
        }

        if (!bValid)
            throw MatrixError("Matrix dimension mismatch");

        m_pSource->SetElements(m_pos, val);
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
    int TokenIndexLast::GetLast(const IValue &indexed, int base) const
    {
        const int rows = indexed.GetRows(), cols = indexed.GetCols();
        const int num = (m_count == 1) ? rows * cols : (m_idx == 0) ? rows : cols;
        return num - 1 + base;
    }
MUP_NAMESPACE_END
