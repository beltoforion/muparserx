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

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdlib>
#include <memory>
#include <utility>
#include <vector>

#include "muparserx/jit/IJit.h"

namespace mup
{

/** \brief A just-in-time compiler that does not generate code, for testing the parser.

    It records the operations and executes them later. Registers are overwritten whenever the
    interface calls them undefined. Not thread safe, only a few functions can exist at a time.
  */
class JitPlayback : public IJit
{
public:
    explicit JitPlayback(int nRegisters = 8, bool bFail = false)
        : m_nRegisters(nRegisters)
        , m_bFail(bFail)
    {}

    const char *GetName() const override { return "playback"; }
    std::unique_ptr<IJit> Clone() const override { return std::make_unique<JitPlayback>(*this); }
    std::unique_ptr<IJitCompiler> CreateCompiler() const override
    {
        return std::make_unique<Compiler>(m_nRegisters, m_bFail);
    }

private:
    static constexpr int MAX_REGISTERS = 32;
    static constexpr int NUM_SLOTS = 16;

    enum ECode
    {
        cdLOAD,
        cdSTORE,
        cdCALC_REG,
        cdCALC_MEM,
        cdCALL,
        cdJUMP,
        cdRETURN
    };

    struct Operation
    {
        ECode eCode;
        int reg = 0;
        int src = 0;
        ERealOp eOp = roNONE;
        IJitCompiler::ECondition eCond = IJitCompiler::jcALWAYS;
        const float_type *pVal = nullptr;
        float_type *pTarget = nullptr;
        real_fun_type pFun = nullptr;
        const float_type *const *pArg = nullptr;
        std::size_t nJumpTarget = 0;
    };

    using program_type = std::vector<Operation>;

    /** \brief The programs of all functions, an empty one is not in use. */
    static std::array<program_type, NUM_SLOTS> &Slots()
    {
        static std::array<program_type, NUM_SLOTS> slots;
        return slots;
    }

    static void Verify(bool bOk)
    {
        if (!bOk)
            std::abort();
    }

    static float_type Calculate(ERealOp eOp, float_type a, float_type b)
    {
        switch (eOp)
        {
        case roADD: return a + b;
        case roSUB: return a - b;
        case roMUL: return a * b;
        case roDIV: return a / b;
        default: std::abort();
        }
    }

    static bool IsTrue(IJitCompiler::ECondition eCond, float_type val)
    {
        switch (eCond)
        {
        case IJitCompiler::jcZERO: return val == 0;
        case IJitCompiler::jcNOT_ZERO: return val != 0;
        case IJitCompiler::jcNAN: return std::isnan(val);
        default: return true;
        }
    }

    // The generated functions have no context, there is one for each slot
    template <int SLOT> static float_type Run(const float_type *const * /*pArg*/)
    {
        const program_type &program = Slots()[SLOT];
        std::array<float_type, MAX_REGISTERS> reg;
        const auto destroy = [&](int first) { std::fill(reg.begin() + first, reg.end(), float_type(-12345)); };
        destroy(0);
        for (std::size_t i = 0;;)
        {
            const Operation &op = program.at(i++);
            switch (op.eCode)
            {
            case cdLOAD: reg[op.reg] = *op.pVal; break;
            case cdSTORE: *op.pTarget = reg[op.reg]; break;
            case cdCALC_REG: reg[op.reg] = Calculate(op.eOp, reg[op.reg], reg[op.src]); break;
            case cdCALC_MEM: reg[op.reg] = Calculate(op.eOp, reg[op.reg], *op.pVal); break;
            case cdCALL:
                reg[0] = op.pFun(op.pArg);
                destroy(1);
                break;
            case cdJUMP:
                if (IsTrue(op.eCond, reg[0]))
                {
                    i = op.nJumpTarget;
                    destroy(0);
                }
                else
                    destroy(1);
                break;
            case cdRETURN: return reg[0];
            }
        }
    }

    template <int... SLOT> static jit_fun_type *GetFunction(int slot, std::integer_sequence<int, SLOT...>)
    {
        static constexpr jit_fun_type *functions[] = {&Run<SLOT>...};
        return functions[slot];
    }

    class Compiler : public IJitCompiler
    {
    public:
        Compiler(int nRegisters, bool bFail)
            : m_nRegisters(nRegisters)
            , m_bFail(bFail)
        {
            Verify(nRegisters >= 2 && nRegisters <= MAX_REGISTERS);
        }

        int GetRegisterCount() const override { return m_nRegisters; }

        void Load(int reg, const float_type *pVal) override { Add(cdLOAD, reg).pVal = pVal; }
        void Store(int reg, float_type *pVal) override { Add(cdSTORE, reg).pTarget = pVal; }

        void Calc(ERealOp eOp, int reg, int src) override
        {
            Verify(src >= 0 && src < m_nRegisters);
            Operation &op = Add(cdCALC_REG, reg);
            op.eOp = eOp;
            op.src = src;
        }

        void Calc(ERealOp eOp, int reg, const float_type *pVal) override
        {
            Operation &op = Add(cdCALC_MEM, reg);
            op.eOp = eOp;
            op.pVal = pVal;
        }

        void Call(real_fun_type pFun, const float_type *const *pArg) override
        {
            Operation &op = Add(cdCALL);
            op.pFun = pFun;
            op.pArg = pArg;
        }

        int Jump(ECondition eCond) override
        {
            Add(cdJUMP).eCond = eCond;
            return (int)m_program.size() - 1;
        }

