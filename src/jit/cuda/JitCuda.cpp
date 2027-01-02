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

#include "muparserx/jit/JitCuda.h"
#include "muparserx/Error.h"
#include "../../real/SumOfProducts.h"
#include "../../functions/FuncCommon.h"
#include "../../functions/FuncNonCmplx.h"
#include "../../operators/OprtBinCommon.h"
#include "../../operators/OprtNonCmplx.h"
#include "muparserx/RealProgram.h"
#include "muparserx/RPN.h"
#include "muparserx/Variable.h"
#include "../FindCallback.h"
#include "CudaProgram.h"

#include <bit>
#include <map>
#include <optional>
#include <set>

namespace mup
{

// Match the implementation, never a user-supplied identifier. A replacement for "sin"
// must not silently compile to the CUDA sine. Only fixed strings enter the kernel.
static std::string Function(const RPN &rpn, real_fun_type fun, const std::string &a, const std::string &b)
{
    static const std::map<real_fun_type, std::string> calls = {
        {FunSin().GetRealForm().pFun, "sin"},           {FunCos().GetRealForm().pFun, "cos"},
        {FunTan().GetRealForm().pFun, "tan"},           {FunASin().GetRealForm().pFun, "asin"},
        {FunACos().GetRealForm().pFun, "acos"},         {FunATan().GetRealForm().pFun, "atan"},
        {FunSinH().GetRealForm().pFun, "sinh"},         {FunCosH().GetRealForm().pFun, "cosh"},
        {FunTanH().GetRealForm().pFun, "tanh"},         {FunASinH().GetRealForm().pFun, "asinh"},
        {FunACosH().GetRealForm().pFun, "acosh"},       {FunATanH().GetRealForm().pFun, "atanh"},
        {FunLog().GetRealForm().pFun, "log"},           {FunLn().GetRealForm().pFun, "log"},
        {FunLog2().GetRealForm().pFun, "log2"},         {FunLog10().GetRealForm().pFun, "log10"},
        {FunLog1p().GetRealForm().pFun, "log1p"},       {FunExp().GetRealForm().pFun, "exp"},
        {FunExpm1().GetRealForm().pFun, "expm1"},       {FunSqrt().GetRealForm().pFun, "sqrt"},
        {FunCbrt().GetRealForm().pFun, "cbrt"},         {FunAbs().GetRealForm().pFun, "fabs"},
        {FunErf().GetRealForm().pFun, "erf"},           {FunErfc().GetRealForm().pFun, "erfc"},
        {FunGamma().GetRealForm().pFun, "tgamma"},      {FunGammaLn().GetRealForm().pFun, "logGamma"},
        {FunAtan2().GetRealForm().pFun, "atan2"},       {FunHypot().GetRealForm().pFun, "hypot"},
        {FunPow().GetRealForm().pFun, "realPow"},       {OprtPow().GetRealForm().pFun, "power"},
        {FunFmod().GetRealForm().pFun, "fmod"},         {FunMod().GetRealForm().pFun, "modulo"},
        {FunIsNan().GetRealForm().pFun, "isnan"},       {FunIsInf().GetRealForm().pFun, "isinf"},
        {FunMax().GetRealForm().pFun, "maximum"},       {FunMin().GetRealForm().pFun, "minimum"},
        {FunSign().GetRealForm().pFun, "signum"},       {OprtNot().GetRealForm().pFun, "!"},
        {FunFloor().GetRealForm().pFun, "0.0 + floor"}, {FunCeil().GetRealForm().pFun, "0.0 + ceil"},
        {FunRound().GetRealForm().pFun, "0.0 + round"}, {FunFix().GetRealForm().pFun, "0.0 + trunc"}};
    static const std::map<real_fun_type, std::string> comparisons = {
        {OprtEQ().GetRealForm().pFun, "=="}, {OprtNEQ().GetRealForm().pFun, "!="}, {OprtLT().GetRealForm().pFun, "<"},
        {OprtGT().GetRealForm().pFun, ">"},  {OprtLE().GetRealForm().pFun, "<="},  {OprtGE().GetRealForm().pFun, ">="}};

    if (const auto it = calls.find(fun); it != calls.end())
        return it->second + "(" + a + (b.empty() ? "" : ", " + b) + ")";
    if (const auto it = comparisons.find(fun); it != comparisons.end())
        return a + " " + it->second + " " + b;
    throw ParserError(ErrorContext(ecBACKEND_UNSUPPORTED, -1, FindCallback(rpn, fun)));
}

// Preserve muparserx conventions for small powers, signs of zero and NaN.
static constexpr char helpers[] = R"cuda(
// Retain the rounding error of each multiplication during exponentiation.
// A one-ulp error in a large integer power can change a subsequent remainder.
struct Product
{
    double hi, lo;
};

__device__ Product times(Product a, Product b)
{
    const double p = a.hi * b.hi;
    const double error = __fma_rn(a.hi, b.hi, -p) + (a.lo * b.hi + a.hi * b.lo);
    const double sum = p + error;
    return {sum, (p - sum) + error};
}

__device__ double realPow(double a, double b)
{
    if (b == -1)
        return __ddiv_rn(1.0, a);
    if (!(b >= 1 && b <= 2147483647.0) || b != (int)b || !isfinite(a) || a == 0)
        return pow(a, b);
    Product power = {a, 0}, result = {1, 0};
    for (int n = (int)b; ; power = times(power, power))
    {
        if (n & 1)
            result = times(result, power);
        n >>= 1;
        if (!n)
            break;
    }
    // Preserve the library handling of overflow and subnormal results.
    return isfinite(result.hi) && fabs(result.hi) >= 2.2250738585072014e-308 ? result.hi : pow(a, b);
}

__device__ double logGamma(double x)
{
    // Above 2^58 the remaining Stirling terms are smaller than 0.02 ulp.
    return x >= (1ULL << 58) ? x * (log(x) - 1) : lgamma(x);
}

__device__ double power(double a, double b)
{
    if (!(b >= 1 && b <= 16) || b != (int)b)
        return realPow(a, b);
    if (b == 4)
        return a * a * a * a;
    double res = 1;
    for (int n = (int)b; ; a *= a)
    {
        if (n & 1)
            res *= a;
        n >>= 1;
        if (!n)
            return res;
    }
}

__device__ double modulo(double x, double y)
{
    if (y == 0)
        return x;
    double r = fmod(x, y);
    return (r != 0 && (r < 0) != (y < 0)) ? r + y : r + 0.0;
}

// Ties keep the first argument, including its sign for +0 and -0.
__device__ double maximum(double a, double b) { return a == b ? a : fmax(a, b); }
__device__ double minimum(double a, double b) { return a == b ? a : fmin(a, b); }
__device__ double signum(double a) { return isnan(a) ? a : (a > 0) - (a < 0); }

extern "C" __global__ void fill(double *column, double value, unsigned long long count)
{
    const unsigned long long i = (unsigned long long)blockIdx.x * blockDim.x + threadIdx.x;
    if (i < count)
        column[i] = value;
}

)cuda";

