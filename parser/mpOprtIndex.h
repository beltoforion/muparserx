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
#ifndef MP_OPRT_INDEX_H
#define MP_OPRT_INDEX_H

/** \file 
    \brief Definitions of index operator classes. 
*/

/** \defgroup binop Binary operator callbacks

  This group lists the objects representing the binary operators of muParserX.
*/

#include <cmath>
#include "mpIOprt.h"
#include "mpValue.h"
#include "mpError.h"


MUP_NAMESPACE_START

  //-----------------------------------------------------------------------------------------------
  /** \brief Default implementation of a multidimensional index operator.
  */
  class OprtIndex : public ICallback
  {
  public:
    /** \param whole For each index: true if it is a colon selecting the whole dimension */
    explicit OprtIndex(const std::vector<bool> &whole);
    virtual void Eval(ptr_val_type *stack, int argc, int nret) override;
    virtual const char_type* GetDesc() const override;
    virtual IToken* Clone() const override;

    /** \brief Must be called if something is assigned to the selected elements */
    void SetAssignTarget() { m_bAssignTarget = true; }

  private:
    std::vector<bool> m_whole;
    bool m_bAssignTarget;
  }; 

  //-----------------------------------------------------------------------------------------------
  /** \brief The left hand side of an assignment such as "A(1,2)=3" or "v(v>2)=0".

    A copy of the selected elements knowing where to find the original.
  */
  class IndexedValue : public Value
  {
  public:
    using Value::operator=;

    /** \param source The variable containing the elements
        \param pos The positions of the elements, zero based and counted column by column
        \param linear true if there was just a single index
        \param val Current value of the elements
    */
    IndexedValue(Value *source, const std::vector<int> &pos, bool linear, const Value &val);
    virtual bool IsVariable() const override;
    virtual IToken* Clone() const override;

    void Store(const IValue &val);

  private:
    Value *m_pSource;
    int m_rows;  ///< Size of the source when the index was evaluated
    int m_cols;
    std::vector<int> m_pos;
    bool m_linear;
  }; 

  //-----------------------------------------------------------------------------------------------
  /** \brief The keyword "end" used as an index, stands for the last valid index.
  */
  class TokenIndexLast : public IToken
  {
  public:
    /** \param idx Position of the index containing this token, zero based */
    explicit TokenIndexLast(int idx);
    virtual IToken* Clone() const override;

    void SetIndexCount(int count);
    int GetLast(const IValue &indexed, int base) const;

  private:
    int m_idx;
    int m_count;
  }; 

MUP_NAMESPACE_END

#endif
