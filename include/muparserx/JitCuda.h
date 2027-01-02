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

#include <initializer_list>
#include <cstdint>
#include <memory>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace mup
{

class RPN;

/** \brief A CUDA kernel for a single real expression. Owns the kernel and its reusable device buffer.

    A program is independent of the parser after compilation. Use separate programs for concurrent calls.
  */
class CudaProgram
{
public:
    struct Input
    {
        std::string_view name;
        std::span<const double> values;
    };

    ~CudaProgram();
    CudaProgram(CudaProgram &&) noexcept;
    CudaProgram &operator=(CudaProgram &&) noexcept;

    /** \brief Evaluate one point per output element. Supply each variable once, in any order.
        All spans refer to host memory and must have the same size. Results are ready on return.
      */
    void Eval(std::span<const Input> inputs, std::span<double> results);
    void Eval(std::initializer_list<Input> inputs, std::span<double> results)
    {
        Eval(std::span<const Input>(inputs.begin(), inputs.size()), results);
    }

private:
    friend class JitCuda;
    CudaProgram(int device, const std::string &source, std::vector<std::string> names,
                std::span<const std::uint32_t> table = {}, unsigned operands = 0, unsigned terms = 0);

    struct Impl;
    std::unique_ptr<Impl> m_impl;
};

/** \brief Compiler for ParserXBase::CompileBatch. Select a CUDA device by ordinal, starting at zero. */
class JitCuda
{
public:
    explicit JitCuda(int device = 0)
        : m_device(device)
    {}

private:
    friend class ParserXBase;
    CudaProgram Compile(const RPN &rpn, bool optimize, bool cse) const;

    int m_device;
};

} // namespace mup
