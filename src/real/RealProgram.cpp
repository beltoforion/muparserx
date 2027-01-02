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
#include "SumOfProducts.h"

#include <algorithm>
#include <unordered_map>
#include <utility>

#include "muparserx/IPrecedence.h"
#include "muparserx/RPN.h"
#include "muparserx/Variable.h"

namespace mup
{

//---------------------------------------------------------------------------
//
//  Precompiled formulas
//
//  A formula with n operands is a tree: an operator, a formula for the left
//  side with k operands and one for the right side with n-k operands. All of
//  them are numbered in this order.
//
//---------------------------------------------------------------------------

/** \brief Number of formulas with n operands. */
static constexpr int GetFormulaCount(int n)
{
    if (n == 1)
        return 1;

    int sum = 0;
    for (int k = 1; k < n; ++k)
        sum += GetFormulaCount(k) * GetFormulaCount(n - k);

    return 4 * sum;
}

//---------------------------------------------------------------------------
struct FormulaParts
{
    int op;
    int leftSize;
    int left;
    int right;
};

//---------------------------------------------------------------------------
static constexpr FormulaParts SplitFormula(int n, int index)
{
    int rest = index / 4;
    int k = 1;
    for (; rest >= GetFormulaCount(k) * GetFormulaCount(n - k); ++k)
        rest -= GetFormulaCount(k) * GetFormulaCount(n - k);

    return {index % 4, k, rest / GetFormulaCount(n - k), rest % GetFormulaCount(n - k)};
}

//---------------------------------------------------------------------------
/** \brief Get the number of a formula, reverses SplitFormula. */
static int JoinFormula(int op, int leftSize, int left, int rightSize, int right)
{
    int sum = left * GetFormulaCount(rightSize) + right;
    for (int k = 1; k < leftSize; ++k)
        sum += GetFormulaCount(k) * GetFormulaCount(leftSize + rightSize - k);

    return op + 4 * sum;
}

//---------------------------------------------------------------------------
/** \brief Calculate formula number INDEX with N operands, starting with operand FIRST. */
template <int N, int INDEX, int FIRST> static inline float_type Calculate(const float_type *const *pArg)
{
    if constexpr (N == 1)
        return *pArg[FIRST];
    else
    {
        constexpr FormulaParts parts = SplitFormula(N, INDEX);
        const float_type a = Calculate<parts.leftSize, parts.left, FIRST>(pArg);
        const float_type b = Calculate<N - parts.leftSize, parts.right, FIRST + parts.leftSize>(pArg);
        if constexpr (parts.op == roADD)
            return a + b;
        else if constexpr (parts.op == roSUB)
            return a - b;
        else if constexpr (parts.op == roMUL)
            return a * b;
        else
            return a / b;
    }
}

//---------------------------------------------------------------------------
template <int N, int... INDEX> static real_fun_type GetFormula(int index, std::integer_sequence<int, INDEX...>)
{
    static constexpr real_fun_type formulas[] = {&Calculate<N, INDEX, 0>...};
    return formulas[index];
}

//---------------------------------------------------------------------------
template <int N = RealProgram::MAX_OPERANDS> static real_fun_type GetFormula(int n, int index)
{
    if constexpr (N > 1)
    {
        if (n < N)
            return GetFormula<N - 1>(n, index);
    }

    return GetFormula<N>(index, std::make_integer_sequence<int, GetFormulaCount(N)>());
}

//---------------------------------------------------------------------------
//
//  The expression tree
//
//---------------------------------------------------------------------------

int RealProgram::AddNode(const Node &node)
{
    const int n = (int)m_nodes.size();
    m_nodes.push_back(node);
    UpdateCost(n);

    return n;
}

//---------------------------------------------------------------------------
/** \brief Calculate the effort for a node, a division is more expensive than the other operators. */
void RealProgram::UpdateCost(int n)
{
    Node &node = m_nodes[n];
    node.nCost = (node.eOp == roDIV) ? 2 : 1;
    node.nDepth = 1;
    for (int i = 0; i < node.nArgs; ++i)
    {
        node.nCost += m_nodes[node.arg[i]].nCost;
        node.nDepth = std::max(node.nDepth, m_nodes[node.arg[i]].nDepth + 1);
    }
}

//---------------------------------------------------------------------------
static bool SameConstant(float_type a, float_type b) { return a == b && std::signbit(a) == std::signbit(b); }

//---------------------------------------------------------------------------
int RealProgram::AddConst(float_type val, bool bBool)
{
    // During tree construction m_values contains only constants. Share their addresses so
    // equal operands can be recognized by pointer comparison, keeping the two zeros distinct.
    Node node{roVALUE, bBool};
    const auto end = m_values.rbegin() + std::min<std::size_t>(m_values.size(), REUSE_WINDOW);
    const auto it = std::find_if(m_values.rbegin(), end, [val](float_type x) { return SameConstant(x, val); });
    node.pVal = it == end ? &m_values.emplace_back(val) : &*it;
    return AddNode(node);
}

//---------------------------------------------------------------------------
bool RealProgram::IsConst(int n) const { return !m_nodes[n].pVar && !m_nodes[n].pReal && m_nodes[n].eOp == roVALUE; }

//---------------------------------------------------------------------------
int RealProgram::AddFunction(const RealForm &form, bool bBool, const int *pArg, int nArgs)
{
    Node node{roFUNCTION, bBool};
    node.pFun = form.pFun;
    node.bCheckNan = form.bCheckNan && !bBool;
    node.nArgs = nArgs;
    std::copy(pArg, pArg + nArgs, node.arg);
    return AddNode(node);
}

//---------------------------------------------------------------------------
int RealProgram::AddArithmetic(ERealOp eOp, int a, int b)
{
    Node node{eOp, false};
    node.nArgs = 2;
    node.arg[0] = a;
    node.arg[1] = b;
    return AddNode(node);
}

//---------------------------------------------------------------------------
/** \brief Add the node for a function or operator.
      \return Index of the node or -1 if there is no equivalent for real numbers
  */
int RealProgram::AddCallback(const RealForm &form, const int *pArg, int nArgs)
{
    const bool bBoolArgs = form.eOp == roNOT;
    if (form.eOp == roNONE || nArgs < 1 ||
        std::any_of(pArg, pArg + nArgs, [&](int n) { return m_nodes[n].bBool != bBoolArgs; }))
        return -1;

    int res = pArg[0];
    switch (form.eOp)
    {
    case roADD:
    case roSUB:
    case roMUL:
    case roDIV:
        for (int i = 1; i < nArgs; ++i)
            res = AddArithmetic(form.eOp, res, pArg[i]);
        return res;

    case roREDUCE:
        for (int i = 1; i < nArgs; ++i)
        {
            const int args[] = {res, pArg[i]};
            res = AddFunction(form, false, args, 2);
        }
        return res;

    case roNEGATE: return AddArithmetic(roMUL, AddConst(-1), res);
    case roZERO_MINUS: return AddArithmetic(roSUB, AddConst(0), res);

    case roPOWER:
        // Small integer powers are products
        for (int n = 2; n <= MAX_OPERANDS; ++n)
        {
            if (IsConst(pArg[1]) && *m_nodes[pArg[1]].pVal == n)
            {
                for (int i = 1; i < n; ++i)
                    res = AddArithmetic(roMUL, res, pArg[0]);
                return res;
            }
        }
        return AddFunction(form, false, pArg, nArgs);

    case roFUNCTION:
    case roCOMPARE:
    case roNOT: return (nArgs <= MAX_OPERANDS) ? AddFunction(form, form.eOp != roFUNCTION, pArg, nArgs) : -1;

    default: return -1;
    }
}

//---------------------------------------------------------------------------
/** \brief Create each statement tree, distinguishing excessive depth from unsupported operations. */
RealProgram::TreeStatus RealProgram::BuildTree(const RPN &rpn, std::vector<Statement> &statements)
{
    struct Pending
    {
        int node;
        std::size_t stackSize;
    };

    std::vector<int> stack;
    std::vector<Pending> pending;        // Conditions and first alternatives of ?:, first operands of && and ||
    std::vector<const Value *> boolVars; // Variables currently holding a boolean value assigned by a statement
    Statement statement;
    const token_vec_type &tokens = rpn.GetData();

    // Move the topmost node to the pending ones
    const auto suspend = [&]() {
        if (stack.empty())
            return false;

        pending.push_back({stack.back(), stack.size() - 1});
        stack.pop_back();
        return true;
    };

    // Make sure there is exactly one new node on the stack
    const auto isComplete = [&]() { return !pending.empty() && stack.size() == pending.back().stackSize + 1; };

    // The end of a statement
    const auto finish = [&]() {
        if (stack.size() != 1 || !pending.empty())
            return false;

        statement.root = stack[0];
        statements.push_back(statement);
        statement = {};
        stack.clear();
        return true;
    };

    for (std::size_t i = 0; i < tokens.size(); ++i)
    {
        IToken *pTok = tokens[i].Get();
        switch (pTok->GetCode())
        {
        case cmVAL:
        {
            IValue *pVal = pTok->AsIValue();
            if (!pVal->IsVariable())
            {
                const char type = pVal->GetType();
                if (type != 'i' && type != 'f' && type != 'b')
                    return TreeStatus::unsupported;

                stack.push_back(AddConst(pVal->GetFloat(), type == 'b'));
                break;
            }

            const Variable *pVariable = dynamic_cast<Variable *>(pVal);
            if (pVariable == nullptr)
                return TreeStatus::unsupported;

            Node node{roVALUE, false};
            node.pReal = pVariable->GetRealPtr();
            node.pVal = node.pReal;
            if (node.pReal == nullptr)
            {
                node.pVar = pVariable->GetPtr()->AsValue();
                if (node.pVar == nullptr)
                    return TreeStatus::unsupported;
                node.pVal = node.pVar->GetRealPtr();

                // The types are checked only once, a previous statement must not turn a number into a boolean value
                if (!pTok->IsFlagSet(IToken::flTARGET) &&
                    std::find(boolVars.begin(), boolVars.end(), node.pVar) != boolVars.end())
                    return TreeStatus::unsupported;
            }
            stack.push_back(AddNode(node));
            break;
        }

        case cmNEWLINE:
            if ((!stack.empty() || !pending.empty()) && !finish())
                return TreeStatus::unsupported;
            break;

        case cmFUNC:
        case cmOPRT_BIN:
        case cmOPRT_INFIX:
        case cmOPRT_POSTFIX:
        {
            ICallback *pFun = pTok->AsICallback();
            const int nArgs = pFun->GetArgsPresent();
            if (pFun->GetRetsPresent() != 1 || nArgs < 1 || nArgs > (int)stack.size())
                return TreeStatus::unsupported;

            // An assignment must be the last operation of its statement
            if (pFun->GetRealForm().eOp == roASSIGN)
            {
                statement.pTarget = m_nodes[stack[0]].pVar;
                statement.pRealTarget = m_nodes[stack[0]].pReal;
                const bool bLast = i + 1 == tokens.size() || tokens[i + 1]->GetCode() == cmNEWLINE;
                const bool bBool = m_nodes[stack.back()].bBool;
                if (!bLast || stack.size() != 2 || !pending.empty() || (!statement.pTarget && !statement.pRealTarget))
                    return TreeStatus::unsupported;

                // A double can not store a boolean value
                if (statement.pRealTarget && bBool)
                    return TreeStatus::unsupported;

                std::erase(boolVars, statement.pTarget);
                if (statement.pTarget && bBool)
                    boolVars.push_back(statement.pTarget);

                stack.erase(stack.begin());
                break;
            }

            if (!pFun->IsFlagSet(IToken::flPURE))
                m_bPure = false;

            const int node = AddCallback(pFun->GetRealForm(), &stack[stack.size() - nArgs], nArgs);
            if (node < 0)
                return TreeStatus::unsupported;

            stack.resize(stack.size() - nArgs);
            stack.push_back(node);
            break;
        }

        case cmIF:
        case cmSHORTCUT_BEGIN:
            if (stack.empty() || !m_nodes[stack.back()].bBool)
                return TreeStatus::unsupported;
            suspend();
            break;

        case cmELSE:
            if (!isComplete())
                return TreeStatus::unsupported;
            suspend();
            break;

        case cmENDIF:
        {
            if (!isComplete() || pending.size() < 2)
                return TreeStatus::unsupported;

            Node node{roIF, m_nodes[stack.back()].bBool};
            node.nArgs = 3;
            node.arg[2] = stack.back();
            node.arg[1] = pending.back().node;
            pending.pop_back();
            node.arg[0] = pending.back().node;
            pending.pop_back();
            if (m_nodes[node.arg[1]].bBool != node.bBool)
                return TreeStatus::unsupported;

            stack.back() = AddNode(node);
            break;
        }

        case cmSHORTCUT_END:
        {
            if (!isComplete() || !m_nodes[stack.back()].bBool)
                return TreeStatus::unsupported;

            Node node{pTok->AsIPrecedence()->GetPri() == prLOGIC_OR ? roOR : roAND, true};
            node.nArgs = 2;
            node.arg[1] = stack.back();
            node.arg[0] = pending.back().node;
            pending.pop_back();
            stack.back() = AddNode(node);
            break;
        }

        default: return TreeStatus::unsupported;
        }

        // A parent cannot reduce the depth of a subtree. Stop before building
        // millions of unused nodes for a flat chain of sums or products.
        if (!stack.empty() && m_nodes[stack.back()].nDepth > MAX_DEPTH)
            return TreeStatus::tooDeep;
    }

    return finish() ? TreeStatus::ready : TreeStatus::unsupported;
}

//---------------------------------------------------------------------------
//
//  Simplification
//
//  Sums and products are simplified as a whole, no matter how many operators
//  they consist of. The expression is only rearranged if this reduces the effort.
//
//---------------------------------------------------------------------------

/** \brief Returns true if both nodes calculate the same value. */
bool RealProgram::IsSame(int a, int b) const
{
    if (a == b)
        return true;

    const Node &x = m_nodes[a], &y = m_nodes[b];
    if (x.eOp != y.eOp || x.nArgs != y.nArgs || x.pFun != y.pFun || x.pVar != y.pVar || x.pReal != y.pReal)
        return false;

    if (IsConst(a))
        return x.bBool == y.bBool && SameConstant(*x.pVal, *y.pVal);

    if (x.eOp == roFUNCTION && !m_bPure)
        return false;

    for (int i = 0; i < x.nArgs; ++i)
    {
        if (!IsSame(x.arg[i], y.arg[i]))
            return false;
    }

    return true;
}

//---------------------------------------------------------------------------
/** \brief Returns true if a function of this node or below may need the general parser engine. */
bool RealProgram::HasCheck(int n) const
{
    const Node &node = m_nodes[n];
    if (node.bCheckNan)
        return true;

    for (int i = 0; i < node.nArgs; ++i)
    {
        if ((i == 0 || node.arg[i] != node.arg[i - 1]) && HasCheck(node.arg[i]))
            return true;
    }

    return false;
}

//---------------------------------------------------------------------------
/** \brief Add factor*n to a sum. */
void RealProgram::AddTerm(Sum &sum, float_type factor, int n) const
{
    const Node &node = m_nodes[n];
    if (IsConst(n))
    {
        sum.constant += factor * *node.pVal;
        return;
    }

    if (node.eOp == roMUL && (IsConst(node.arg[0]) || IsConst(node.arg[1])))
    {
        const int iConst = IsConst(node.arg[0]) ? 0 : 1;
        AddTerm(sum, factor * *m_nodes[node.arg[iConst]].pVal, node.arg[1 - iConst]);
        return;
    }

    // 2*(x+3) is 2*x+6
    if ((node.eOp == roADD || node.eOp == roSUB) && (IsConst(node.arg[0]) || IsConst(node.arg[1])))
    {
        AddTerm(sum, factor, node.arg[0]);
        AddTerm(sum, node.eOp == roSUB ? -factor : factor, node.arg[1]);
        return;
    }

    // IsSame excludes impure function calls but still allows equal variable terms.
    if (m_bCse)
    {
        for (Term &term : sum.terms)
        {
            // Terms must not vanish, inf-inf is not zero
            if (term.factor + factor != 0 && IsSame(term.node, n))
            {
                term.factor += factor;
                return;
            }
        }
    }

    sum.terms.push_back({factor, n});
}

//---------------------------------------------------------------------------
/** \brief Collect the terms of a sum and simplify each of them. */
void RealProgram::CollectSum(int n, float_type factor, Sum &sum)
{
    for (int i = 0; i < 2; ++i)
    {
        const float_type f = (i == 1 && m_nodes[n].eOp == roSUB) ? -factor : factor;
        const int arg = m_nodes[n].arg[i];
        if (m_nodes[arg].eOp == roADD || m_nodes[arg].eOp == roSUB)
            CollectSum(arg, f, sum);
        else
        {
            const int simplified = Simplify(arg);
            m_nodes[n].arg[i] = simplified;
            AddTerm(sum, f, simplified);
        }
    }

    UpdateCost(n);
}

//---------------------------------------------------------------------------
int RealProgram::SimplifySum(int n)
{
    Sum sum;
    CollectSum(n, 1, sum);

    if (!std::isfinite(sum.constant) ||
        !std::all_of(sum.terms.begin(), sum.terms.end(), [](const Term &term) { return std::isnormal(term.factor); }))
        return n;

    const auto itFirst =
        std::find_if(sum.terms.begin(), sum.terms.end(), [](const Term &term) { return term.factor > 0; });
    const bool bHasFirst = itFirst != sum.terms.end();

    // Start with a positive term. If there is none subtract all of them from the constant.
    const auto product = [&](float_type factor, int node) {
        return factor == 1 ? node : AddArithmetic(roMUL, AddConst(factor), node);
    };

    int res = bHasFirst ? product(itFirst->factor, itFirst->node) : AddConst(sum.constant);
    for (auto it = sum.terms.begin(); it != sum.terms.end(); ++it)
    {
        if (it != itFirst)
            res = AddArithmetic(it->factor > 0 ? roADD : roSUB, res, product(std::abs(it->factor), it->node));
    }

    if (bHasFirst && sum.constant != 0)
        res = AddArithmetic(sum.constant > 0 ? roADD : roSUB, res, AddConst(std::abs(sum.constant)));

    return m_nodes[res].nDepth <= MAX_DEPTH && m_nodes[res].nCost < m_nodes[n].nCost ? res : n;
}

//---------------------------------------------------------------------------
/** \brief Collect the factors of a product and simplify each of them. */
void RealProgram::CollectProduct(int n, bool bDivide, Product &product)
{
    for (int i = 0; i < 2; ++i)
    {
        const bool bDiv = (i == 1 && m_nodes[n].eOp == roDIV) ? !bDivide : bDivide;
        const int arg = m_nodes[n].arg[i];
        if (m_nodes[arg].eOp == roMUL || m_nodes[arg].eOp == roDIV)
        {
            CollectProduct(arg, bDiv, product);
            continue;
        }

        const int simplified = Simplify(arg);
        m_nodes[n].arg[i] = simplified;
        if (IsConst(simplified))
            (bDiv ? product.divisor : product.factor) *= *m_nodes[simplified].pVal;
        else
            (bDiv ? product.divisors : product.factors).push_back(simplified);
    }

    UpdateCost(n);
}

//---------------------------------------------------------------------------
int RealProgram::SimplifyProduct(int n)
{
    Product product;
    CollectProduct(n, false, product);
    if (!std::isnormal(product.factor) || !std::isnormal(product.divisor))
        return n;

    // Get rid of the division if there is no rounding error: x/4 is 0.25*x but x/10 is not 0.1*x
    const float_type quotient = product.factor / product.divisor;
    if (std::isnormal(quotient) && std::fma(quotient, product.divisor, -product.factor) == 0)
    {
        product.factor = quotient;
        product.divisor = 1;
    }

    int res = -1;
    if (product.factor != 1 || product.factors.empty())
        res = AddConst(product.factor);

    for (int node : product.factors)
        res = (res < 0) ? node : AddArithmetic(roMUL, res, node);

    for (int node : product.divisors)
        res = AddArithmetic(roDIV, res, node);

    if (product.divisor != 1)
        res = AddArithmetic(roDIV, res, AddConst(product.divisor));

    return m_nodes[res].nDepth <= MAX_DEPTH && m_nodes[res].nCost < m_nodes[n].nCost ? res : n;
}

//---------------------------------------------------------------------------
/** \brief Simplify a node and everything below.
      \return Index of the node to be used instead
  */
int RealProgram::Simplify(int n)
{
    switch (m_nodes[n].eOp)
    {
    case roADD:
    case roSUB: return SimplifySum(n);
    case roMUL:
    case roDIV: return SimplifyProduct(n);
    default:
        for (int i = 0; i < m_nodes[n].nArgs; ++i)
        {
            const int simplified = Simplify(m_nodes[n].arg[i]);
            m_nodes[n].arg[i] = simplified;
        }
        UpdateCost(n);
        return n;
    }
}

//---------------------------------------------------------------------------
//
//  Creating the instructions
//
//---------------------------------------------------------------------------

/** \brief Share pure calls across distant terms without changing the order of arithmetic.

    After simplification, compute repeated calls such as sin(x) once into a temporary.
    Stop at branches and nested calls. Every extracted call must be unconditional.
  */
void RealProgram::ShareUnaryCalls(std::vector<Statement> &statements)
{
    const int root = statements.front().root;
    if (!m_bCse || !m_bPure || statements.size() != 1 || statements.front().bCheck ||
        m_nodes[root].nCost <= REUSE_WINDOW)
        return;

    std::unordered_map<real_fun_type, std::unordered_map<const float_type *, int>> first;
    std::vector<Statement> calls;
    const auto visit = [&](auto &self, int n) -> void {
        const Node node = m_nodes[n];
        if (node.eOp <= roDIV)
        {
            self(self, node.arg[0]);
            if (node.arg[0] != node.arg[1])
                self(self, node.arg[1]);
            return;
        }
        if (node.eOp != roFUNCTION || node.nArgs != 1 || m_nodes[node.arg[0]].eOp != roVALUE)
            return;

        const auto [it, inserted] = first[node.pFun].emplace(m_nodes[node.arg[0]].pVal, n);
        const int previous = it->second;
        if (inserted || previous == n)
            return;

        if (m_nodes[previous].eOp == roFUNCTION)
        {
            float_type *slot = &m_values.emplace_back(0);
            calls.push_back({AddNode(node), nullptr, slot});
            Node value{roVALUE, false};
            value.pVal = value.pReal = slot;
            m_nodes[previous] = value;
        }
        m_nodes[n] = m_nodes[previous];
    };
    visit(visit, root);
    statements.insert(statements.begin(), calls.begin(), calls.end());
}

//---------------------------------------------------------------------------
/** \brief Evaluate a sum of short products without an indirect call for each term.

    Only used after simplification and sharing unary calls. Keep the order of the
    sum, the factors and any leading coefficient added by SimplifySum.
  */
bool RealProgram::CompileShortProducts(const std::vector<Statement> &statements)
{
    struct Products final : IJitProgram
    {
        std::vector<Instruction> calls;
        std::vector<Arguments> terms;

        bool Eval(float_type &result) override
        {
            for (const auto &call : calls)
                *call.pResult = call.Eval();

            const auto product = [](const Arguments &a) { return *a[3] * (*a[0] * *a[1] * *a[2]); };
            float_type sum = product(terms.front());
            for (std::size_t i = 1; i < terms.size(); ++i)
                sum += product(terms[i]);
            result = sum;
            return true;
        }
    };

    int root = statements.back().root;
    if (m_nodes[root].eOp != roADD || m_nodes[root].nDepth <= REUSE_WINDOW)
        return false;

    auto products = std::make_unique<Products>();
    std::vector<const char *> types;
    static constexpr float_type one = 1;
    for (;;)
    {
        const Node &sum = m_nodes[root];
        int n = sum.eOp == roADD ? sum.arg[1] : root;
        Arguments term{&one, &one, &one, &one};
        if (m_nodes[n].eOp == roMUL && IsConst(m_nodes[n].arg[0]))
        {
            term[3] = m_nodes[m_nodes[n].arg[0]].pVal;
            n = m_nodes[n].arg[1];
        }

        // Accept at most three left-associated factors. Other shapes keep the normal evaluator.
        int slot = 2;
        for (;;)
        {
            const Node &node = m_nodes[n];
            const Node &factor = node.eOp == roMUL ? m_nodes[node.arg[1]] : node;
            if (factor.eOp != roVALUE || slot < 0)
                return false;
            term[slot--] = factor.pVal;
            if (factor.pVar)
                types.push_back(factor.pVar->GetTypePtr());
            if (node.eOp != roMUL)
                break;
            n = node.arg[0];
        }
        products->terms.push_back(term);
        if (sum.eOp != roADD)
            break;
        root = sum.arg[0];
    }
    if (products->terms.size() <= REUSE_WINDOW)
        return false;
    std::reverse(products->terms.begin(), products->terms.end());

    m_types.swap(types);
    for (auto it = statements.begin(); it != statements.end() - 1; ++it)
        EmitStatement(*it);
    products->calls.swap(m_program);
    m_expression = std::move(products);
    return true;
}

//---------------------------------------------------------------------------
/** \brief Split sums and products into formulas not having too many operands. */
void RealProgram::SplitIntoFormulas(int n)
{
    const Node node = m_nodes[n];
    for (int i = 0; i < node.nArgs; ++i)
    {
        if (i == 0 || node.arg[i] != node.arg[i - 1])
            SplitIntoFormulas(node.arg[i]);
    }

    if (node.eOp > roDIV)
        return;

    Node &left = m_nodes[node.arg[0]], &right = m_nodes[node.arg[1]];
    if (&left == &right)
        left.bSeparate = true;

    const auto count = [](const Node &arg) { return arg.bSeparate ? 1 : arg.nOperands; };
    while (count(left) + count(right) > MAX_OPERANDS)
        (count(left) >= count(right) ? left : right).bSeparate = true;

    m_nodes[n].nOperands = count(left) + count(right);
}

//---------------------------------------------------------------------------
/** \brief Reuse a recent result in the same basic block if the destination is free.
    Only pure callbacks can be shared. Variables are only written at the end of a statement,
    which is a block of its own.
  */
const float_type *RealProgram::AddInstruction(Instruction instr)
{
    if (instr.pResult == nullptr && m_bCse && m_bPure)
    {
        const int start = std::max(m_nBlockStart, (int)m_program.size() - REUSE_WINDOW);
        for (int i = (int)m_program.size() - 1; i >= start; --i)
        {
            const Instruction &prev = m_program[i];
            if (prev.pFun == instr.pFun && prev.nAction == instr.nAction && prev.args == instr.args)
                return prev.pResult;
        }
    }

    if (instr.pResult == nullptr)
        instr.pResult = &m_values.emplace_back(0);

    m_program.push_back(instr);
    return instr.pResult;
}

//---------------------------------------------------------------------------
/** \brief Jump if a value is true or false.
      \return Index of the instruction, its target is not set yet
  */
int RealProgram::AddJump(const float_type *pCondition, int nAction)
{
    // The instruction calculating the value can jump unless it may have been skipped
    if ((int)m_program.size() <= m_nBlockStart || m_program.back().pResult != pCondition)
        AddInstruction({GetFormula(1, 0), {pCondition}, &m_values.emplace_back(0)});

    m_program.back().nAction |= nAction;
    m_nBlockStart = (int)m_program.size();
    return m_nBlockStart - 1;
}

//---------------------------------------------------------------------------
/** \brief Let a jump continue with the next instruction. */
void RealProgram::SetJumpTarget(int nInstruction)
{
    m_nBlockStart = (int)m_program.size();
    m_program[nInstruction].nOffset = m_nBlockStart - nInstruction - 1;
}

//---------------------------------------------------------------------------
/** \brief Collect the operands of a formula.
      \return Number of the formula
  */
int RealProgram::EmitFormula(int n, const float_type **pArg, int &nArgs)
{
    const Node node = m_nodes[n];
    const int first = nArgs;
    int index[2] = {}, size[2] = {};
    for (int i = 0; i < 2; ++i)
    {
        const Node &arg = m_nodes[node.arg[i]];
        const int start = nArgs;
        if (i == 1 && node.arg[0] == node.arg[1])
            pArg[nArgs++] = pArg[first];
        else if (arg.eOp <= roDIV && !arg.bSeparate)
            index[i] = EmitFormula(node.arg[i], pArg, nArgs);
        else
            pArg[nArgs++] = Emit(node.arg[i]);

        size[i] = nArgs - start;
    }

    return JoinFormula(node.eOp, size[0], index[0], size[1], index[1]);
}

//---------------------------------------------------------------------------
/** \brief Create the instructions for a statement. */
void RealProgram::EmitStatement(const Statement &statement)
{
    m_nBlockStart = (int)m_program.size();

    // A double is the destination of the result, unless a function must be checked before
    const bool bDirect = statement.pRealTarget != nullptr && !statement.bCheck;
    float_type *pResult = bDirect ? statement.pRealTarget : &m_values.emplace_back(0);
    Emit(statement.root, pResult);
    if (statement.pTarget != nullptr)
    {
        // The instruction calculating the value can assign it unless it may have been skipped
        if ((int)m_program.size() <= m_nBlockStart || m_program.back().pResult != pResult)
            AddInstruction({GetFormula(1, 0), {pResult}, pResult});

        m_program.back().nAction |= acSTORE;
        m_program.back().nOffset = (int)m_stores.size();
        m_stores.push_back({statement.pTarget, m_nodes[statement.root].bBool});
    }
    else if (statement.pRealTarget != nullptr && !bDirect)
        AddInstruction({GetFormula(1, 0), {pResult}, statement.pRealTarget});
}

//---------------------------------------------------------------------------
/** \brief Create the instructions for a node.
      \param pResult Where to store the result or a null pointer if this does not matter
      \return Location of the result
  */
const float_type *RealProgram::Emit(int n, float_type *pResult)
{
    const Node node = m_nodes[n];
    if (node.eOp == roVALUE)
    {
        if (node.pVar != nullptr)
            m_types.push_back(node.pVar->GetTypePtr());

        if (pResult == nullptr)
            return node.pVal;
    }
    else if (pResult == nullptr && (node.eOp == roIF || node.eOp == roAND || node.eOp == roOR))
        pResult = &m_values.emplace_back(0); // Both branches must write to the same location

    Arguments args = {};
    switch (node.eOp)
    {
    case roVALUE: return AddInstruction({GetFormula(1, 0), {node.pVal}, pResult});

    case roIF:
    {
        const int jumpElse = AddJump(Emit(node.arg[0]), acJUMP_FALSE);
        Emit(node.arg[1], pResult);
        const int jumpEnd = AddJump(pResult, acJUMP_TRUE | acJUMP_FALSE);
        SetJumpTarget(jumpElse);
        Emit(node.arg[2], pResult);
        SetJumpTarget(jumpEnd);
        break;
    }

    case roAND:
    case roOR:
    {
        Emit(node.arg[0], pResult);
        const int jump = AddJump(pResult, node.eOp == roAND ? acJUMP_FALSE : acJUMP_TRUE);
        Emit(node.arg[1], pResult);
        SetJumpTarget(jump);
        break;
    }

    case roFUNCTION:
        for (int i = 0; i < node.nArgs; ++i)
            args[i] = Emit(node.arg[i]);
        return AddInstruction({node.pFun, args, pResult, node.bCheckNan ? acCHECK : 0});

    default:
    {
        int nArgs = 0;
        const int index = EmitFormula(n, args.data(), nArgs);
        return AddInstruction({GetFormula(nArgs, index), args, pResult});
    }
    }

    return pResult;
}

//---------------------------------------------------------------------------
/** \brief Evaluate a program with jumps, checks for Nan or an assignment. */
bool RealProgram::EvalWithActions(float_type &result)
{
    float_type val = 0;
    const Instruction *const pEnd = m_program.data() + m_program.size();
    for (const Instruction *p = m_program.data(); p < pEnd; ++p)
    {
        val = p->Eval();
        *p->pResult = val;
        if (p->nAction != 0)
        {
            if ((p->nAction & acCHECK) && std::isnan(val) && IsInvalid())
                return false;

            if (p->nAction & acSTORE)
            {
                const Store &store = m_stores[p->nOffset];
                if (store.bBool)
                    *store.pTarget = (val != 0);
                else
                    *store.pTarget = val;
            }
            else if (p->nAction & (val != 0 ? acJUMP_TRUE : acJUMP_FALSE))
                p += p->nOffset;
        }
    }

    result = val;
    return true;
}

//---------------------------------------------------------------------------
void RealProgram::Reset()
{
    m_expression.reset();
    m_nodes.clear();
    m_program.clear();
    m_pCode.reset();
    m_pInvalid = nullptr;
    m_jitArgs.clear();
    m_types.clear();
    m_values.clear();
    m_stores.clear();
    m_nBlockStart = 0;
    m_bPure = true;
    m_bCse = true;
    m_mode = Mode::actions;
    m_bBool = false;
    m_bJit = false;
    m_bCheck = false;
}

//---------------------------------------------------------------------------
void RealProgram::DeduplicateTypes()
{
    std::sort(m_types.begin(), m_types.end());
    m_types.erase(std::unique(m_types.begin(), m_types.end()), m_types.end());
}

//---------------------------------------------------------------------------
/** \brief Try the iterative representation only when recursive compilation would be too deep. */
bool RealProgram::CompileProducts(const RPN &rpn, const IJit *pJit, bool cse)
{
    Reset();
    auto products = std::make_unique<SumOfProducts>();
    if (!products->Build(rpn, cse))
        return false;

    for (const auto &operand : products->operands)
        if (operand.pVar)
            m_types.push_back(operand.pVar->GetTypePtr());
    DeduplicateTypes();
    m_bJit = pJit && products->CompileJit(*pJit);
    m_expression = std::move(products);
    return true;
}

//---------------------------------------------------------------------------
/** \brief Translate the bytecode.
      \param pJit Generates machine code if it is not a null pointer
      \return false if the expression can not be evaluated by this class
  */
bool RealProgram::Compile(const RPN &rpn, const IJit *pJit, bool cse)
{
    Reset();
    if (pJit && rpn.GetSize() > 1)
    {
        m_expression = pJit->CompileExpression(rpn, cse);
        if (m_expression)
        {
            m_bBool = m_expression->IsBool();
            m_bJit = true;
            return true;
        }
    }

    m_bCse = cse;
    m_nodes.reserve(std::min<std::size_t>(rpn.GetSize(), 256));
    std::vector<Statement> statements;
    const auto status = BuildTree(rpn, statements);
    if (status == TreeStatus::tooDeep)
        return CompileProducts(rpn, pJit, cse);
    bool bValid = status == TreeStatus::ready;

    // Equal constants share their location: simplify all statements before the first intermediate result is created.
    // Once a variable was changed the general parser engine can not start again.
    bool bAssigned = false;
    for (std::size_t i = 0; bValid && i < statements.size(); ++i)
    {
        Statement &statement = statements[i];
        statement.root = Simplify(statement.root);
        if (m_nodes[statement.root].nDepth > MAX_DEPTH)
            return CompileProducts(rpn, pJit, cse);
        statement.bCheck = HasCheck(statement.root);
        m_bCheck = m_bCheck || statement.bCheck;
        bValid = !bAssigned || !statement.bCheck;
        bAssigned = bAssigned || statement.pTarget || statement.pRealTarget;
    }

    if (!bValid)
    {
        Reset();
        return false;
    }

    const bool simpleSum = !pJit && statements.size() == 1 && !statements.front().pTarget &&
                           !statements.front().pRealTarget && !statements.front().bCheck && m_bPure;
    ShareUnaryCalls(statements);
    if (simpleSum && CompileShortProducts(statements))
    {
        m_nodes.clear();
        DeduplicateTypes();
        return true;
    }

    // Machine code can not assign to a Value, the last statement leaves this to its instruction
    const Statement &last = statements.back();
    if (pJit != nullptr && std::none_of(statements.begin(), statements.end() - 1,
                                        [](const Statement &st) { return st.pTarget != nullptr; }))
        CompileJit(statements, *pJit);
    m_bJit = m_pCode != nullptr;

    for (const Statement &statement : statements)
        SplitIntoFormulas(statement.root);

    for (const Statement &statement : statements)
        EmitStatement(statement);

    m_bBool = m_nodes[last.root].bBool;
    if (m_pCode != nullptr)
    {
        m_program.clear();
        m_stores.clear();
        AddInstruction({m_pCode.get(), {}, &m_values.emplace_back(0), m_pInvalid != nullptr ? acCHECK : 0});
        if (last.pTarget != nullptr)
        {
            m_program.back().nAction |= acSTORE;
            m_stores.push_back({last.pTarget, m_bBool});
        }
    }

    // The result of the last instruction is only stored if there are actions, machine code assigns to a double itself
    m_nodes = {}; // releases the memory
    if (std::none_of(m_program.begin(), m_program.end(), [](const Instruction &op) { return op.nAction != 0; }))
    {
        if (m_pCode || (!last.pTarget && !last.pRealTarget))
            m_mode = Mode::simple;
        else if (m_program.size() == 1 && last.pRealTarget)
            m_mode = Mode::store;
    }

    DeduplicateTypes();
    return true;
}

} // namespace mup