        void SetJumpTarget(int jump) override
        {
            Verify(m_program.at(jump).eCode == cdJUMP && m_program[jump].nJumpTarget == 0);
            m_program[jump].nJumpTarget = m_program.size();
        }

        void Return() override { Add(cdRETURN); }

        std::shared_ptr<jit_fun_type> Finish() override
        {
            for (const Operation &op : m_program)
                Verify(op.eCode != cdJUMP || op.nJumpTarget != 0);

            for (int slot = 0; slot < NUM_SLOTS && !m_bFail; ++slot)
            {
                if (Slots()[slot].empty())
                {
                    Slots()[slot] = std::move(m_program);
                    return {GetFunction(slot, std::make_integer_sequence<int, NUM_SLOTS>()),
                            [slot](jit_fun_type *) { Slots()[slot].clear(); }};
                }
            }

            return nullptr;
        }

    private:
        Operation &Add(ECode eCode, int reg = 0)
        {
            Verify(reg >= 0 && reg < m_nRegisters);
            m_program.push_back({eCode, reg});
            return m_program.back();
        }

        program_type m_program;
        int m_nRegisters;
        bool m_bFail;
    };

    int m_nRegisters;
    bool m_bFail;
};

/** \brief Counts the functions generated by another just-in-time compiler. Copies share the counters. */
class JitCounter : public IJit
{
public:
    explicit JitCounter(std::shared_ptr<const IJit> pJit)
        : m_pJit(std::move(pJit))
        , m_pCount(std::make_shared<Count>())
    {}

    const char *GetName() const override { return m_pJit->GetName(); }
    std::unique_ptr<IJit> Clone() const override { return std::make_unique<JitCounter>(*this); }
    std::unique_ptr<IBatchProgram> CompileBatch(const RPN &rpn, bool optimize, bool cse) const override
    {
        return m_pJit->CompileBatch(rpn, optimize, cse);
    }

    std::unique_ptr<IJitCompiler> CreateCompiler() const override
    {
        std::unique_ptr<IJitCompiler> pComp = m_pJit->CreateCompiler();
        return pComp ? std::make_unique<Compiler>(std::move(pComp), m_pCount) : nullptr;
    }

    std::unique_ptr<IJitProgram> CompileExpression(const RPN &rpn, bool cse) const override
    {
        auto program = m_pJit->CompileExpression(rpn, cse);
        return program ? std::make_unique<Program>(std::move(program), m_pCount) : nullptr;
    }

    int GetCreated() const { return m_pCount->nCreated; }
    int GetAlive() const { return m_pCount->nAlive; }
    int GetCalls() const { return m_pCount->nCalls; }
    int GetEvaluations() const { return m_pCount->nEvaluations; }

private:
    struct Count
    {
        std::atomic<int> nCreated = 0;
        std::atomic<int> nAlive = 0;
        std::atomic<int> nCalls = 0;
        std::atomic<int> nEvaluations = 0;
    };

    class Program : public IJitProgram
    {
    public:
        Program(std::unique_ptr<IJitProgram> program, std::shared_ptr<Count> count)
            : m_program(std::move(program))
            , m_count(std::move(count))
        {
            ++m_count->nCreated;
            ++m_count->nAlive;
        }
        ~Program() override { --m_count->nAlive; }
        bool IsBool() const override { return m_program->IsBool(); }
        bool Eval(float_type &result) override
        {
            if (!m_program->Eval(result))
                return false;
            ++m_count->nEvaluations;
            return true;
        }

    private:
        std::unique_ptr<IJitProgram> m_program;
        std::shared_ptr<Count> m_count;
    };

    class Compiler : public IJitCompiler
    {
    public:
        Compiler(std::unique_ptr<IJitCompiler> pComp, std::shared_ptr<Count> pCount)
            : m_pComp(std::move(pComp))
            , m_pCount(std::move(pCount))
        {}

        int GetRegisterCount() const override { return m_pComp->GetRegisterCount(); }
        void Load(int reg, const float_type *pVal) override { m_pComp->Load(reg, pVal); }
        void Store(int reg, float_type *pVal) override { m_pComp->Store(reg, pVal); }
        void Calc(ERealOp op, int reg, int src) override { m_pComp->Calc(op, reg, src); }
        void Calc(ERealOp op, int reg, const float_type *pVal) override { m_pComp->Calc(op, reg, pVal); }
        void Call(real_fun_type pFun, const float_type *const *pArg) override
        {
            ++m_pCount->nCalls;
            m_pComp->Call(pFun, pArg);
        }
        int Jump(ECondition cond) override { return m_pComp->Jump(cond); }
        void SetJumpTarget(int jump) override { m_pComp->SetJumpTarget(jump); }
        void Return() override { m_pComp->Return(); }

        std::shared_ptr<jit_fun_type> Finish() override
        {
            std::shared_ptr<jit_fun_type> pFun = m_pComp->Finish();
            if (pFun == nullptr)
                return nullptr;

            m_pCount->nCreated++;
            m_pCount->nAlive++;
            return {pFun.get(), [pFun, pCount = m_pCount](jit_fun_type *) mutable {
                        pFun.reset();
                        pCount->nAlive--;
                    }};
        }

    private:
        std::unique_ptr<IJitCompiler> m_pComp;
        std::shared_ptr<Count> m_pCount;
    };

    std::shared_ptr<const IJit> m_pJit;
    std::shared_ptr<Count> m_pCount;
};

} // namespace mup
