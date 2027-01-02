#pragma once

// Copyright and license terms are in LICENSE.

#include <memory>
#include <span>

#include "muparserx/jit/Batch.h"

namespace mup
{

struct WebGpuDevice;
struct WebGpuKernel;

/** \brief An expression compiled for the GPU. \sa JitWebGpu */
class WebGpuProgram : public IBatchProgram
{
public:
    WebGpuProgram(std::shared_ptr<WebGpuDevice> device, WebGpuKernel &&kernel);
    ~WebGpuProgram();

    void Eval(std::span<const BatchInput> inputs, std::span<double> results,
              std::span<const BatchOutput> outputs) override;

private:
    struct Impl;
    std::unique_ptr<Impl> m_impl;
};

} // namespace mup
