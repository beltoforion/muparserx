// Copyright and license terms are in LICENSE.

#include "SumOfProducts.h"

#include <unordered_map>

#include "muparserx/RPN.h"
#include "muparserx/Value.h"
#include "muparserx/Variable.h"

namespace mup
{

bool SumOfProducts::Build(const RPN &rpn, bool cse)
{
    if (rpn.GetRequiredStackSize() > 3)
        return false;

    struct Item
    {
        std::uint32_t start;
        bool sum;
    };
    Item stack[3];
    int depth = 0;
    std::unordered_map<real_fun_type, std::unordered_map<const float_type *, std::uint32_t>> indices;
    offsets.push_back(0);
    const auto &tokens = rpn.GetData();
    for (std::size_t i = 0; i < tokens.size(); ++i)
    {
        IToken *token = tokens[i].Get();
        if (token->GetCode() == cmVAL)
        {
            if (depth == 3)
                return false;
            Operand operand{};
            IValue *value = token->AsIValue();
            if (value->IsVariable())
            {
                auto *var = dynamic_cast<Variable *>(value);
                if (!var)
                    return false;
                operand.pVal = var->GetRealPtr();
                if (!operand.pVal)
                {
                    operand.pVar = var->GetPtr()->AsValue();
                    if (!operand.pVar)
                        return false;
                    operand.pVal = operand.pVar->GetRealPtr();
                }
            }
            else
            {
                if ((value->GetType() != 'i' && value->GetType() != 'f') || !value->AsValue())
                    return false;
                operand.pVal = value->AsValue()->GetRealPtr();
            }

            if (i + 1 < tokens.size() && tokens[i + 1]->GetCode() == cmFUNC)
            {
                const auto *fun = tokens[++i]->AsICallback();
                const auto &form = fun->GetRealForm();
                if (fun->GetArgsPresent() != 1 || fun->GetRetsPresent() != 1 || !fun->IsFlagSet(IToken::flPURE) ||
                    form.eOp != roFUNCTION || !form.pFun || form.bCheckNan)
                    return false;
                operand.pFun = form.pFun;
            }

            // Share only identical bindings, never two inputs with equal current values.
            auto index = static_cast<std::uint32_t>(operands.size());
            if (cse || !operand.pFun)
                index = indices[operand.pFun].emplace(operand.pVal, index).first->second;
            if (index == operands.size())
                operands.push_back(operand);

            stack[depth++] = {static_cast<std::uint32_t>(factors.size()), false};
            factors.push_back(index);
            continue;
        }

        if (token->GetCode() != cmOPRT_BIN || depth < 2 || !token->IsFlagSet(IToken::flPURE))
            return false;
        const auto *op = token->AsICallback();
        if (op->GetArgsPresent() != 2 || op->GetRetsPresent() != 1)
            return false;
        const Item right = stack[--depth];
        Item &left = stack[depth - 1];
        // Reject right-grouped operations: changing the order can change the result.
        if (op->GetRealForm().eOp == roADD && depth == 1 && !right.sum)
        {
            offsets.push_back(right.start);
            left.sum = true;
        }
        else if (op->GetRealForm().eOp != roMUL || left.sum || right.sum || right.start + 1 != factors.size())
            return false;
    }

    offsets.push_back(static_cast<std::uint32_t>(factors.size()));
    return depth == 1;
}

//---------------------------------------------------------------------------
bool SumOfProducts::Eval(float_type &result)
{
    if (!m_code.empty())
    {
        for (const auto &fn : m_code)
            result = fn.get()(nullptr);
        return true;
    }

    m_values.resize(operands.size());
    for (std::size_t i = 0; i < operands.size(); ++i)
    {
        const Operand &op = operands[i];
        m_values[i] = op.pFun ? op.pFun(&op.pVal) : *op.pVal;
    }

    float_type sum = 0;
    for (std::size_t t = 0; t + 1 < offsets.size(); ++t)
    {
        auto k = offsets[t];
        float_type product = m_values[factors[k++]];
        for (; k < offsets[t + 1]; ++k)
            product *= m_values[factors[k]];
        sum = t ? sum + product : product;
    }
    result = sum;
    return true;
}

//---------------------------------------------------------------------------
bool SumOfProducts::CompileJit(const IJit &jit)
{
    // Limit the size of each generated function, including for WebAssembly.
    // Keep partial sums and products at full precision across function boundaries.
    constexpr unsigned limit = 8192;
    std::vector<std::shared_ptr<jit_fun_type>> code;
    auto compiler = jit.CreateCompiler();
    if (!compiler)
        return false;
    unsigned count = 0;
    const auto finish = [&]() {
        compiler->Return();
        code.push_back(compiler->Finish());
        count = 0;
        return code.back() != nullptr;
    };
    const auto next = [&]() {
        if (!finish())
            return false;
        compiler = jit.CreateCompiler();
        return compiler != nullptr;
    };

    // Calls clobber all registers. Compute them before starting the products.
    m_values.resize(operands.size());
    for (std::size_t i = 0; i < operands.size(); ++i)
    {
        const Operand &op = operands[i];
        if (!op.pFun)
            continue;
        if (count == limit && !next())
            return false;
        compiler->Call(op.pFun, &op.pVal);
        compiler->Store(0, &m_values[i]);
        ++count;
    }

    const auto value = [&](std::uint32_t k) {
        const auto i = factors[k];
        return operands[i].pFun ? &m_values[i] : operands[i].pVal;
    };
    for (std::size_t t = 0; t + 1 < offsets.size(); ++t)
    {
        const int reg = t ? 1 : 0;
        for (auto k = offsets[t]; k < offsets[t + 1]; ++k)
        {
            const bool first = k == offsets[t];
            if (count == limit)
            {
                if (t)
                    compiler->Store(0, &m_sum);
                if (!first)
                    compiler->Store(reg, &m_product);
                if (!next())
                    return false;
                if (t)
                    compiler->Load(0, &m_sum);
                if (!first)
                    compiler->Load(reg, &m_product);
            }
            if (first)
                compiler->Load(reg, value(k));
            else
                compiler->Calc(roMUL, reg, value(k));
            ++count;
        }
        if (t)
            compiler->Calc(roADD, 0, 1);
    }
    if (!finish())
        return false;
    m_code = std::move(code);
    return true;
}

} // namespace mup
