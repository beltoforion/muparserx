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
#include "muparserx/Error.h"

#include <cuda.h>
#include <nvrtc.h>

#include <algorithm>
#include <limits>
#include <utility>

namespace mup
{

static void Check(CUresult status)
{
    if (status != CUDA_SUCCESS)
    {
        const char *description = nullptr;
        cuGetErrorString(status, &description);
        throw ParserError(ErrorContext(ecCUDA_DRIVER, -1, description ? description : std::to_string(status)));
    }
}

static void Check(nvrtcResult status)
{
    if (status != NVRTC_SUCCESS)
        throw ParserError(ErrorContext(ecCUDA_COMPILER, -1, nvrtcGetErrorString(status)));
}

// Use the best virtual architecture supported by both NVRTC and the selected device.
static std::string Architecture(CUdevice device)
{
    int major, minor, count;
    Check(cuDeviceGetAttribute(&major, CU_DEVICE_ATTRIBUTE_COMPUTE_CAPABILITY_MAJOR, device));
    Check(cuDeviceGetAttribute(&minor, CU_DEVICE_ATTRIBUTE_COMPUTE_CAPABILITY_MINOR, device));
    Check(nvrtcGetNumSupportedArchs(&count));
    std::vector<int> archs(count);
    Check(nvrtcGetSupportedArchs(archs.data()));
    const auto it = std::upper_bound(archs.begin(), archs.end(), 10 * major + minor);
    if (it == archs.begin())
        throw ParserError(ErrorContext(ecCUDA_ARCH));
    return "--gpu-architecture=compute_" + std::to_string(*(it - 1));
}

static std::vector<char> CompilePtx(CUdevice device, const std::string &source)
{
    const std::string arch = Architecture(device);
    const char *options[] = {arch.c_str(), "--fmad=false"};
    struct Program
    {
        nvrtcProgram handle = nullptr;
        ~Program()
        {
            if (handle)
                nvrtcDestroyProgram(&handle);
        }
    } program;

    Check(nvrtcCreateProgram(&program.handle, source.c_str(), "expression.cu", 0, nullptr, nullptr));
    std::size_t size;
    const nvrtcResult status = nvrtcCompileProgram(program.handle, 2, options);
    if (status != NVRTC_SUCCESS)
    {
        Check(nvrtcGetProgramLogSize(program.handle, &size));
        std::string log(size, '\0');
        Check(nvrtcGetProgramLog(program.handle, log.data()));
        throw ParserError(
            ErrorContext(ecCUDA_COMPILER, -1, std::string(nvrtcGetErrorString(status)) + "\n" + log.c_str()));
    }
    Check(nvrtcGetPTXSize(program.handle, &size));
    std::vector<char> ptx(size);
    Check(nvrtcGetPTX(program.handle, ptx.data()));
    return ptx;
}

// Leave the caller's current context untouched, including on exceptions.
struct ScopedCudaContext
{
    explicit ScopedCudaContext(CUcontext context) { Check(cuCtxPushCurrent(context)); }
    ~ScopedCudaContext()
    {
        CUcontext context;
        cuCtxPopCurrent(&context);
    }
};

struct CudaProgram::Impl
{
    CUdevice device{};
    CUcontext context = nullptr;
    CUmodule module = nullptr;
    CUfunction function = nullptr;
    CUdeviceptr data = 0;
    CUdeviceptr table = 0;
    CUfunction prepare = nullptr;
    CUfunction multiply = nullptr;
    unsigned operands = 0;
    unsigned terms = 0;
    std::size_t capacity = 0;
    std::vector<std::string> names, outputs;
    std::vector<double> packed;

    ~Impl()
    {
        if (!context)
            return;
        if (cuCtxPushCurrent(context) == CUDA_SUCCESS)
        {
            if (data)
                cuMemFree(data);
            if (table)
                cuMemFree(table);
            if (module)
                cuModuleUnload(module);
            CUcontext popped;
            cuCtxPopCurrent(&popped);
        }
        cuDevicePrimaryCtxRelease(device);
    }

