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

#include "muparserx/JitCuda.h"
#include "muparserx/FuncCommon.h"
#include "muparserx/FuncNonCmplx.h"
#include "muparserx/OprtBinCommon.h"
#include "muparserx/OprtNonCmplx.h"
#include "muparserx/RealProgram.h"
#include "muparserx/RPN.h"
#include "muparserx/Variable.h"

#include <bit>
#include <map>
#include <set>
#include <stdexcept>

namespace mup
{

// Match the implementation, never a user-supplied identifier. A replacement for "sin"
// must not silently compile to the CUDA sine. Only fixed strings enter the kernel.
static std::string Function(real_fun_type fun, const std::string &a, const std::string &b)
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
        {FunGamma().GetRealForm().pFun, "tgamma"},      {FunGammaLn().GetRealForm().pFun, "lgamma"},
        {FunAtan2().GetRealForm().pFun, "atan2"},       {FunHypot().GetRealForm().pFun, "hypot"},
        {FunPow().GetRealForm().pFun, "pow"},           {OprtPow().GetRealForm().pFun, "power"},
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
    throw std::invalid_argument("CUDA does not support this callback");
}

// Preserve muparserx conventions for small powers, signs of zero and NaN.
static constexpr char kernel[] = R"cuda(
__device__ double power(double a, double b)
{
    if (!(b >= 1 && b <= 16) || b != (int)b)
        return pow(a, b);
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

__device__ double maximum(double a, double b) { return b > a || isnan(a) ? b : a; }
__device__ double minimum(double a, double b) { return b < a || isnan(a) ? b : a; }
__device__ double signum(double a) { return isnan(a) ? a : (a > 0) - (a < 0); }

extern "C" __global__ void evaluate(double *data, unsigned long long count)
{
    const unsigned long long i = (unsigned long long)blockIdx.x * blockDim.x + threadIdx.x;
    if (i >= count)
        return;
)cuda";

CudaProgram JitCuda::Compile(const RPN &rpn, bool optimize) const
{
    // Each column has its own identity, even when two variables alias the same
    // scalar. These tokens belong to the temporary copy made by CompileBatch.
    std::map<std::string, Value> columns;
    for (const auto &token : rpn.GetData())
    {
        if (auto *var = dynamic_cast<Variable *>(token.Get()))
            var->Bind(&columns[var->GetIdent()]);
    }

    RealProgram program;
    std::vector<RealProgram::Statement> statements;
    if (!program.BuildTree(rpn, statements) || statements.size() != 1 || statements[0].pTarget ||
        statements[0].pRealTarget || !program.m_bCanReuse || program.HasCheck(statements[0].root))
        throw std::invalid_argument("CUDA requires one real expression without assignments or side effects");

    std::vector<std::string> names;
    std::map<const Value *, std::size_t> indices;
    for (const auto &[name, value] : columns)
    {
        indices.emplace(&value, names.size());
        names.push_back(name);
    }

    int root = statements[0].root;
    if (optimize)
        root = program.Simplify(root);

    // Keep repeated subexpressions small. The only operands in the source are
    // generated temporaries, column offsets and the exact bits of constants.
    std::string source = kernel;
    using Scope = std::set<int>;
    const auto emit = [&](auto &self, int n, Scope &scope) -> std::string {
        const std::string result = "v" + std::to_string(n);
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
            if (node.pVar)
                expr = "data[" + std::to_string(indices.at(node.pVar)) + " * count + i]";
            else
                expr = "__longlong_as_double(" + std::to_string(std::bit_cast<std::uint64_t>(*node.pVal)) + "ULL)";
            break;
        case roADD: expr = a + " + " + b; break;
        case roSUB: expr = a + " - " + b; break;
        case roMUL: expr = a + " * " + b; break;
        case roDIV: expr = a + " / " + b; break;
        case roFUNCTION: expr = Function(node.pFun, a, b); break;
        default: throw std::invalid_argument("Unsupported CUDA operation");
        }
        source += "    const double " + result + " = " + expr + ";\n";
        return result;
    };
    Scope scope;
    const std::string result = emit(emit, root, scope);
    source += "    data[" + std::to_string(names.size()) + " * count + i] = " + result + ";\n}\n";
    return CudaProgram(m_device, source, std::move(names));
}

} // namespace mup
