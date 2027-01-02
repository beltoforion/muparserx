#pragma once

// Copyright and license terms are in LICENSE.

#include <cstdint>
#include <memory>
#include <span>
#include <string>
#include <vector>

#include "muparserx/jit/Batch.h"

namespace mup
{

/** \brief A CUDA kernel for real expressions and assignments. Owns the kernel and its reusable device buffer. */
class CudaProgram : public IBatchProgram
{
public:
    CudaProgram(int device, const std::string &source, std::vector<std::string> names,
                std::vector<std::string> outputs = {}, std::span<const std::uint32_t> table = {}, unsigned operands = 0,
                unsigned terms = 0);
    ~CudaProgram();
    CudaProgram(CudaProgram &&) noexcept;
    CudaProgram &operator=(CudaProgram &&) noexcept;

    void Eval(std::span<const BatchInput> inputs, std::span<double> results,
              std::span<const BatchOutput> outputs) override;
    void EvalColumns(std::span<const std::span<const double>> columns, std::size_t rows, std::span<double> results,
                     std::span<const std::span<double>> outputs = {});

private:
    struct Impl;
    std::unique_ptr<Impl> m_impl;
};

} // namespace mup