    void Reserve(std::size_t size)
    {
        if (size <= capacity)
            return;
        if (data)
        {
            Check(cuMemFree(data));
            data = 0;
            capacity = 0;
        }
        Check(cuMemAlloc(&data, size));
        capacity = size;
    }
};

CudaProgram::CudaProgram(int device, const std::string &source, std::vector<std::string> names,
                         std::vector<std::string> outputs, std::span<const std::uint32_t> table, unsigned operands,
                         unsigned terms)
    : m_impl(std::make_unique<Impl>())
{
    Impl &gpu = *m_impl;
    gpu.names = std::move(names);
    gpu.outputs = std::move(outputs);
    Check(cuInit(0));
    Check(cuDeviceGet(&gpu.device, device));
    const auto ptx = CompilePtx(gpu.device, source);
    Check(cuDevicePrimaryCtxRetain(&gpu.context, gpu.device));
    const ScopedCudaContext current(gpu.context);
    Check(cuModuleLoadData(&gpu.module, ptx.data()));
    Check(cuModuleGetFunction(&gpu.function, gpu.module, "evaluate"));
    if (!table.empty())
    {
        Check(cuMemAlloc(&gpu.table, table.size_bytes()));
        Check(cuMemcpyHtoD(gpu.table, table.data(), table.size_bytes()));
        Check(cuModuleGetFunction(&gpu.prepare, gpu.module, "prepare"));
        Check(cuModuleGetFunction(&gpu.multiply, gpu.module, "multiply"));
        gpu.operands = operands;
        gpu.terms = terms;
    }
}

CudaProgram::~CudaProgram() = default;
CudaProgram::CudaProgram(CudaProgram &&) noexcept = default;
CudaProgram &CudaProgram::operator=(CudaProgram &&) noexcept = default;

void CudaProgram::Eval(std::span<const Input> inputs, std::span<double> results, std::span<const Output> outputs)
try
{
    if (!m_impl)
        throw ParserError(ErrorContext(ecCUDA_EMPTY));
    Impl &gpu = *m_impl;
    if (inputs.size() != gpu.names.size())
        throw ParserError(ErrorContext(ecCUDA_COLUMN_COUNT));

    // Validate all columns before writing anything, including for empty batches.
    const auto bind = [&](const auto &names, auto supplied, auto &columns) {
        std::vector<bool> provided(names.size());
        for (std::size_t i = 0; i < supplied.size(); ++i)
        {
            const auto &column = supplied[i];
            const auto it = i < names.size() && names[i] == column.name
                                ? names.begin() + i
                                : std::lower_bound(names.begin(), names.end(), column.name);
            if (it == names.end() || *it != column.name)
                throw ParserError(ErrorContext(ecCUDA_UNKNOWN_COLUMN, -1, std::string(column.name)));
            const auto index = it - names.begin();
            if (provided[index])
                throw ParserError(ErrorContext(ecCUDA_DUPLICATE_COLUMN, -1, *it));
            if (column.values.size() != results.size())
                throw ParserError(ErrorContext(ecCUDA_COLUMN_SIZE, -1, *it));
            provided[index] = true;
            columns[index] = column.values.data();
        }
    };
    std::vector<const double *> columns(inputs.size());
    std::vector<double *> targets(gpu.outputs.size());
    bind(gpu.names, inputs, columns);
    bind(gpu.outputs, outputs, targets);
    if (!results.empty())
        EvalColumns(columns, results.size(), results, targets);
}
catch (ParserError &error)
{
    error.SetMessages(m_messages);
    throw;
}
catch (const std::bad_alloc &)
{
    ParserError error{ErrorContext(ecOUT_OF_MEMORY)};
    error.SetMessages(m_messages);
    throw error;
}

void CudaProgram::EvalColumns(std::span<const double *const> columns, std::size_t rows, std::span<double> results,
                              std::span<double *const> outputs)
{
    Impl &gpu = *m_impl;
    constexpr unsigned threads = 256;
    const std::size_t blocks = 1 + (rows - 1) / threads;
    const std::size_t scratch = std::size_t(gpu.operands) + gpu.terms;
    if (scratch > (std::numeric_limits<std::size_t>::max)() / sizeof(double))
        throw ParserError(ErrorContext(ecCUDA_TOO_LARGE));
    // Process a tile of rows at a time, keeping intermediate storage within
    // 128 MiB (or one row) and the y dimension within the CUDA grid limit.
    constexpr std::size_t budget = 128 * 1024 * 1024 / sizeof(double);
    const auto tile = scratch ? std::min<std::size_t>({rows, 65535, std::max<std::size_t>(1, budget / scratch)}) : 0;
    const auto extra = tile * scratch;
    if (rows > ((std::numeric_limits<std::size_t>::max)() / sizeof(double) - extra) /
                   (columns.size() + 1 + gpu.outputs.size()) ||
        blocks > (std::numeric_limits<int>::max)())
        throw ParserError(ErrorContext(ecCUDA_TOO_LARGE));

    const ScopedCudaContext current(gpu.context);
    const std::size_t bytes = rows * sizeof(double);
    gpu.Reserve((columns.size() + 1 + gpu.outputs.size()) * bytes + extra * sizeof(double));
    const auto packSize = std::min<std::size_t>(columns.size(), 32 * 1024 * 1024 / bytes);
    if (rows == 1 && !columns.empty())
    {
        gpu.packed.resize(columns.size());
        std::transform(columns.begin(), columns.end(), gpu.packed.begin(), [](const double *p) { return *p; });
        Check(cuMemcpyHtoD(gpu.data, gpu.packed.data(), columns.size() * bytes));
    }
    else if (packSize > 16)
    {
        // Avoid a separate driver call for each of thousands of small columns.
        gpu.packed.resize(packSize * rows);
        for (std::size_t j = 0; j < columns.size(); j += packSize)
        {
            const auto width = std::min(packSize, columns.size() - j);
            auto dest = gpu.packed.begin();
            for (std::size_t k = j; k < j + width; ++k)
                dest = std::copy_n(columns[k], rows, dest);
            Check(cuMemcpyHtoD(gpu.data + j * bytes, gpu.packed.data(), width * bytes));
        }
    }
    else
    {
        for (std::size_t j = 0; j < columns.size(); ++j)
            Check(cuMemcpyHtoD(gpu.data + j * bytes, columns[j], bytes));
    }

    unsigned long long count = rows;
    if (gpu.table)
    {
        // Kernel boundaries synchronize the three stages across all blocks.
        for (unsigned long long base = 0; base < count; base += tile)
        {
            const unsigned rows = static_cast<unsigned>(std::min<unsigned long long>(count - base, tile));
            void *args[] = {&gpu.data, &count, &gpu.table, &base};
            void *sumArgs[] = {&gpu.data, &count, &base};
            const auto launch = [&](CUfunction fn, unsigned n, unsigned width, void **params) {
                Check(cuLaunchKernel(fn, 1 + (n - 1) / width, rows, 1, width, 1, 1, 0, nullptr, params, nullptr));
            };
            launch(gpu.prepare, gpu.operands, threads, args);
            launch(gpu.multiply, gpu.terms, threads, args);
            launch(gpu.function, 1, 1, sumArgs);
        }
    }
    else
    {
        void *args[] = {&gpu.data, &count};
        Check(cuLaunchKernel(gpu.function, static_cast<unsigned>(blocks), 1, 1, threads, 1, 1, 0, nullptr, args,
                             nullptr));
    }
    // The scalar JIT requests all assignments and the result in one contiguous transfer.
    const auto first = gpu.data + columns.size() * bytes;
    Check(cuMemcpyDtoH(results.data(), first, results.size_bytes()));
    for (std::size_t j = 0; j < outputs.size(); ++j)
        if (outputs[j])
            Check(cuMemcpyDtoH(outputs[j], first + (j + 1) * bytes, bytes));
}

} // namespace mup
