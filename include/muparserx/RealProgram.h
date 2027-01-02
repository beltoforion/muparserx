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
#include <list>
#include <memory>
#include <utility>
#include <vector>

#include "ICallback.h"
#include "jit/IJit.h"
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

    An expression may consist of several statements, each of them may end with an assignment.
    Once a variable was changed the general parser engine can not start again: no function
    in the following statements may need it.

    A just-in-time compiler can translate the expression into machine code, which is used
    instead of the precompiled formulas then. Machine code can not assign to a Value: only
    the last statement may do so.
  */
class RealProgram
{
public:
    static constexpr int MAX_OPERANDS = 4; ///< Maximum number of operands of a precompiled formula

    bool Compile(const RPN &rpn, const IJit *pJit, bool cse = true);
    void Reset();

    /** \brief Returns true if the expression can be evaluated by this class. */
    bool IsValid() const { return HasInstructions() || m_expression; }

    /** \brief Returns true if the result is a boolean value. */
    bool IsBool() const { return m_bBool; }

    /** \brief Returns true if a just-in-time compiler translated the expression. */
    bool UsesJit() const { return m_bJit; }

    /** \brief Returns true if the result of a function may require the general parser engine. */
    bool MayFail() const { return m_bCheck; }

    /** \brief Evaluate the expression.
          \return false if the general parser engine must be used. There are no side effects in this case.
      */
    bool Eval(float_type &result) { return HasInstructions() ? EvalInstructions(result) : EvalExpression(result); }

private:
    friend class Program;

    bool HasInstructions() const { return !m_program.empty(); }

    void DeduplicateTypes();
    bool CheckTypes() const
    {
        // Keep the common case of direct double bindings out of the type-check loop.
        if (m_types.empty()) [[likely]]
            return true;

        for (const char *pType : m_types)
        {
            if (*pType != 'i' && *pType != 'f')
                return false;
        }
        return true;
    }

    bool EvalExpression(float_type &result) { return m_expression && CheckTypes() && m_expression->Eval(result); }

    bool EvalInstructions(float_type &result)
    {
        if (!CheckTypes())
            return false;
        if (m_mode != Mode::simple)
        {
            if (m_mode == Mode::store)
            {
                const auto &op = m_program.front();
                result = *op.pResult = op.Eval();
                return true;
            }
            return EvalWithActions(result);
        }

        result = EvalSimple();
        return true;
    }

    /** \brief Returns true if EvalSimple is sufficient for getting a number. */
    bool IsSimple() const { return HasInstructions() && !m_bBool && m_types.empty() && m_mode == Mode::simple; }

    float_type EvalSimple() const
    {
        // Only intermediate results need a destination. For a single formula this is just one call.
        const Instruction *p = m_program.data();
        const Instruction *last = &m_program.back();
        for (; p != last; ++p)
            *p->pResult = p->Eval();

        return last->Eval();
    }

    struct JitGenerator;

    /// Translates the expression tree for a GPU, each backend defines its own specialization
    template <class Jit> friend struct KernelGenerator;

    bool EvalWithActions(float_type &result);

    /** \brief Returns true if a result is Nan because a function returned Nan. */
    bool IsInvalid()
    {
        // The machine code calculates more than a single function
        return m_pInvalid == nullptr || std::isnan(std::exchange(*m_pInvalid, 0));
    }

    enum EAction
    {
        acCHECK = 1,      ///< The general parser engine must be used if the result is not a number
        acJUMP_TRUE = 2,  ///< Skip nOffset instructions if the result is not zero
        acJUMP_FALSE = 4, ///< Skip nOffset instructions if the result is zero
        acSTORE = 8       ///< Assign the result to the variable of m_stores[nOffset]
    };

    using Arguments = std::array<const float_type *, MAX_OPERANDS>;

    struct Instruction
    {
        real_fun_type pFun;
        Arguments args;
        float_type *pResult;
        int nAction = 0;
        int nOffset = 0;

        float_type Eval() const { return pFun(args.data()); }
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

    /** \brief A statement of the expression. */
    struct Statement
    {
        int root = -1;                     ///< The node calculating the value
        Value *pTarget = nullptr;          ///< Target of an assignment
        float_type *pRealTarget = nullptr; ///< Target of an assignment if it is bound to a double
        bool bCheck = false;               ///< A function may need the general parser engine
    };

    /** \brief An assignment to a variable bound to a Value. */
    struct Store
    {
        Value *pTarget;
        bool bBool; ///< The result is a boolean value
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

    static constexpr int REUSE_WINDOW = 16; ///< Limit the search for equal constants and instructions
    static constexpr int MAX_DEPTH = 500;   ///< Limits recursion during tree optimization and code generation

    enum class TreeStatus
    {
        ready,
        unsupported,
        tooDeep
    };
    TreeStatus BuildTree(const RPN &rpn, std::vector<Statement> &statements);
    bool CompileProducts(const RPN &rpn, const IJit *pJit, bool cse);
    int AddNode(const Node &node);
    void UpdateCost(int n);
    int AddConst(float_type val, bool bBool = false);
    int AddFunction(const RealForm &form, bool bBool, const int *pArg, int nArgs);
    int AddArithmetic(ERealOp eOp, int a, int b);
    int AddCallback(const RealForm &form, const int *pArg, int nArgs);
    bool IsConst(int n) const;
    bool IsSame(int a, int b) const;
    bool HasCheck(int n) const;

    int Simplify(int n);
    int SimplifySum(int n);
    int SimplifyProduct(int n);
    void CollectSum(int n, float_type factor, Sum &sum);
    void CollectProduct(int n, bool bDivide, Product &product);
    void AddTerm(Sum &sum, float_type factor, int n) const;
    bool CompileShortProducts(const std::vector<Statement> &statements);
    void ShareUnaryCalls(std::vector<Statement> &statements);
    void SplitIntoFormulas(int n);

    void EmitStatement(const Statement &statement);
    const float_type *Emit(int n, float_type *pResult = nullptr);
    int EmitFormula(int n, const float_type **pArg, int &nArgs);
    const float_type *AddInstruction(Instruction instr);
    int AddJump(const float_type *pCondition, int nAction);
    void SetJumpTarget(int nInstruction);

    void CompileJit(const std::vector<Statement> &statements, const IJit &jit);

    std::vector<Node> m_nodes;
    std::vector<Instruction> m_program;
    std::vector<const char *> m_types; ///< The types of the variables
    std::deque<float_type> m_values;   ///< Constants and intermediate results
    std::vector<Store> m_stores;       ///< Assignments to variables bound to a Value
    int m_nBlockStart = 0;             ///< First instruction of a statement, after a jump or at its target
    bool m_bPure = true;               ///< All callbacks depend only on their arguments
    bool m_bCse = true;                ///< The caller allows common subexpression elimination
    enum class Mode : unsigned char
    {
        simple, ///< No actions, no store of the final result
        store,  ///< One formula writes directly to a bound number
        actions
    };
    Mode m_mode = Mode::actions;
    bool m_bBool = false;
    bool m_bJit = false;
    bool m_bCheck = false;
    std::unique_ptr<IJitProgram> m_expression; ///< Whole expression, used only when m_program is empty

    /// Machine code of all statements, m_program is a single call of it. A null pointer if there is none
    std::shared_ptr<jit_fun_type> m_pCode;

    /// Set to Nan by the machine code if a function returned Nan. A null pointer if there is no such function
    float_type *m_pInvalid = nullptr;

    /// Arguments of the functions called by the machine code
    std::list<std::array<const float_type *, MAX_OPERANDS>> m_jitArgs;
};

} // namespace mup
