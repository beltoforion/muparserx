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

/** \file
    \brief Adapter for the just-in-time compiler sljit (https://github.com/zherczeg/sljit).

  This file is not used by muparserx itself. Include it in your own code if you
  want to use sljit and add its source file sljitLir.c to your project:

  \code
    ParserX p;
    p.SetJit(std::make_shared<JitSljit>());
  \endcode
*/

#include <memory>
#include <new>
#include <type_traits>
#include <vector>

#include <sljitLir.h>

#include "IJit.h"

namespace mup
{

static_assert(std::is_same_v<float_type, double>, "sljit does not support long double");

//------------------------------------------------------------------------------
/** \brief Just-in-time compiler based on sljit. */
class JitSljit : public IJit
{
public:
    std::unique_ptr<IJitCompiler> CreateCompiler() const override { return std::make_unique<Compiler>(); }

private:
    class Compiler : public IJitCompiler
    {
    public:
        Compiler()
            : m_pComp(sljit_create_compiler(nullptr), &sljit_free_compiler)
        {
            if (m_pComp == nullptr)
                throw std::bad_alloc();

            // One saved register for the parameter pResult, two scratch registers
            sljit_emit_enter(Get(), 0, SLJIT_ARGS1(32, P), 2 | SLJIT_ENTER_FLOAT(NUM_REGISTERS), 1, 0);
        }

        int GetRegisterCount() const override { return NUM_REGISTERS; }

        void Load(int reg, const float_type *pVal) override
        {
            sljit_emit_fop1(Get(), SLJIT_MOV_F64, SLJIT_FR(reg), 0, SLJIT_MEM0(), (sljit_sw)pVal);
        }

        void Store(int reg, float_type *pVal) override
        {
            sljit_emit_fop1(Get(), SLJIT_MOV_F64, SLJIT_MEM0(), (sljit_sw)pVal, SLJIT_FR(reg), 0);
        }

        void Calc(ERealOp op, int reg, int src) override
        {
            sljit_emit_fop2(Get(), GetOperation(op), SLJIT_FR(reg), 0, SLJIT_FR(reg), 0, SLJIT_FR(src), 0);
        }

        void Calc(ERealOp op, int reg, const float_type *pVal) override
        {
            sljit_emit_fop2(Get(), GetOperation(op), SLJIT_FR(reg), 0, SLJIT_FR(reg), 0, SLJIT_MEM0(), (sljit_sw)pVal);
        }

        void Call(real_fun_type pFun, const float_type *const *pArg) override
        {
            sljit_emit_op1(Get(), SLJIT_MOV_P, SLJIT_R0, 0, SLJIT_IMM, (sljit_sw)pArg);
            sljit_emit_icall(Get(), SLJIT_CALL, SLJIT_ARGS1(F64, P), SLJIT_IMM, SLJIT_FUNC_ADDR(pFun));
        }

        int Jump(ECondition cond) override
        {
            static const float_type zero = 0;
            sljit_jump *pJump = nullptr;
            switch (cond)
            {
            case jcALWAYS: pJump = sljit_emit_jump(Get(), SLJIT_JUMP); break;
            case jcNAN: pJump = sljit_emit_fcmp(Get(), SLJIT_UNORDERED, SLJIT_FR0, 0, SLJIT_FR0, 0); break;
            case jcZERO:
            case jcNOT_ZERO:
                pJump = sljit_emit_fcmp(Get(), cond == jcZERO ? SLJIT_ORDERED_EQUAL : SLJIT_UNORDERED_OR_NOT_EQUAL,
                                        SLJIT_FR0, 0, SLJIT_MEM0(), (sljit_sw)&zero);
                break;
            }

            m_jumps.push_back(pJump);
            return (int)m_jumps.size() - 1;
        }

        void SetJumpTarget(int jump) override { sljit_set_label(m_jumps[jump], sljit_emit_label(Get())); }

        void Return(bool bValid) override
        {
            if (bValid)
                sljit_emit_fop1(Get(), SLJIT_MOV_F64, SLJIT_MEM1(SLJIT_S0), 0, SLJIT_FR0, 0);

            sljit_emit_return(Get(), SLJIT_MOV32, SLJIT_IMM, bValid);
        }

        std::shared_ptr<jit_fun_type> Finish() override
        {
            // Returns a null pointer too if one of the previous operations failed
            void *pCode = sljit_generate_code(Get(), 0, nullptr);
            if (pCode == nullptr)
                return nullptr;

            return {reinterpret_cast<jit_fun_type *>(pCode),
                    [pCode](jit_fun_type *) { sljit_free_code(pCode, nullptr); }};
        }

    private:
        static constexpr int NUM_REGISTERS = SLJIT_NUMBER_OF_SCRATCH_FLOAT_REGISTERS;

        sljit_compiler *Get() const { return m_pComp.get(); }

        static sljit_s32 GetOperation(ERealOp op)
        {
            switch (op)
            {
            case roADD: return SLJIT_ADD_F64;
            case roSUB: return SLJIT_SUB_F64;
            case roMUL: return SLJIT_MUL_F64;
            default: return SLJIT_DIV_F64;
            }
        }

        std::unique_ptr<sljit_compiler, void (*)(sljit_compiler *)> m_pComp;
        std::vector<sljit_jump *> m_jumps;
    };
};

} // namespace mup
