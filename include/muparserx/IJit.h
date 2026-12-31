#pragma once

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

#include <memory>

#include "ICallback.h"
#include "Types.h"

namespace mup
{

/** \brief The generated function.
      \return 0 if the general parser engine must be used, pResult was not changed in this case.
  */
using jit_fun_type = int(float_type *pResult);

/** \brief Generates the code for a single expression.

    The parser describes the calculation step by step using a few simple operations. Registers
    are numbers from 0 to GetRegisterCount()-1. An implementation may rely on this:

      - Call destroys all registers except for register 0, which holds its result.
      - If a jump is not taken register 0 keeps its value, all others are undefined.
      - All registers are undefined where a jump continues.
      - Jumps only go forward and SetJumpTarget is called exactly once for each of them.
      - All pointers remain valid as long as the generated function exists.

    Errors are not reported by the single operations but by Finish.
  */
class IJitCompiler
{
public:
    enum ECondition
    {
        jcALWAYS,   ///< Jump always
        jcZERO,     ///< Jump if register 0 is zero
        jcNOT_ZERO, ///< Jump if register 0 is not zero, this includes Nan
        jcNAN       ///< Jump if register 0 is Nan
    };

    virtual ~IJitCompiler() = default;

    /** \brief Number of available registers, at least 2. */
    virtual int GetRegisterCount() const = 0;

    /** \brief Load a number into a register. */
    virtual void Load(int reg, const float_type *pVal) = 0;

    /** \brief Store the number in a register. */
    virtual void Store(int reg, float_type *pVal) = 0;

    /** \brief reg = reg op src
          \param op Either roADD, roSUB, roMUL or roDIV
      */
    virtual void Calc(ERealOp op, int reg, int src) = 0;

    /** \brief reg = reg op *pVal */
    virtual void Calc(ERealOp op, int reg, const float_type *pVal) = 0;

    /** \brief Call a function, the result is stored in register 0. */
    virtual void Call(real_fun_type pFun, const float_type *const *pArg) = 0;

    /** \brief Jump to a position that is not known yet.
          \return A number identifying the jump
      */
    virtual int Jump(ECondition cond) = 0;

    /** \brief Let a jump continue with the next operation. */
    virtual void SetJumpTarget(int jump) = 0;

    /** \brief Leave the function.
          \param bValid Return register 0 as the result if true, use the general parser engine otherwise
      */
    virtual void Return(bool bValid) = 0;

    /** \brief Create the function, called once after all other operations.
          \return The function or a null pointer if this is not possible for any reason

        The deleter of the pointer releases the code. The function may exist longer than
        the IJitCompiler and the IJit.
      */
    virtual std::shared_ptr<jit_fun_type> Finish() = 0;
};

/** \brief Interface for just-in-time compilers.

    Implement this interface to use the library of your choice and activate it with
    ParserXBase::SetJit. Copies of a parser share the object, CreateCompiler may be
    called from several threads at the same time.
  */
class IJit
{
public:
    virtual ~IJit() = default;

    /** \brief Create an object generating the code for one expression. */
    virtual std::unique_ptr<IJitCompiler> CreateCompiler() const = 0;
};

} // namespace mup
