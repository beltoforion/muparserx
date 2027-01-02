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

#include "muparserx/jit/JitWebGpu.h"
#include "muparserx/Error.h"
#include "../../functions/FuncCommon.h"
#include "../../functions/FuncNonCmplx.h"
#include "../../operators/OprtBinCommon.h"
#include "../../operators/OprtNonCmplx.h"
#include "muparserx/RPN.h"
#include "muparserx/Variable.h"
#include "../FindCallback.h"
#include "WebGpuKernel.h"
#include "WebGpuProgram.h"

#include <bit>
#include <cmath>
#include <map>
#include <set>

namespace mup
{

// Match the implementation, never a user-supplied identifier. A replacement for "sin"
// must not silently compile to the sine of the GPU. Only fixed strings enter the kernel.
static std::string Function(const RPN &rpn, real_fun_type fun, const std::string &a, const std::string &b)
{
    static const std::map<real_fun_type, std::string> calls = {
        {FunSin().GetRealForm().pFun, "f_sin"},     {FunCos().GetRealForm().pFun, "f_cos"},
        {FunTan().GetRealForm().pFun, "f_tan"},     {FunASin().GetRealForm().pFun, "f_asin"},
        {FunACos().GetRealForm().pFun, "f_acos"},   {FunATan().GetRealForm().pFun, "f_atan"},
        {FunSinH().GetRealForm().pFun, "f_sinh"},   {FunCosH().GetRealForm().pFun, "f_cosh"},
        {FunTanH().GetRealForm().pFun, "f_tanh"},   {FunASinH().GetRealForm().pFun, "f_asinh"},
        {FunACosH().GetRealForm().pFun, "f_acosh"}, {FunATanH().GetRealForm().pFun, "f_atanh"},
        {FunLog().GetRealForm().pFun, "f_log"},     {FunLn().GetRealForm().pFun, "f_log"},
        {FunLog2().GetRealForm().pFun, "f_log2"},   {FunLog10().GetRealForm().pFun, "f_log10"},
        {FunLog1p().GetRealForm().pFun, "f_log1p"}, {FunExp().GetRealForm().pFun, "f_exp"},
        {FunExpm1().GetRealForm().pFun, "f_expm1"}, {FunSqrt().GetRealForm().pFun, "f_sqrt"},
        {FunCbrt().GetRealForm().pFun, "f_cbrt"},   {FunAbs().GetRealForm().pFun, "abs"},
        {FunErf().GetRealForm().pFun, "f_erf"},     {FunErfc().GetRealForm().pFun, "f_erfc"},
        {FunAtan2().GetRealForm().pFun, "f_atan2"}, {FunHypot().GetRealForm().pFun, "f_hypot"},
        {FunPow().GetRealForm().pFun, "f_pow"},     {OprtPow().GetRealForm().pFun, "f_pow"},
        {FunFmod().GetRealForm().pFun, "f_rem"},    {FunMod().GetRealForm().pFun, "f_mod"},
        {FunMax().GetRealForm().pFun, "max"},       {FunMin().GetRealForm().pFun, "min"},
        {FunSign().GetRealForm().pFun, "sign"},     {FunFloor().GetRealForm().pFun, "floor"},
        {FunCeil().GetRealForm().pFun, "ceil"},     {FunFix().GetRealForm().pFun, "trunc"},
        {FunRound().GetRealForm().pFun, "f_round"}};
    static const std::map<real_fun_type, std::string> comparisons = {
        {OprtEQ().GetRealForm().pFun, "=="}, {OprtNEQ().GetRealForm().pFun, "!="}, {OprtLT().GetRealForm().pFun, "<"},
        {OprtGT().GetRealForm().pFun, ">"},  {OprtLE().GetRealForm().pFun, "<="},  {OprtGE().GetRealForm().pFun, ">="}};

    if (const auto it = calls.find(fun); it != calls.end())
        return it->second + "(" + a + (b.empty() ? "" : ", " + b) + ")";
    if (const auto it = comparisons.find(fun); it != comparisons.end())
        return "select(0.0, 1.0, " + a + " " + it->second + " " + b + ")";
    if (fun == OprtNot().GetRealForm().pFun)
        return "select(0.0, 1.0, " + a + " == 0.0)";
    // All values are finite, the CPU calculates the other points
    if (fun == FunIsNan().GetRealForm().pFun || fun == FunIsInf().GetRealForm().pFun)
        return "0.0";
    throw ParserError(ErrorContext(ecBACKEND_UNSUPPORTED, -1, FindCallback(rpn, fun)));
}

// WGSL has no f64 and compilers may assume that there is neither infinity nor Nan. All operations
// check their arguments before and call fail if the result might be one of them. The CPU calculates
// this point then. The conditions may be too strict, this affects only the speed.
//
// Sine, logarithm and others are not used because of their low guaranteed accuracy: the absolute
// error of sin(x) may be 2^-11. The polynomials are those of the Cephes library.
static constexpr char helpers[] = R"wgsl(
@group(0) @binding(0) var<storage, read_write> data: array<u32>;
var<private> row: u32;
var<private> rows: u32;
var<private> bad: bool;

fn fail() -> f32 { bad = true; return 0.0; }

// Zero and subnormal numbers are 0, 1 is 127
fn exponent(x: f32) -> i32 { return i32((bitcast<u32>(x) >> 23u) & 255u); }
fn pow2(n: i32) -> f32 { return bitcast<f32>(u32(n + 127) << 23u); }

// Drivers turn x/1e30/1e30 into x*0 and a*b+c into a single operation. They can not know that rows is small
// and that this function does nothing.
fn exact(x: f32) -> f32 { return bitcast<f32>(bitcast<u32>(x) | (rows >> 31u)); }

// No branches in the operations used most, compiling thousands of them takes too long otherwise
fn load(column: u32) -> f32 {
    let bits = data[data[2u + 2u * column] + (row & data[3u + 2u * column])];
    let magnitude = bits & 0x7fffffffu;
    let invalid = (magnitude != 0u) & (magnitude - 0x00800000u >= 0x7f000000u);
    bad = bad | invalid;
    return bitcast<f32>(select(bits, 0u, invalid));
}
fn add(a: f32, b: f32) -> f32 {
    bad = bad | (max(abs(a), abs(b)) >= 0x1p126f);
    return a + b;
}
fn sub(a: f32, b: f32) -> f32 {
    bad = bad | (max(abs(a), abs(b)) >= 0x1p126f);
    return a - b;
}
fn mul(a: f32, b: f32) -> f32 {
    bad = bad | (exponent(a) + exponent(b) >= 380);
    return exact(a * b);
}
fn div(a: f32, b: f32) -> f32 {
    let e = exponent(b);
    bad = bad | (e == 0) | (e >= 253) | (exponent(a) - e >= 126);
    return exact(a / b);
}

fn f_round(x: f32) -> f32 {
    let t = trunc(x);
    return select(t, t + sign(x), abs(x - t) >= 0.5);
}

fn f_sqrt(x: f32) -> f32 {
    if (x < 0.0) { return fail(); }
    if (x == 0.0) { return 0.0; }
    return sqrt(x);
}

fn f_cbrt(x: f32) -> f32 {
    if (x == 0.0) { return 0.0; }
    let a = abs(x);
    var y = bitcast<f32>(bitcast<u32>(a) / 3u + 709921077u);
    for (var i = 0; i < 3; i++) { y -= (y - a / (y * y)) / 3.0; }
    return select(y, -y, x < 0.0);
}

fn f_hypot(a: f32, b: f32) -> f32 {
    let m = max(abs(a), abs(b));
    if (m == 0.0) { return 0.0; }
    let r = div(min(abs(a), abs(b)), m);
    return mul(m, sqrt(1.0 + r * r));
}

// sin(x + quadrant * pi / 2)
fn trig(x: f32, quadrant: i32) -> f32 {
    if (abs(x) > 8192.0) { return fail(); }
    let n = floor(x * 0.63661977 + 0.5);
    let r = ((x - n * 1.5703125) - n * 4.837512969970703125e-4) - n * 7.54978995489188216e-8;
    let z = r * r;
    let s = ((-1.9515295891e-4 * z + 8.3321608736e-3) * z - 1.6666654611e-1) * z * r + r;
    let c = ((2.443315711809948e-5 * z - 1.388731625493765e-3) * z + 4.166664568298827e-2) * z * z - 0.5 * z + 1.0;
    let q = i32(n) + quadrant;
    let y = select(s, c, (q & 1) == 1);
    return select(y, -y, (q & 2) == 2);
}
fn f_sin(x: f32) -> f32 { return trig(x, 0); }
fn f_cos(x: f32) -> f32 { return trig(x, 1); }
fn f_tan(x: f32) -> f32 { return div(trig(x, 0), trig(x, 1)); }

fn f_atan(x: f32) -> f32 {
    let a = abs(x);
    var t = a;
    var y = 0.0;
    if (a > 2.4142135) { t = -1.0 / a; y = 1.5707964; }
    else if (a > 0.41421357) { t = (a - 1.0) / (a + 1.0); y = 0.78539816; }
    let z = t * t;
    y += (((8.05374449538e-2 * z - 1.38776856032e-1) * z + 1.99777106478e-1) * z - 3.33329491539e-1) * z * t + t;
    return select(y, -y, x < 0.0);
}
fn f_atan2(y: f32, x: f32) -> f32 {
    if (y == 0.0) {
        // Depends on the sign of zero
        if (x <= 0.0) { return fail(); }
        return 0.0;
    }
    if (x == 0.0) { return 1.5707964 * sign(y); }
    let a = f_atan(div(y, x));
    return select(a, a + 3.1415927 * sign(y), x < 0.0);
}

// For |x| <= 0.5
fn asinPoly(x: f32) -> f32 {
    let z = x * x;
    return ((((4.2163199048e-2 * z + 2.4181311049e-2) * z + 4.5470025998e-2) * z + 7.4953002686e-2) * z
        + 1.6666752422e-1) * z * x + x;
}
fn f_asin(x: f32) -> f32 {
    let a = abs(x);
    if (a > 1.0) { return fail(); }
    if (a <= 0.5) { return asinPoly(x); }
    return sign(x) * (1.5707964 - 2.0 * asinPoly(f_sqrt(0.5 * (1.0 - a))));
}
fn f_acos(x: f32) -> f32 {
    let a = abs(x);
    if (a > 1.0) { return fail(); }
    if (a <= 0.5) { return 1.5707964 - asinPoly(x); }
    let y = 2.0 * asinPoly(f_sqrt(0.5 * (1.0 - a)));
    return select(y, 3.1415927 - y, x < 0.0);
}

// log(1 + x) - x for sqrt(0.5) <= 1 + x <= sqrt(2)
fn logPoly(x: f32) -> f32 {
    let z = x * x;
    return ((((((((7.0376836292e-2 * x - 1.1514610310e-1) * x + 1.1676998740e-1) * x - 1.2420140846e-1) * x
        + 1.4249322787e-1) * x - 1.6668057665e-1) * x + 2.0000714765e-1) * x - 2.4999993993e-1) * x
        + 3.3333331174e-1) * x * z - 0.5 * z;
}
// e and m with x = 2^e * (1 + m)
fn split(x: f32) -> vec2f {
    let e = exponent(x);
    if (x <= 0.0 || e == 0) { return vec2f(fail()); }
    let m = bitcast<f32>((bitcast<u32>(x) & 0x007fffffu) | 0x3f800000u);
    if (m > 1.4142135) { return vec2f(f32(e - 126), 0.5 * m - 1.0); }
    return vec2f(f32(e - 127), m - 1.0);
}
fn f_log(x: f32) -> f32 {
    let s = split(x);
    return ((logPoly(s.y) - s.x * 2.12194440e-4) + s.y) + s.x * 0.693359375;
}
fn f_log2(x: f32) -> f32 {
    let s = split(x);
    return s.x + (logPoly(s.y) + s.y) * 1.44269504;
}
fn f_log10(x: f32) -> f32 {
    let s = split(x);
    return s.x * 0.30078125 + (s.x * 2.48745663981e-4 + (logPoly(s.y) + s.y) * 0.43429448);
}
fn f_log1p(x: f32) -> f32 {
    if (x > -0.29 && x < 0.41) { return logPoly(x) + x; }
    return f_log(1.0 + x);
}

// exp(x) - 1 for |x| <= 0.5 * log(2)
fn expPoly(x: f32) -> f32 {
    return (((((1.9875691500e-4 * x + 1.3981999507e-3) * x + 8.3334519073e-3) * x + 4.1665795894e-2) * x
        + 1.6666665459e-1) * x + 5.0000001201e-1) * x * x + x;
}
fn f_exp(x: f32) -> f32 {
    if (x > 88.0) { return fail(); }
    if (x < -87.6) { return 0.0; }
    let n = floor(x * 1.44269504 + 0.5);
    return (1.0 + expPoly((x - n * 0.693359375) + n * 2.12194440e-4)) * pow2(i32(n));
}
fn f_expm1(x: f32) -> f32 {
    if (abs(x) < 0.34) { return expPoly(x); }
    return f_exp(x) - 1.0;
}

fn f_sinh(x: f32) -> f32 {
    if (abs(x) <= 1.0) {
        let z = x * x;
        return ((2.03721912945e-4 * z + 8.33028376239e-3) * z + 1.66667160211e-1) * z * x + x;
    }
    let e = f_exp(abs(x));
    return sign(x) * (0.5 * e - 0.5 / max(e, 1.0));
}
fn f_cosh(x: f32) -> f32 {
    let e = f_exp(abs(x));
    return 0.5 * e + 0.5 / max(e, 1.0);
}
fn f_tanh(x: f32) -> f32 {
    let a = abs(x);
    if (a > 9.5) { return sign(x); }
    if (a >= 0.625) { return sign(x) * (1.0 - 2.0 / (f_exp(2.0 * a) + 1.0)); }
    let z = x * x;
    return ((((-5.70498872745e-3 * z + 2.06390887954e-2) * z - 5.37397155531e-2) * z + 1.33314422036e-1) * z
        - 3.33332819422e-1) * z * x + x;
}
fn f_asinh(x: f32) -> f32 {
    let a = abs(x);
    if (a > 1e18) { return fail(); }
    return sign(x) * f_log1p(a + a * a / (1.0 + sqrt(a * a + 1.0)));
}
fn f_acosh(x: f32) -> f32 {
    if (x < 1.0 || x > 1e18) { return fail(); }
    let t = x - 1.0;
    return f_log1p(t + f_sqrt(t * (t + 2.0)));
}
fn f_atanh(x: f32) -> f32 {
    let a = abs(x);
    if (a >= 1.0) { return fail(); }
    return sign(x) * 0.5 * f_log1p(2.0 * a / (1.0 - a));
}

// For x >= 1, splitting x keeps the rounding error of x*x out of the exponential function
fn erfcTail(x: f32) -> f32 {
    if (x > 9.5) { return 0.0; }
    let t = 1.0 / (1.0 + 0.5 * x);
    let p = ((((((((0.17087277 * t - 0.82215223) * t + 1.48851587) * t - 1.13520398) * t + 0.27886807) * t
        - 0.18628806) * t + 0.09678418) * t + 0.37409196) * t + 1.00002368) * t - 1.26551223;
    let h = bitcast<f32>(bitcast<u32>(x) & 0xfffff000u);
    return t * f_exp(-h * h) * f_exp((h - x) * (h + x) + p);
}
fn f_erf(x: f32) -> f32 {
    if (abs(x) >= 1.0) { return sign(x) * (1.0 - erfcTail(abs(x))); }
    let z = x * x;
    return ((((((7.853861353153693e-5 * z - 8.010193625184903e-4) * z + 5.188327685732524e-3) * z
        - 2.685381193529856e-2) * z + 1.128358514861418e-1) * z - 3.761262582423300e-1) * z + 1.128379165726710) * x;
}
fn f_erfc(x: f32) -> f32 {
    if (x >= 1.0) { return erfcTail(x); }
    return 1.0 - f_erf(x);
}

fn f_pow(a: f32, b: f32) -> f32 {
    if (b == 0.0) { return 1.0; }
    if (a == 0.0) {
        if (b < 0.0) { return fail(); }
        return 0.0;
    }
    let whole = b == floor(b);
    if (whole && abs(b) <= 64.0) {
        var n = u32(abs(b));
        var p = a;
        var y = 1.0;
        loop {
            if ((n & 1u) == 1u) { y = mul(y, p); }
            n >>= 1u;
            if (n == 0u) { break; }
            p = mul(p, p);
        }
        if (b < 0.0) { return div(1.0, y); }
        return y;
    }
    if (a < 0.0 && !whole) { return fail(); }
    let y = f_exp(mul(b, f_log(abs(a))));
    return select(y, -y, a < 0.0 && 0.5 * b != floor(0.5 * b));
}

// Exact like fmod, a long division of the mantissas
fn f_rem(a: f32, b: f32) -> f32 {
    var e = exponent(a);
    let last = exponent(b);
    if (last < 30) { return fail(); }
    if (abs(a) < abs(b)) { return a; }
    var x = (bitcast<u32>(a) & 0x007fffffu) | 0x00800000u;
    let y = (bitcast<u32>(b) & 0x007fffffu) | 0x00800000u;
    for (; e > last; e--) {
        if (x >= y) { x -= y; }
        x <<= 1u;
    }
    if (x >= y) { x -= y; }
    return sign(a) * f32(x) * pow2(last - 150);
}
fn f_mod(a: f32, b: f32) -> f32 {
    if (b == 0.0) { return a; }
    let r = f_rem(a, b);
    return select(r, r + b, r != 0.0 && (r < 0.0) != (b < 0.0));
}

@compute @workgroup_size(256)
fn evaluate(@builtin(global_invocation_id) id: vec3u) {
    row = id.x;
    rows = data[0];
    if (row >= rows) { return; }
)wgsl";

/** \brief A number as WGSL, it must not overflow or vanish in single precision. */
static std::string Literal(float_type value)
{
    const float single = static_cast<float>(value);
    if (value != 0 && !std::isnormal(single))
        throw ParserError(ErrorContext(ecBACKEND_UNSUPPORTED, -1, Value(value).ToString()));
    return "bitcast<f32>(" + std::to_string(std::bit_cast<std::uint32_t>(single)) + "u)";
}

// RealProgram grants access to this template
template <class Jit> struct KernelGenerator;
template <> struct KernelGenerator<JitWebGpu>
{
    static WebGpuKernel Compile(const RPN &rpn, bool optimize, bool cse);
};

std::unique_ptr<IBatchProgram> JitWebGpu::CompileBatch(const RPN &rpn, bool optimize, bool cse) const
{
    // The variables are bound to other values
    return std::make_unique<WebGpuProgram>(m_device, KernelGenerator<JitWebGpu>::Compile(rpn.Clone(), optimize, cse));
}

WebGpuKernel KernelGenerator<JitWebGpu>::Compile(const RPN &rpn, bool optimize, bool cse)
{
    WebGpuKernel kernel;

    // The bytecode is a temporary copy. Variables get their own values, even if they were bound to the same one.
    struct Column
    {
        Value *value = nullptr;
        bool input = false;
        bool written = false;
    };
    std::map<std::string_view, Column> columns;
    Column *target = nullptr;
    for (const auto &token : rpn.GetData())
    {
        // The target precedes its right-hand side in the bytecode. In x=x+1,
        // the old x is an input until the entire statement has completed.
        if (token->GetCode() == cmNEWLINE && target)
        {
            target->written = true;
            target = nullptr;
        }
        auto *var = dynamic_cast<Variable *>(token.Get());
        if (!var)
            continue;
        auto &column = columns[var->GetIdent()];
        if (!column.value)
            column.value = kernel.variables.emplace_back(std::make_unique<Value>()).get();
        var->Bind(column.value);
        if (token->IsFlagSet(IToken::flTARGET))
            target = &column;
        else if (!column.written)
            column.input = true;
    }

    std::map<const float_type *, std::size_t> indices;
    for (const auto &[name, column] : columns)
    {
        if (!column.input)
            continue;
        indices.emplace(column.value->GetRealPtr(), kernel.names.size());
        kernel.names.emplace_back(name);
        kernel.inputs.push_back(column.value);
    }

    RealProgram program;
    std::vector<RealProgram::Statement> statements;
    if (program.BuildTree(rpn, statements) != RealProgram::TreeStatus::ready || !program.m_bPure)
        throw ParserError(ErrorContext(ecBACKEND_UNSUPPORTED));

    program.m_bCse = cse;
    for (auto &statement : statements)
    {
        if (program.HasCheck(statement.root))
            throw ParserError(ErrorContext(ecBACKEND_UNSUPPORTED));
        if (optimize)
            statement.root = program.Simplify(statement.root);
        if (program.m_nodes[statement.root].nDepth > RealProgram::MAX_DEPTH)
            throw ParserError(ErrorContext(ecBACKEND_UNSUPPORTED));
    }

    // Each assignment creates a new temporary. Later reads use that version.
    std::map<const float_type *, int> assigned;
    const auto temp = [](int n) { return "v" + std::to_string(n); };
    std::string &source = kernel.source;
    source = helpers;
    using Scope = std::set<int>;
    const auto emit = [&](auto &self, int n, Scope &scope, int nesting) -> std::string {
        // The limit of WGSL is 127, if and its block are counted separately
        if (nesting > 60)
            throw ParserError(ErrorContext(ecBACKEND_UNSUPPORTED));

        const std::string result = temp(n);
        if (!scope.insert(n).second)
            return result;

        const auto &node = program.m_nodes[n];
        const std::string a = node.nArgs > 0 ? self(self, node.arg[0], scope, nesting) : "";

        // Keep the untaken branch unevaluated. A temporary declared inside a branch
        // is only available to other nodes in that branch.
        if (node.eOp == roIF || node.eOp == roAND || node.eOp == roOR)
        {
            const auto branch = [&](const char *keyword, int child) {
                Scope local;
                source += keyword;
                source += " {\n";
                const std::string value = self(self, child, local, nesting + 1);
                source += "    " + result + " = " + value + ";\n    }\n";
            };
            source +=
                "    var " + result + " = " + a + ";\n    if (" + a + (node.eOp == roOR ? " == " : " != ") + "0.0)";
            branch("", node.arg[1]);
            if (node.eOp == roIF)
                branch("    else", node.arg[2]);
            return result;
        }

        const std::string b = node.nArgs > 1 ? self(self, node.arg[1], scope, nesting) : "";
        std::string expr;
        switch (node.eOp)
        {
        case roVALUE:
            if (const auto it = assigned.find(node.pVal); it != assigned.end())
                expr = temp(it->second);
            else if (node.pVar)
                expr = "load(" + std::to_string(indices.at(node.pVal)) + "u)";
            else
                expr = Literal(*node.pVal);
            break;
        case roADD: expr = "add(" + a + ", " + b + ")"; break;
        case roSUB: expr = "sub(" + a + ", " + b + ")"; break;
        case roMUL: expr = "mul(" + a + ", " + b + ")"; break;
        case roDIV: expr = "div(" + a + ", " + b + ")"; break;
        case roFUNCTION: expr = Function(rpn, node.pFun, a, b); break;
        default: throw ParserError(ErrorContext(ecBACKEND_UNSUPPORTED));
        }
        source += "    let " + result + " = " + expr + ";\n";
        return result;
    };
    Scope scope;
    for (const auto &statement : statements)
    {
        emit(emit, statement.root, scope, 1);
        if (statement.pTarget)
            assigned[statement.pTarget->GetRealPtr()] = statement.root;
    }

    const auto store = [&](int root) {
        const std::string column = std::to_string(kernel.outputs.size());
        source += "    data[data[1] + " + column + "u * rows + row] = select(bitcast<u32>(" + temp(root) + "), " +
                  WebGpuKernel::INVALID + ", bad);\n";
    };
    store(statements.back().root);
    for (const auto &[name, column] : columns)
    {
        const auto it = assigned.find(column.value->GetRealPtr());
        if (it == assigned.end())
            continue;
        kernel.outputs.emplace_back(name);
        kernel.targets.push_back(column.value);
        store(it->second);
    }
    source += "}\n";

    if (!kernel.cpu.Compile(rpn, nullptr, cse))
        throw ParserError(ErrorContext(ecBACKEND_UNSUPPORTED));
    return kernel;
}

} // namespace mup