static constexpr char kernel[] = R"cuda(
extern "C" __global__ void evaluate(double *data, unsigned long long count)
{
    const unsigned long long i = (unsigned long long)blockIdx.x * blockDim.x + threadIdx.x;
    if (i >= count)
        return;
)cuda";

// Feed a compact table to a bounded kernel instead of generating one source
// line per operation. The table contains operands, term boundaries and factors.
static std::string ProductKernel(const RPN &rpn, const SumOfProducts &plan,
                                 const std::map<const double *, std::size_t> &indices,
                                 std::vector<std::uint32_t> &table)
{
    std::map<real_fun_type, unsigned> functions;
    std::string cases;
    table.reserve(4 * plan.operands.size() + plan.offsets.size() + plan.factors.size());
    for (const auto &op : plan.operands)
    {
        unsigned id = 0;
        if (op.pFun)
        {
            const auto [it, inserted] = functions.emplace(op.pFun, functions.size() + 1);
            id = it->second;
            if (inserted)
                cases +=
                    "        case " + std::to_string(id) + ": x = " + Function(rpn, op.pFun, "x", "") + "; break;\n";
        }
        const auto column = indices.find(op.pVal);
        const auto bits = column == indices.end() ? std::bit_cast<std::uint64_t>(*op.pVal) : 0;
        table.push_back(id);
        table.push_back(column == indices.end() ? UINT32_MAX : static_cast<std::uint32_t>(column->second));
        table.push_back(static_cast<std::uint32_t>(bits));
        table.push_back(static_cast<std::uint32_t>(bits >> 32));
    }
    table.insert(table.end(), plan.offsets.begin(), plan.offsets.end());
    table.insert(table.end(), plan.factors.begin(), plan.factors.end());

    std::string source = helpers;
    source += "constexpr unsigned inputs = " + std::to_string(indices.size()) + ";\n";
    source += "constexpr unsigned operands = " + std::to_string(plan.operands.size()) + ";\n";
    source += "constexpr unsigned terms = " + std::to_string(plan.offsets.size() - 1) + ";\n";
    source += R"cuda(
// Each row in this tile has workspace for its operands and products.
__device__ double *workspace(double *data, unsigned long long count)
{
    return data + (inputs + 1) * count + (unsigned long long)blockIdx.y * (operands + terms);
}

extern "C" __global__ void prepare(double *data, unsigned long long count, const unsigned *table, unsigned long long base)
{
    const unsigned j = blockIdx.x * blockDim.x + threadIdx.x;
    if (j >= operands)
        return;

    const unsigned *op = table + 4ULL * j;
    double x = op[1] == 0xffffffffu ? __hiloint2double(op[3], op[2]) : data[op[1] * count + base + blockIdx.y];
    switch (op[0])
    {
)cuda" + cases +
              R"cuda(
    }
    workspace(data, count)[j] = x;
}

