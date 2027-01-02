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

#include <cuda.h>
#include <nvrtc.h>

#include <algorithm>
#include <limits>
#include <stdexcept>
#include <utility>

namespace mup
{

static void Check(CUresult status)
{
    if (status != CUDA_SUCCESS)
    {
        const char *description = nullptr;
        cuGetErrorString(status, &description);
        throw std::runtime_error(std::string("CUDA: ") + (description ? description : std::to_string(status)));
    }
}

static void Check(nvrtcResult status)
{
    if (status != NVRTC_SUCCESS)
        throw std::runtime_error(std::string("NVRTC: ") + nvrtcGetErrorString(status));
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
        throw std::runtime_error("NVRTC does not support this GPU");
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
        throw std::runtime_error(std::string("NVRTC: ") + nvrtcGetErrorString(status) + "\n" + log);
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
    std::size_t capacity = 0;
    std::vector<std::string> names;

    ~Impl()
    {
        if (!context)
            return;
        if (cuCtxPushCurrent(context) == CUDA_SUCCESS)
        {
            if (data)
                cuMemFree(data);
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

CudaProgram::CudaProgram(int device, const std::string &source, std::vector<std::string> names)
    : m_impl(std::make_unique<Impl>())
{
    Impl &gpu = *m_impl;
    gpu.names = std::move(names);
    Check(cuInit(0));
    Check(cuDeviceGet(&gpu.device, device));
    const auto ptx = CompilePtx(gpu.device, source);
    Check(cuDevicePrimaryCtxRetain(&gpu.context, gpu.device));
    const ScopedCudaContext current(gpu.context);
    Check(cuModuleLoadData(&gpu.module, ptx.data()));
    Check(cuModuleGetFunction(&gpu.function, gpu.module, "evaluate"));
}

CudaProgram::~CudaProgram() = default;
CudaProgram::CudaProgram(CudaProgram &&) noexcept = default;
CudaProgram &CudaProgram::operator=(CudaProgram &&) noexcept = default;

void CudaProgram::Eval(std::span<const Input> inputs, std::span<double> results)
{
    if (!m_impl)
        throw std::logic_error("Empty CUDA program");
    Impl &gpu = *m_impl;
    if (inputs.size() != gpu.names.size())
        throw std::invalid_argument("Wrong number of CUDA inputs");

    // Names are sorted at compilation. Check the entire batch before touching device memory.
    std::vector<const Input *> columns(inputs.size());
    for (const Input &input : inputs)
    {
        const auto it = std::lower_bound(gpu.names.begin(), gpu.names.end(), input.name);
        if (it == gpu.names.end() || *it != input.name)
            throw std::invalid_argument("Unknown CUDA input: " + std::string(input.name));
        auto &column = columns[it - gpu.names.begin()];
        if (column)
            throw std::invalid_argument("Duplicate CUDA input: " + *it);
        if (input.values.size() != results.size())
            throw std::invalid_argument("Wrong size of CUDA input: " + *it);
        column = &input;
    }
    if (results.empty())
        return;

    constexpr unsigned threads = 256;
    const std::size_t blocks = 1 + (results.size() - 1) / threads;
    if (results.size() > (std::numeric_limits<std::size_t>::max)() / sizeof(double) / (columns.size() + 1) ||
        blocks > (std::numeric_limits<int>::max)())
        throw std::length_error("CUDA batch too large");

    const ScopedCudaContext current(gpu.context);
    const std::size_t bytes = results.size_bytes();
    gpu.Reserve((columns.size() + 1) * bytes);
    for (std::size_t j = 0; j < columns.size(); ++j)
        Check(cuMemcpyHtoD(gpu.data + j * bytes, columns[j]->values.data(), bytes));

    unsigned long long count = results.size();
    void *args[] = {&gpu.data, &count};
    Check(cuLaunchKernel(gpu.function, static_cast<unsigned>(blocks), 1, 1, threads, 1, 1, 0, nullptr, args, nullptr));
    Check(cuMemcpyDtoH(results.data(), gpu.data + columns.size() * bytes, bytes));
}

} // namespace mup
