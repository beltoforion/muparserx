#pragma once

// Copyright and license terms are in LICENSE.

#include <cstdint>
#include <vector>

#include "muparserx/jit/IJit.h"

namespace mup
{

class RPN;
class Value;

// Iterative representation of left-associated sums and products. Each term
// occupies factors[offsets[i]..offsets[i+1]). No tree or reassociation needed.
class SumOfProducts final : public IJitProgram
{
public:
    struct Operand
    {
        const float_type *pVal;
        const Value *pVar;
        real_fun_type pFun;
    };

    bool Build(const RPN &rpn, bool cse);
    bool CompileJit(const IJit &jit);
    bool Eval(float_type &result) override;

    std::vector<Operand> operands;
    std::vector<std::uint32_t> factors;
    std::vector<std::uint32_t> offsets;

private:
    std::vector<float_type> m_values;
    float_type m_sum = 0;
    float_type m_product = 0;
    std::vector<std::shared_ptr<jit_fun_type>> m_code;
};

} // namespace mup