extern "C" __global__ void multiply(double *data, unsigned long long count, const unsigned *table)
{
    const unsigned t = blockIdx.x * blockDim.x + threadIdx.x;
    if (t >= terms)
        return;

    const unsigned *offsets = table + 4ULL * operands;
    const unsigned *factors = offsets + terms + 1;
    double *values = workspace(data, count);
    unsigned k = offsets[t];
    double product = values[factors[k++]];
    for (; k < offsets[t + 1]; ++k)
        product *= values[factors[k]];
    values[operands + t] = product;
}

extern "C" __global__ void evaluate(double *data, unsigned long long count, unsigned long long base)
{
    const double *products = workspace(data, count) + operands;
    double sum = products[0];
    for (unsigned t = 1; t < terms; ++t)
        sum += products[t];
    data[inputs * count + base + blockIdx.y] = sum;
}
)cuda";
    return source;
}

struct JitCuda::Scalar final : IJitProgram
{
    std::optional<CudaProgram> gpu;
    std::vector<std::span<const double>> inputs;
    std::vector<const char *> types;
    struct Target
    {
        double *real;
        Value *value;
        bool boolean;
    };
    std::vector<Target> targets;
    std::vector<double> results;
    bool boolean = false;

    bool IsBool() const override { return boolean; }
    bool Eval(float_type &result) override
    {
        for (const char *type : types)
            if (*type != 'i' && *type != 'f')
                return false;
        // Commit the final values only after a successful kernel and transfer.
        gpu->EvalColumns(inputs, 1, results);
        result = results[0];
        for (std::size_t i = 0; i < targets.size(); ++i)
        {
            const Target &target = targets[i];
            if (target.real)
                *target.real = results[i + 1];
            else if (target.boolean)
                *target.value = results[i + 1] != 0;
            else
                *target.value = results[i + 1];
        }
        return true;
    }
};

template <> struct KernelGenerator<JitCuda>
{
    static CudaProgram Compile(int device, const RPN &rpn, bool optimize, bool cse, JitCuda::Scalar *scalar);
};

