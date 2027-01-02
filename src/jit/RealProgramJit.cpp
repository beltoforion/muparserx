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

#include "muparserx/RealProgram.h"

#include <limits>
#include <map>
#include <utility>

namespace mup
{

/** \brief Translates the expression tree into the operations of a just-in-time compiler. */
struct RealProgram::JitGenerator
{
    using location_type = std::map<int, const float_type *>;

    RealProgram &m_prog;
    IJitCompiler &m_comp;
    std::vector<int> m_invalid; ///< Jumps to be taken if the result of a function is not a number
    bool m_bValid = true;       ///< False if there are not enough registers

    bool IsArithmetic(int n) const { return m_prog.m_nodes[n].eOp <= roDIV; }

    //---------------------------------------------------------------------------
    float_type *NewValue()
    {
        m_prog.m_values.push_back(0);
        return &m_prog.m_values.back();
    }

    //---------------------------------------------------------------------------
    /** \brief Returns the location of a node, calculates it if necessary. */
    const float_type *ToMemory(int n)
    {
        if (m_prog.m_nodes[n].eOp == roVALUE)
            return m_prog.m_nodes[n].pVal;

        float_type *pResult = NewValue();
        ToMemory(n, pResult);
        return pResult;
    }

    //---------------------------------------------------------------------------
    void ToMemory(int n, float_type *pResult)
    {
        const Node node = m_prog.m_nodes[n];
        switch (node.eOp)
        {
        case roIF:
        {
            ToRegister(node.arg[0]);
            const int jumpElse = m_comp.Jump(IJitCompiler::jcZERO);
            ToMemory(node.arg[1], pResult);
            const int jumpEnd = m_comp.Jump(IJitCompiler::jcALWAYS);
            m_comp.SetJumpTarget(jumpElse);
            ToMemory(node.arg[2], pResult);
            m_comp.SetJumpTarget(jumpEnd);
            break;
        }

        case roAND:
        case roOR:
        {
            ToRegister(node.arg[0]);
            m_comp.Store(0, pResult);
            const int jump = m_comp.Jump(node.eOp == roAND ? IJitCompiler::jcZERO : IJitCompiler::jcNOT_ZERO);
            ToMemory(node.arg[1], pResult);
            m_comp.SetJumpTarget(jump);
            break;
        }

        default: ToRegister(n); m_comp.Store(0, pResult);
        }
    }

    //---------------------------------------------------------------------------
    /** \brief Calculate a node, the result is stored in register 0. All other registers are lost. */
    void ToRegister(int n)
    {
        const Node node = m_prog.m_nodes[n];
        switch (node.eOp)
        {
        case roADD:
        case roSUB:
        case roMUL:
        case roDIV:
        {
            std::map<int, int> uses;
            location_type locations;
            CountUses(n, uses);
            PrepareFormula(n, n, uses, locations);
            CalculateFormula(n, 0, locations);
            break;
        }

        case roFUNCTION:
        {
            std::array<const float_type *, MAX_OPERANDS> args = {};
            for (int i = 0; i < node.nArgs; ++i)
                args[i] = ToMemory(node.arg[i]);

            m_prog.m_jitArgs.push_back(args);
            m_comp.Call(node.pFun, m_prog.m_jitArgs.back().data());
            if (node.bCheckNan)
                m_invalid.push_back(m_comp.Jump(IJitCompiler::jcNAN));
            break;
        }

        default: m_comp.Load(0, ToMemory(n));
        }
    }

    //---------------------------------------------------------------------------
    /** \brief Count how often the nodes of a formula are used, x^3 is (x*x)*x. */
    void CountUses(int n, std::map<int, int> &uses) const
    {
        if (++uses[n] > 1 || !IsArithmetic(n))
            return;

        const Node &node = m_prog.m_nodes[n];
        CountUses(node.arg[0], uses);
        if (node.arg[0] != node.arg[1])
            CountUses(node.arg[1], uses);
    }

    //---------------------------------------------------------------------------
    /** \brief Calculate everything in advance that can not be done in registers or is needed several times. */
    void PrepareFormula(int n, int root, const std::map<int, int> &uses, location_type &locations)
    {
        if (locations.count(n) != 0)
            return;

        if (!IsArithmetic(n))
        {
            locations[n] = ToMemory(n);
            return;
        }

        for (int i = 0; i < 2; ++i)
            PrepareFormula(m_prog.m_nodes[n].arg[i], root, uses, locations);

        if (n != root && uses.at(n) > 1)
        {
            float_type *pResult = NewValue();
            CalculateFormula(n, 0, locations);
            m_comp.Store(0, pResult);
            locations[n] = pResult;
        }
    }

    //---------------------------------------------------------------------------
    /** \brief Calculate a prepared formula. Registers below reg are not changed. */
    void CalculateFormula(int n, int reg, const location_type &locations)
    {
        if (reg >= m_comp.GetRegisterCount())
        {
            m_bValid = false;
            return;
        }

        const auto it = locations.find(n);
        if (it != locations.end())
        {
            m_comp.Load(reg, it->second);
            return;
        }

        const Node &node = m_prog.m_nodes[n];
        int left = node.arg[0], right = node.arg[1];
        if (left == right)
        {
            CalculateFormula(left, reg, locations);
            m_comp.Calc(node.eOp, reg, reg);
            return;
        }

        // The right side can be used without loading it
        if ((node.eOp == roADD || node.eOp == roMUL) && locations.count(left) != 0 && locations.count(right) == 0)
            std::swap(left, right);

        CalculateFormula(left, reg, locations);
        const auto itRight = locations.find(right);
        if (itRight != locations.end())
            m_comp.Calc(node.eOp, reg, itRight->second);
        else
        {
            CalculateFormula(right, reg + 1, locations);
            if (m_bValid)
                m_comp.Calc(node.eOp, reg, reg + 1);
        }
    }
};

//---------------------------------------------------------------------------
/** \brief Generate the machine code. If this is not possible m_pCode remains a null pointer.

    The code assigns to the variables bound to a double and returns the result of the last statement.
  */
void RealProgram::CompileJit(const std::vector<Statement> &statements, const IJit &jit)
{
    static const float_type nan = std::numeric_limits<float_type>::quiet_NaN();

    const std::unique_ptr<IJitCompiler> pComp = jit.CreateCompiler();
    if (pComp == nullptr)
        return;

    JitGenerator generator{*this, *pComp, {}, true};
    for (const Statement &statement : statements)
    {
        generator.ToRegister(statement.root);
        if (statement.pRealTarget != nullptr)
            pComp->Store(0, statement.pRealTarget);
    }

    if (!generator.m_bValid)
        return;

    pComp->Return();
    if (!generator.m_invalid.empty())
    {
        m_pInvalid = generator.NewValue();
        for (int jump : generator.m_invalid)
            pComp->SetJumpTarget(jump);
        pComp->Load(0, &nan);
        pComp->Store(0, m_pInvalid);
        pComp->Return();
    }

    m_pCode = pComp->Finish();
    if (m_pCode == nullptr)
        m_pInvalid = nullptr;
}

} // namespace mup
