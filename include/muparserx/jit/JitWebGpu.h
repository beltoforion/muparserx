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
#include <memory>
#include <span>
#include <string>

#include "../ErrorMessages.h"
#include "Batch.h"

namespace mup
{

class JitWebGpu;
class RPN;
struct WebGpuDevice;
struct WebGpuKernel;

/** \brief An expression compiled for the GPU. Calculates in single precision, this is all WebGPU offers.

    Points with an infinite, undefined or extremely large (> 8e37) intermediate result are calculated
    on the CPU in double precision, WebGPU does not guarantee correct results for them. This also applies to
    angles above 8192 in sin, cos and tan. Numbers below 1.2e-38 may become zero on the GPU.

    A program is independent of the parser after compilation. Use separate programs for concurrent calls.
  */
class WebGpuProgram
{
public:
    using Input = BatchInput<float>;
    using Output = BatchOutput<float>;

    ~WebGpuProgram();
    WebGpuProgram(WebGpuProgram &&) noexcept;
    WebGpuProgram &operator=(WebGpuProgram &&) noexcept;

    /** \brief Evaluate one point per result. Supply variables read before their first assignment.
        Results contain the last statement. Optionally receive the final values of assigned variables.
        Inputs have one value per point or a single value for all points. An output may use the memory of an input
        with the same size but must not overlap it partially. Results are ready on return.
      */
    void Eval(std::span<const Input> inputs, std::span<float> results, std::span<const Output> outputs = {});
    void Eval(std::initializer_list<Input> inputs, std::span<float> results, std::initializer_list<Output> outputs = {})
    {
        Eval({inputs.begin(), inputs.size()}, results, {outputs.begin(), outputs.size()});
    }

private:
    friend class ParserXBase;
    friend class JitWebGpu;
    WebGpuProgram(std::shared_ptr<WebGpuDevice> device, WebGpuKernel &&kernel);
    void SetMessages(std::span<const ErrorMessage> messages) { m_messages = messages; }

    struct Impl;
    std::span<const ErrorMessage> m_messages;
    std::unique_ptr<Impl> m_impl;
};

/** \brief WebGPU compiler for ParserXBase::CompileBatch.

    Deliberately not an IJit: Eval and EvalFloat calculate with double, the GPU can not replace them.
    Reuse the object for several expressions, opening the GPU takes longer than compiling.
  */
class JitWebGpu
{
public:
    JitWebGpu();

    /** \brief Name of the GPU. This may be a software implementation if there is no GPU. */
    std::string GetAdapterName() const;

private:
    friend class ParserXBase;
    WebGpuProgram Compile(const RPN &rpn, bool optimize, bool cse) const;

    std::shared_ptr<WebGpuDevice> m_device; ///< Opened when it is needed for the first time
};

} // namespace mup
