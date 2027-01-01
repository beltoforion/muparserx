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

#include <array>
#include <cmath>
#include <deque>
#include <memory>
#include <utility>
#include <vector>

#include "ICallback.h"
#include "IJit.h"
#include "Types.h"
#include "Value.h"

namespace mup
{

class RPN;

/** \brief Fast evaluation of expressions containing only real numbers and conditions.

    The bytecode is translated into calls of precompiled formulas. There is one for each
    combination of + - * / with up to four operands: a^2+b^2 is a single call.

    Expressions using anything else (matrices, strings, complex numbers, functions without
    a real form) are evaluated by the general parser engine. This is also the case if
    a variable is not a real number at the time of the evaluation or if the result of a
    function is not a real number, i.e. sqrt(-1).

    A just-in-time compiler can translate the expression into machine code, which is used
    instead of the precompiled formulas then.
  */
class RealProgram
{
public:
    static constexpr int MAX_OPERANDS = 4; ///< Maximum number of operands of a precompiled formula

    bool Compile(const RPN &rpn, const IJit *pJit);
    void Reset();

    /** \brief Returns true if the expression can be evaluated by this class. */
    bool IsValid() const { return !m_program.empty(); }

    /** \brief Returns true if the result is a boolean value. */
    bool IsBool() const { return m_bBool; }

    /** \brief Evaluate the expression.
          \return false if the general parser engine must be used. There are no side effects in this case.
      */
    bool Eval(float_type &result)
    {
        for (const char *pType : m_types)
        {
            if (*pType != 'i' && *pType != 'f')
                return false;
        }

        float_type val = 0;
        const Instruction *const pEnd = m_program.data() + m_program.size();
        for (const Instruction *p = m_program.data(); p < pEnd; ++p)
        {
            val = p->pFun(p->pArg);
            *p->pResult = val;
            if (p->nAction != 0)
            {
                if ((p->nAction & acCHECK) && std::isnan(val) && IsInvalid())
                    return false;

                if (p->nAction & (val != 0 ? acJUMP_TRUE : acJUMP_FALSE))
                    p += p->nOffset;
            }
        }

        if (m_pTarget != nullptr)
        {
            if (m_bBool)
                *m_pTarget = (val != 0);
            else
                *m_pTarget = val;
        }
        else if (m_pRealTarget != nullptr)
            *m_pRealTarget = val;

        result = val;
        return true;
    }

private:
    struct JitGenerator;

    /** \brief Returns true if a result is Nan because a function returned Nan. */
    bool IsInvalid()
    {
        // The machine code calculates more than a single function
        return m_pInvalid == nullptr || std::isnan(std::exchange(*m_pInvalid, 0));
    }

    enum EAction
    {
        acCHECK = 1,     ///< The general parser engine must be used if the result is not a number
        acJUMP_TRUE = 2, ///< Skip nOffset instructions if the result is not zero
        acJUMP_FALSE = 4 ///< Skip nOffset instructions if the result is zero
    };

    struct Instruction
    {
        real_fun_type pFun;
        const float_type *pArg[MAX_OPERANDS];
        float_type *pResult;
        int nAction;
        int nOffset;
    };

    /** \brief A node of the expression tree. */
    struct Node
    {
        ERealOp eOp;
        bool bBool;                       ///< The result is a boolean value
        bool bCheckNan = false;           ///< The general parser engine must be used if the result is not a number
        bool bSeparate = false;           ///< Must not become a part of the formula using this node
        int nOperands = 1;                ///< Number of operands of the formula calculating this node
        int nCost = 1;                    ///< Effort for calculating this node and everything below
        int nDepth = 1;                   ///< Height of the tree below this node
        int nArgs = 0;                    ///< Number of child nodes
        int arg[MAX_OPERANDS] = {};       ///< Indices of the child nodes
        real_fun_type pFun = nullptr;     ///< The function if there is no precompiled formula
        const float_type *pVal = nullptr; ///< Location of a constant or variable
        Value *pVar = nullptr;            ///< The variable if it is bound to a Value
        float_type *pReal = nullptr;      ///< The variable if it is bound to a double
    };

    struct Term
    {
        float_type factor;
        int node;
    };

    /** \brief A sum of any length: factor*term + factor*term + ... + constant */
    struct Sum
    {
        std::vector<Term> terms;
        float_type constant = 0;
    };

    /** \brief A product of any length: factor*a*b*... / (divisor*c*d*...) */
    struct Product
    {
        std::vector<int> factors;
        std::vector<int> divisors;
        float_type factor = 1;
        float_type divisor = 1;
    };

    static constexpr int MAX_DEPTH = 500; ///< Limits the recursion, deeper trees use the general engine

    int BuildTree(const RPN &rpn);
    int AddNode(const Node &node);
    void UpdateCost(int n);
    int AddConst(float_type val, bool bBool = false);
    int AddFunction(const RealForm &form, bool bBool, const int *pArg, int nArgs);
    int AddArithmetic(ERealOp eOp, int a, int b);
    int AddCallback(const RealForm &form, const int *pArg, int nArgs);
    bool IsConst(int n) const;
    bool IsSame(int a, int b) const;

    int Simplify(int n);
    int SimplifySum(int n);
    int SimplifyProduct(int n);
    void CollectSum(int n, float_type factor, Sum &sum);
    void CollectProduct(int n, bool bDivide, Product &product);
    void AddTerm(Sum &sum, float_type factor, int n) const;
    void SplitIntoFormulas(int n);

    const float_type *Emit(int n, float_type *pResult = nullptr);
    int EmitFormula(int n, const float_type **pArg, int &nArgs);
    void AddInstruction(real_fun_type pFun, const float_type *const *pArg, int nArgs, float_type *pResult, int nAction);
    int AddJump(const float_type *pCondition, int nAction);
    void SetJumpTarget(int nInstruction);

    void CompileJit(int root, const IJit &jit);

    std::vector<Node> m_nodes;
    std::vector<Instruction> m_program;
    std::vector<const char *> m_types;   ///< The types of the variables
    std::deque<float_type> m_values;     ///< Constants and intermediate results
    Value *m_pTarget = nullptr;          ///< Target of an assignment
    float_type *m_pRealTarget = nullptr; ///< Target of an assignment if it is bound to a double
    int m_nLabel = 0;                    ///< Last instruction used as the target of a jump
    bool m_bBool = false;

    /// Machine code, m_program is a single call of it. A null pointer if there is none
    std::shared_ptr<jit_fun_type> m_pCode;

    /// Set to Nan by the machine code if a function returned Nan. A null pointer if there is no such function
    float_type *m_pInvalid = nullptr;

    /// Arguments of the functions called by the machine code
    std::deque<std::array<const float_type *, MAX_OPERANDS>> m_jitArgs;
};

} // namespace mup
