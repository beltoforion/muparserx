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

#include <cstdint>
#include <initializer_list>
#include <memory>
#include <type_traits>
#include <vector>

#include <emscripten.h>

#include "muparserx/jit/JitWasm.h"

// clang-format off
EM_JS_DEPS(mup_jit, "$addFunction,$removeFunction,$wasmTable");

EM_JS(int, MupCreateFunction, (const unsigned char *pCode, int size), {
    try {
        const module = new WebAssembly.Module(HEAPU8.slice(pCode, pCode + size));
        const instance = new WebAssembly.Instance(module, {e: {m: wasmMemory, t: wasmTable}});
        return addFunction(instance.exports.f, 'di');
    } catch (e) {
        return 0;
    }
});

EM_JS(void, MupRemoveFunction, (int fun), { removeFunction(fun); });
// clang-format on

namespace mup
{

static_assert(std::is_same_v<float_type, double>, "WebAssembly does not support long double");

namespace
{

using bytes = std::vector<std::uint8_t>;

class Compiler : public IJitCompiler
{
public:
    int GetRegisterCount() const override { return NUM_REGISTERS; }

    void Load(int reg, const float_type *pVal) override
    {
        LoadMemory(pVal);
        Local(LOCAL_SET, reg);
    }

    void Store(int reg, float_type *pVal) override
    {
        Address(pVal);
        Local(LOCAL_GET, reg);
        Add({0x39, 3, 0}); // f64.store
    }

    void Calc(ERealOp op, int reg, int src) override
    {
        Local(LOCAL_GET, reg);
        Local(LOCAL_GET, src);
        Operation(op, reg);
    }

    void Calc(ERealOp op, int reg, const float_type *pVal) override
    {
        Local(LOCAL_GET, reg);
        LoadMemory(pVal);
        Operation(op, reg);
    }

    void Call(real_fun_type pFun, const float_type *const *pArg) override
    {
        Address(pArg);
        Address(reinterpret_cast<const void *>(pFun));
        Add({0x11, 0, 0}); // call_indirect
        Local(LOCAL_SET, 0);
    }

    int Jump(ECondition cond) override
    {
        if (cond != jcALWAYS)
        {
            Local(LOCAL_GET, 0);
            if (cond == jcNAN)
                Local(LOCAL_GET, 0);
            else
                Add({0x44, 0, 0, 0, 0, 0, 0, 0, 0});             // f64.const 0
            Add({(std::uint8_t)(cond == jcZERO ? 0x61 : 0x62)}); // f64.eq, f64.ne
        }

        Add({(std::uint8_t)(cond == jcALWAYS ? 0x0c : 0x0d)}); // br, br_if
        m_jumps.push_back({m_code.size(), m_targets, 0});
        return (int)m_jumps.size() - 1;
    }

    // Jumps only go forward: each of them leaves a block that starts at the beginning of the function
    // and ends at the target. The blocks are nested in the order of their targets.
    void SetJumpTarget(int jump) override
    {
        m_jumps[jump].target = m_targets++;
        Add({0x0b}); // end
    }

    void Return() override
    {
        Local(LOCAL_GET, 0);
        Add({0x0f});
    }

    std::shared_ptr<jit_fun_type> Finish() override
    {
        bytes body = {1, NUM_REGISTERS, 0x7c}; // Local variables of the type f64
        for (int i = 0; i < m_targets; ++i)
            body.insert(body.end(), {0x02, 0x40}); // block

        std::size_t pos = 0;
        for (const JumpInfo &jump : m_jumps)
        {
            body.insert(body.end(), m_code.begin() + pos, m_code.begin() + jump.pos);
            AddUnsigned(body, jump.target - jump.targetsBefore);
            pos = jump.pos;
        }
        body.insert(body.end(), m_code.begin() + pos, m_code.end());
        body.insert(body.end(), {0x00, 0x0b}); // unreachable, end

        bytes module = {0, 'a', 's', 'm', 1, 0, 0, 0};
        AddSection(module, 1, {1, 0x60, 1, 0x7f, 1, 0x7c});                                 // The type double(int)
        AddSection(module, 2, {2, 1, 'e', 1, 'm', 2, 0, 0, 1, 'e', 1, 't', 1, 0x70, 0, 0}); // Memory and table
        AddSection(module, 3, {1, 0});
        AddSection(module, 7, {1, 1, 'f', 0, 0});
        bytes code = {1};
        AddUnsigned(code, (std::uint32_t)body.size());
        code.insert(code.end(), body.begin(), body.end());
        AddSection(module, 10, code);

        const int fun = MupCreateFunction(module.data(), (int)module.size());
        if (fun == 0)
            return nullptr;

        return {reinterpret_cast<jit_fun_type *>(fun), [fun](jit_fun_type *) { MupRemoveFunction(fun); }};
    }

private:
    static constexpr int NUM_REGISTERS = 32;
    static constexpr std::uint8_t LOCAL_GET = 0x20, LOCAL_SET = 0x21;

    struct JumpInfo
    {
        std::size_t pos;   ///< Position of the missing block number in m_code
        int targetsBefore; ///< Number of blocks that ended before the jump
        int target;        ///< Number of the block to leave
    };

    static void AddUnsigned(bytes &code, std::uint32_t n)
    {
        for (; n >= 0x80; n >>= 7)
            code.push_back((std::uint8_t)(n | 0x80));
        code.push_back((std::uint8_t)n);
    }

    static void AddSection(bytes &module, std::uint8_t id, const bytes &content)
    {
        module.push_back(id);
        AddUnsigned(module, (std::uint32_t)content.size());
        module.insert(module.end(), content.begin(), content.end());
    }

    void Add(std::initializer_list<std::uint8_t> code) { m_code.insert(m_code.end(), code); }

    // The first parameter of the function is local variable 0
    void Local(std::uint8_t op, int reg) { Add({op, (std::uint8_t)(reg + 1)}); }

    /** \brief Push an address: i32.const with a signed LEB128 number. */
    void Address(const void *p)
    {
        Add({0x41});
        std::int32_t n = (std::int32_t) reinterpret_cast<std::uintptr_t>(p);
        for (;;)
        {
            const std::uint8_t low = n & 0x7f;
            n >>= 7;
            if ((n == 0 && !(low & 0x40)) || (n == -1 && (low & 0x40)))
            {
                Add({low});
                return;
            }
            Add({(std::uint8_t)(low | 0x80)});
        }
    }

    void LoadMemory(const float_type *pVal)
    {
        Address(pVal);
        Add({0x2b, 3, 0}); // f64.load
    }

    void Operation(ERealOp op, int reg)
    {
        Add({(std::uint8_t)(op == roADD ? 0xa0 : op == roSUB ? 0xa1 : op == roMUL ? 0xa2 : 0xa3)});
        Local(LOCAL_SET, reg);
    }

    bytes m_code;
    std::vector<JumpInfo> m_jumps;
    int m_targets = 0;
};

} // namespace

std::unique_ptr<IJitCompiler> JitWasm::CreateCompiler() const { return std::make_unique<Compiler>(); }

} // namespace mup