std::unique_ptr<IJitProgram> JitCuda::CompileExpression(const RPN &rpn, bool cse) const
{
    auto scalar = std::make_unique<Scalar>();
    try
    {
        scalar->gpu.emplace(KernelGenerator<JitCuda>::Compile(m_device, rpn, true, cse, scalar.get()));
        scalar->results.resize(1 + scalar->targets.size());
        return scalar;
    }
    catch (const ParserError &error)
    {
        if (error.GetCode() == ecBACKEND_UNSUPPORTED)
            return nullptr;
        throw;
    }
}

std::unique_ptr<IBatchProgram> JitCuda::CompileBatch(const RPN &rpn, bool optimize, bool cse) const
{
    // The variables are bound to placeholders
    return std::make_unique<CudaProgram>(
        KernelGenerator<JitCuda>::Compile(m_device, rpn.Clone(), optimize, cse, nullptr));
}

CudaProgram KernelGenerator<JitCuda>::Compile(int device, const RPN &rpn, bool optimize, bool cse,
                                              JitCuda::Scalar *scalar)
{
    struct Column
    {
        std::unique_ptr<Value> placeholder;
        const double *data = nullptr;
        const char *type = nullptr;
        bool input = false;
    };
    std::map<std::string_view, Column> columns;
    std::set<const double *> written;
    const double *target = nullptr;
    for (const auto &token : rpn.GetData())
    {
        // The target precedes its right-hand side in the bytecode. In x=x+1,
        // the old x is an input until the entire statement has completed.
        if (token->GetCode() == cmNEWLINE && target)
        {
            written.insert(target);
            target = nullptr;
        }
        auto *var = dynamic_cast<Variable *>(token.Get());
        if (!var)
            continue;
        auto &column = columns[var->GetIdent()];
        if (!scalar)
        {
            // The bytecode is a temporary copy. Even aliased variables can receive different columns.
            if (!column.placeholder)
                column.placeholder = std::make_unique<Value>();
            var->Bind(column.placeholder.get());
            column.data = column.placeholder->GetRealPtr();
        }
        else if (!column.data)
        {
            // Keep the live bytecode intact for type changes and interpreter fallback.
            column.data = var->GetRealPtr();
            if (!column.data)
            {
                const auto *value = var->GetPtr()->AsValue();
                if (!value)
                    throw ParserError(ErrorContext(ecBACKEND_UNSUPPORTED));
                column.data = value->GetRealPtr();
                column.type = value->GetTypePtr();
            }
        }
        if (token->IsFlagSet(IToken::flTARGET))
            target = column.data;
        else if (!written.contains(column.data))
            column.input = true;
    }

    std::vector<std::string> names;
    std::map<const double *, std::size_t> indices;
    for (const auto &[name, column] : columns)
    {
        // Aliases share a scalar input. Explicit batch columns always have unique placeholders.
        if (!column.input || !indices.emplace(column.data, names.size()).second)
            continue;
        names.emplace_back(name);
        if (scalar)
        {
            scalar->inputs.emplace_back(column.data, 1);
            if (column.type)
                scalar->types.push_back(column.type);
        }
    }

    const auto compileProducts = [&]() {
        SumOfProducts plan;
        if (!plan.Build(rpn, optimize && cse))
            throw ParserError(ErrorContext(ecBACKEND_UNSUPPORTED));
        std::vector<std::uint32_t> table;
        const auto source = ProductKernel(rpn, plan, indices, table);
        return CudaProgram(device, source, std::move(names), {}, table, plan.operands.size(), plan.offsets.size() - 1);
    };

    RealProgram program;
    std::vector<RealProgram::Statement> statements;
    const auto status = program.BuildTree(rpn, statements);
    if (status == RealProgram::TreeStatus::tooDeep)
        return compileProducts();
    if (status != RealProgram::TreeStatus::ready || !program.m_bPure)
        throw ParserError(ErrorContext(ecBACKEND_UNSUPPORTED));

    program.m_bCse = cse;
    for (auto &statement : statements)
    {
        if (program.HasCheck(statement.root))
            throw ParserError(ErrorContext(ecBACKEND_UNSUPPORTED));
        if (optimize)
            statement.root = program.Simplify(statement.root);
        if (program.m_nodes[statement.root].nDepth > RealProgram::MAX_DEPTH)
            return compileProducts();
    }
    if (scalar)
        scalar->boolean = program.m_nodes[statements.back().root].bBool;

    // Each assignment creates a new temporary. Later reads use that version,
    // including reads through another name bound to the same scalar.
    std::map<const double *, const RealProgram::Statement *> assigned;
    const auto temp = [](int n) { return "v" + std::to_string(n); };
    std::string source = helpers;
    source += kernel;
    using Scope = std::set<int>;
    const auto emit = [&](auto &self, int n, Scope &scope) -> std::string {
        const std::string result = temp(n);
        if (!scope.insert(n).second)
            return result;

        const auto &node = program.m_nodes[n];
        const std::string a = node.nArgs > 0 ? self(self, node.arg[0], scope) : "";

        // Keep the untaken branch unevaluated. A temporary declared inside a branch
        // is only available to other nodes in that branch.
        if (node.eOp == roIF || node.eOp == roAND || node.eOp == roOR)
        {
            const auto branch = [&](int child) {
                Scope local;
                source += "{\n";
                const std::string value = self(self, child, local);
                source += "    " + result + " = " + value + ";\n    }\n";
            };
            if (node.eOp == roIF)
            {
                source += "    double " + result + ";\n    if (" + a + ") ";
                branch(node.arg[1]);
                source += "    else ";
                branch(node.arg[2]);
            }
            else
            {
                source += "    double " + result + " = " + a + ";\n    if (" + (node.eOp == roOR ? "!" : "") + a + ") ";
                branch(node.arg[1]);
            }
            return result;
        }

        const std::string b = node.nArgs > 1 ? self(self, node.arg[1], scope) : "";
        std::string expr;
        switch (node.eOp)
        {
        case roVALUE:
            if (const auto it = assigned.find(node.pVal); it != assigned.end())
                expr = temp(it->second->root);
            else if (node.pVar || node.pReal)
                expr = "data[" + std::to_string(indices.at(node.pVal)) + " * count + i]";
            else
                expr = "__longlong_as_double(" + std::to_string(std::bit_cast<std::uint64_t>(*node.pVal)) + "ULL)";
            break;
        case roADD: expr = a + " + " + b; break;
        case roSUB: expr = a + " - " + b; break;
        case roMUL: expr = a + " * " + b; break;
        case roDIV: expr = a + " / " + b; break;
        case roFUNCTION: expr = Function(rpn, node.pFun, a, b); break;
        default: throw ParserError(ErrorContext(ecBACKEND_UNSUPPORTED));
        }
        source += "    const double " + result + " = " + expr + ";\n";
        return result;
    };
    Scope scope;
    for (const auto &statement : statements)
    {
        emit(emit, statement.root, scope);
        const auto *address = statement.pTarget ? statement.pTarget->GetRealPtr() : statement.pRealTarget;
        if (address)
            assigned[address] = &statement;
    }

    std::vector<std::string> outputs;
    const auto store = [&](int root) {
        source += "    data[" + std::to_string(names.size() + outputs.size()) + " * count + i] = " + temp(root) + ";\n";
    };
    store(statements.back().root);
    for (const auto &[name, column] : columns)
    {
        if (assigned.empty())
            break;
        const auto it = assigned.find(column.data);
        if (it == assigned.end())
            continue;
        const auto &statement = *it->second;
        outputs.emplace_back(name);
        store(statement.root);
        if (scalar)
            scalar->targets.push_back(
                {statement.pRealTarget, statement.pTarget, program.m_nodes[statement.root].bBool});
        assigned.erase(it);
    }
    source += "}\n";
    return CudaProgram(device, source, std::move(names), std::move(outputs));
}

} // namespace mup
