/** \file
    \brief Definition of the interface for parser callback objects.

<pre>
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
</pre>
*/
#ifndef MU_IPARSER_CALLBACK_H
#define MU_IPARSER_CALLBACK_H

//--- muParserX framework --------------------------------------------
#include <type_traits>

#include "mpIToken.h"
#include "mpIPackage.h"
#include "mpIValue.h"


MUP_NAMESPACE_START

  /** \brief Interface for callback objects. 
    
    All Parser functions and operators must implement this interface.
  */
  class ICallback : public IToken
  {
  public:
      typedef ParserXBase parent_type;  

      ICallback(ECmdCode a_iCode, 
                const char_type *a_szName, 
                int a_nArgNum = 1,
                int a_nRetNum = 1);
      virtual ~ICallback() override;

      virtual ICallback* AsICallback() override;
      virtual IValue* AsIValue() override;

      /** \brief Evaluate the callback.
          \param stack Pointer into the value stack. Holds the arguments on entry and must hold 
                       the return values on exit. 
          \param argc The number of arguments
          \param nret The number of return values requested by the expression. At least that many 
                      values must be returned, returning up to GetRetc() values is allowed.

        Arguments and return values share the same stack positions. Read all arguments before 
        calling Return for the first time!
      */
      virtual void Eval(ptr_val_type *stack, int argc, int nret) = 0;
      virtual const char_type* GetDesc() const = 0;
      virtual string_type AsciiDump() const override;
        
      int GetArgc() const;
      int GetArgsPresent() const { return (m_nArgc != -1) ? m_nArgc : m_nArgsPresent; }
      int GetRetc() const;

      /** \brief Returns the number of return values requested by the expression. */
      int GetRetsPresent() const { return m_nRetsPresent; }

      void  SetParent(parent_type *a_pParent);
      void  SetNumArgsPresent(int argc);
      void  SetNumRetsPresent(int nret);
      void  BindToCache(ValueCache *pCache);

  protected:
      parent_type* GetParent();
      void  SetArgc(int argc);

      /** \brief Apply a callback written for scalars to each element of its matrix arguments.
          \return false if there is no matrix among the arguments. Nothing was done in this case.

        Eval is called once for each element, scalars are used for all elements. 
        The result replaces the first argument.
      */
      bool EvalElementwise(ptr_val_type *stack, int argc)
      {
        for (int i = 0; i < argc; ++i)
        {
          if (stack[i]->IsMatrix())
          {
            EvalElements(stack, argc);
            return true;
          }
        }

        return false;
      }

      /** \brief Write a return value to the stack. 

        A variable located at this stack position is replaced, it is never written to.
        Matrices with a single element are turned into scalars.
      */
      template<typename T>
      void Return(ptr_val_type *stack, int idx, const T &val)
      {
        ptr_val_type &slot = stack[idx];
        if constexpr (std::is_arithmetic_v<T> && !std::is_same_v<T, bool_type> && !std::is_same_v<T, float_type>)
          Return(stack, idx, static_cast<float_type>(val));
        else if constexpr (std::is_arithmetic_v<T> || std::is_same_v<T, cmplx_type>)
        {
          if (slot->IsVariable())
          {
            IValue *pValue = CreateValue();
            *pValue = val;
            slot.Reset(pValue);
          }
          else
            *slot = val;
        }
        else
        {
          // val may refer to the current content of the slot. The new value must be 
          // complete before the old one is released.
          ptr_val_type buf(CreateValue());
          Assign(*buf, val);
          slot = buf;
        }
      }

  private:
      IValue* CreateValue() const;
      void EvalElements(ptr_val_type *stack, int argc);

      static void Assign(IValue &target, const IValue &val);
      static void Assign(IValue &target, const matrix_type &val);
      static void Assign(IValue &target, const string_type &val);

      parent_type *m_pParent;      ///< Pointer to the parser object using this callback
      int  m_nArgc;                ///< Number of this function can take Arguments.
      int  m_nArgsPresent;         ///< Number of arguments actually submitted
      int  m_nRetc;                ///< Maximum number of return values
      int  m_nRetsPresent;         ///< Number of return values requested by the expression
      ValueCache *m_pCache;        ///< Cache of the parser evaluating this callback (may be null)
  }; // class ICallback

MUP_NAMESPACE_END

#endif

