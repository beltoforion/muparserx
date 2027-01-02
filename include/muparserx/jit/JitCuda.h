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

#include <cstdint>
#include <initializer_list>
#include <memory>
#include <span>
#include <string>
#include <vector>

#include "../ErrorMessages.h"
#include "Batch.h"
#include "IJit.h"

namespace mup
{

class JitCuda;
class RPN;
template <class Jit> struct KernelGenerator;

/** \brief A CUDA kernel for real expressions and assignments. Owns the kernel and its reusable device buffer.

    A program is independent of the parser after compilation. Use separate programs for concurrent calls.
  */
class CudaProgram
{
public:
    using Input = BatchInput<double>;
    using Output = BatchOutput<double>;

    ~CudaProgram();
    CudaProgram(CudaProgram &&) noexcept;
    CudaProgram &operator=(CudaProgram &&) noexcept;

    /** \brief Evaluate one point per result. Supply variables read before their first assignment.
        Results contain the last statement. Optionally receive the final values of assigned variables.
        Inputs have one value per point or a single value for all points. All columns refer to host memory.
        Results are ready on return.
      */
    void Eval(std::span<const Input> inputs, std::span<double> results, std::span<const Output> outputs = {});
    void Eval(std::initializer_list<Input> inputs, std::span<double> results,
              std::initializer_list<Output> outputs = {})
    {
        Eval({inputs.begin(), inputs.size()}, results, {outputs.begin(), outputs.size()});
    }

private:
    friend class ParserXBase;
    friend class JitCuda;
    friend struct KernelGenerator<JitCuda>;
    void SetMessages(std::span<const ErrorMessage> messages) { m_messages = messages; }
    std::span<const ErrorMessage> m_messages;
    CudaProgram(int device, const std::string &source, std::vector<std::string> names,
                std::vector<std::string> outputs = {}, std::span<const std::uint32_t> table = {}, unsigned operands = 0,
                unsigned terms = 0);
    void EvalColumns(std::span<const std::span<const double>> columns, std::size_t rows, std::span<double> results,
                     std::span<const std::span<double>> outputs = {});

    struct Impl;
    std::unique_ptr<Impl> m_impl;
};

/** \brief CUDA compiler for ParserOptions::jit and ParserXBase::CompileBatch. */
class JitCuda : public IJit
{
public:
    explicit JitCuda(int device = 0)
        : m_device(device)
    {}

    std::unique_ptr<IJitProgram> CompileExpression(const RPN &rpn, bool cse) const override;

private:
    friend class ParserXBase;
    friend struct KernelGenerator<JitCuda>;
    struct Scalar;
    CudaProgram Compile(const RPN &rpn, bool optimize, bool cse, Scalar *scalar = nullptr) const;

    int m_device;
};

} // namespace mup
