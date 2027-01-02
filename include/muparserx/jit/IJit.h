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

#include "../ICallback.h"
#include "../Types.h"
#include "Batch.h"

namespace mup
{

class RPN;

/** \brief The generated function, can be used as a real_fun_type. The parameter is not used. */
using jit_fun_type = float_type(const float_type *const *pArg);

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

    /** \brief Leave the function, the result is register 0. */
    virtual void Return() = 0;

    /** \brief Create the function, called once after all other operations.
          \return The function or a null pointer if this is not possible for any reason

        The deleter of the pointer releases the code. The function may exist longer than
        the IJitCompiler and the IJit.
      */
    virtual std::shared_ptr<jit_fun_type> Finish() = 0;
};

/** \brief A complete expression compiled for one parser and its current variable bindings. */
class IJitProgram
{
public:
    virtual ~IJitProgram() = default;
    virtual bool IsBool() const { return false; }

    /** \brief Read the current inputs and compute the result.
          \return false to use the interpreter for this call. In this case there must be no side effects.
      */
    virtual bool Eval(float_type &result) = 0;
};

/** \brief Interface for just-in-time compilers.

    Implement this interface to use the library of your choice and pass it to ParserX::Compile.
    The compilation methods may be called from several threads at the same time. All of them are
    optional: what the backend can not do is done by the bytecode.
  */
class IJit
{
public:
    virtual ~IJit() = default;

    /** \brief Name of the backend, returned by Program::GetBackend. Must be valid as long as this object exists. */
    virtual const char *GetName() const = 0;

    /** \brief Every program owns a copy. */
    virtual std::unique_ptr<IJit> Clone() const = 0;

    /** \brief Create an object generating the code for one expression.
          \return A null pointer if this is not possible, i.e. because the processor is not supported
      */
    virtual std::unique_ptr<IJitCompiler> CreateCompiler() const { return nullptr; }

    /** \brief Optionally compile the entire expression after constant folding.

        The parser calls this once when preparing a nontrivial expression. The bytecode
        remains valid until the program is destroyed. Do not modify its tokens or evaluate
        the expression here. A null result selects the normal optimizer and CreateCompiler.
      */
    virtual std::unique_ptr<IJitProgram> CompileExpression(const RPN &, bool /*cse*/) const { return nullptr; }

    /** \brief Optionally compile the expression for many points at once.
          \throw ParserError with ecBACKEND_UNSUPPORTED if the expression can not be translated
          \return A null pointer if this backend calculates the points one by one

        Called by ParserX::Compile. Do not modify the tokens, they are not valid after the call.
      */
    virtual std::unique_ptr<IBatchProgram> CompileBatch(const RPN &, bool /*optimize*/, bool /*cse*/) const
    {
        return nullptr;
    }
};

} // namespace mup
