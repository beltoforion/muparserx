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

#include <memory>
#include <string>

#include "IJit.h"

namespace mup
{

struct WebGpuDevice;

/** \brief Calculates batches on any GPU, also in a browser.

    WebGPU offers only float, about 7 digits: the GPU converts all numbers and calculates in single precision,
    although the columns contain double. Single points are calculated from the bytecode in double precision.

    Points with an infinite, undefined or extremely large (> 8e37) intermediate result are calculated
    on the CPU in double precision, WebGPU does not guarantee correct results for them. This also applies to
    angles above 8192 in sin, cos and tan and to inputs float can not represent, i.e. 1e-40. Intermediate
    results below 1.2e-38 may become zero on the GPU.

    Reuse the object for several expressions, opening the GPU takes longer than compiling. Link muparserx::webgpu.

  \code
    const JitWebGpu gpu;
    Program f = p.Compile("a*sin(x)", gpu);
  \endcode
  */
class JitWebGpu : public IJit
{
public:
    JitWebGpu();

    const char *GetName() const override { return "WebGPU"; }
    std::unique_ptr<IJit> Clone() const override { return std::make_unique<JitWebGpu>(*this); }
    std::unique_ptr<IBatchProgram> CompileBatch(const RPN &rpn, bool optimize, bool cse) const override;

    /** \brief Name of the GPU. This may be a software implementation if there is no GPU. */
    std::string GetAdapterName() const;

private:
    std::shared_ptr<WebGpuDevice> m_device; ///< Opened when it is needed for the first time, shared by all copies
};

} // namespace mup
