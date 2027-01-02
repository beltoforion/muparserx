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
#pragma once

//--- muParserX framework --------------------------------------------
#include <random>
#include <type_traits>

#include "IToken.h"
#include "IPackage.h"
#include "IValue.h"

namespace mup
{

/** \brief Meaning of a callback if all arguments are real numbers. The first four have a fixed order. */
enum ERealOp
{
    roADD,        ///< Sum of all arguments
    roSUB,        ///< Difference
    roMUL,        ///< Product
    roDIV,        ///< Quotient
    roNEGATE,     ///< -1*x
    roZERO_MINUS, ///< 0-x, never returns a negative zero
    roPOWER,      ///< Function for the power of two numbers
    roFUNCTION,   ///< Function returning a number
    roREDUCE,     ///< Function of two arguments applied to any number of arguments, i.e. max
    roCOMPARE,    ///< Function returning a boolean value
    roNOT,        ///< Function with boolean argument and result
    roASSIGN,     ///< Assignment to a variable
    roNONE,       ///< Real numbers are not treated separately
    roVALUE,      ///< Internal use: constant or variable
    roIF,         ///< Internal use: a ? b : c
    roAND,        ///< Internal use: a && b
    roOR          ///< Internal use: a || b
};

/** \brief Function for real numbers. The parameter points to the pointers to its arguments. */
using real_fun_type = float_type (*)(const float_type *const *pArg);

// Create a real_fun_type from a function with one argument
#define MUP_REAL_FUNC(FUNC) [](const float_type *const *pArg) -> float_type { return FUNC(*pArg[0]); }

/** \brief Describes how to evaluate a callback if all arguments are real numbers. */
struct RealForm
{
    ERealOp eOp = roNONE;
    real_fun_type pFun = nullptr;
    bool bCheckNan = true; ///< If the result is Nan the expression is evaluated again using Eval
};

/** \brief Interface for callback objects.

    All Parser functions and operators must implement this interface.
  */
class ICallback : public IToken
{
public:
    using parent_type = ParserXBase;

    ICallback(ECmdCode a_iCode, const char *a_szName, int a_nArgNum = 1, int a_nRetNum = 1);
    ~ICallback() override;

    ICallback *AsICallback() override;
    IValue *AsIValue() override;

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
    virtual const char *GetDesc() const = 0;
    std::string AsciiDump() const override;

    int GetArgc() const;
    int GetArgsPresent() const { return (m_nArgc != -1) ? m_nArgc : m_nArgsPresent; }
    int GetRetc() const;

    /** \brief Returns the number of return values requested by the expression. */
    int GetRetsPresent() const { return m_nRetsPresent; }

    const RealForm &GetRealForm() const { return m_realForm; }

    void SetParent(parent_type *a_pParent);
    void SetNumArgsPresent(int argc);
    void SetNumRetsPresent(int nret);
    void BindToCache(ValueCache *pCache);

protected:
    /** \brief The parser, which may no longer exist if a program is evaluated. \sa GetOptions, GetRandomGenerator */
    parent_type *GetParent();
    const ParserOptions &GetOptions() const;
    std::mt19937_64 &GetRandomGenerator() const;
    void SetArgc(int argc);

    /** \brief Allow the fast evaluation of this callback if all arguments are real numbers.

        The function must not have side effects and it must not throw exceptions. If it returns
        Nan the expression is evaluated again using Eval. Set bCheckNan to false if Eval returns
        Nan too, this is faster.
      */
    void SetRealForm(ERealOp eOp, real_fun_type pFun = nullptr, bool bCheckNan = true)
    {
        m_realForm = {eOp, pFun, bCheckNan};
    }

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

    /** \brief Apply a callback written for vectors to each column of a matrix.
          \return false if the only argument is not a matrix with several rows and columns. Nothing was
                  done in this case.

        Eval is called once for each column, its results are the columns of the returned matrices.
        The argument may be empty: Nothing is done for [], an empty column is used for matrices without rows.
      */
    bool EvalColumnwise(ptr_val_type *stack, int argc, int nret)
    {
        if (argc != 1)
            return false;

        const int rows = stack[0]->GetRows(), cols = stack[0]->GetCols();
        if (rows == 1 || cols == 1 || (rows == 0 && cols == 0))
            return false;

        EvalColumns(stack, nret);
        return true;
    }

    /** \brief Write a return value to the stack.

        A variable located at this stack position is replaced, it is never written to.
        Matrices with a single element are turned into scalars.
      */
    template <typename T> void Return(ptr_val_type *stack, int idx, const T &val)
    {
        ptr_val_type &slot = stack[idx];
        if constexpr (std::is_arithmetic_v<T> && !std::is_same_v<T, bool> && !std::is_same_v<T, float_type>)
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
    IValue *CreateValue() const;
    void EvalElements(ptr_val_type *stack, int argc);
    void EvalColumns(ptr_val_type *stack, int nret);

    static void Assign(IValue &target, const IValue &val);
    static void Assign(IValue &target, const matrix_type &val);
    static void Assign(IValue &target, const std::string &val);

    parent_type *m_pParent;              ///< Pointer to the parser object using this callback
    ParserContext *m_pContext = nullptr; ///< Exists as long as the parser or the program owning this callback
    int m_nArgc;                         ///< Number of this function can take Arguments.
    int m_nArgsPresent;                  ///< Number of arguments actually submitted
    int m_nRetc;                         ///< Maximum number of return values
    int m_nRetsPresent;                  ///< Number of return values requested by the expression
    ValueCache *m_pCache;                ///< Cache of the parser evaluating this callback (may be null)
    RealForm m_realForm;
}; // class ICallback

} // namespace mup
