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
#include "../BindColumns.h"
#include "WebGpuKernel.h"
#include "WebGpuProgram.h"

#include <webgpu/webgpu.h>

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <limits>
#include <mutex>
#include <thread>

namespace mup
{

template <auto RELEASE> struct Releaser
{
    template <class T> void operator()(T *p) const { RELEASE(p); }
};
template <class T, auto RELEASE> using Handle = std::unique_ptr<std::remove_pointer_t<T>, Releaser<RELEASE>>;
using Buffer = Handle<WGPUBuffer, wgpuBufferRelease>;

static WGPUStringView ToView(std::string_view s) { return {s.data(), s.size()}; }
static std::string ToString(WGPUStringView s)
{
    if (!s.data)
        return {};
    return s.length == WGPU_STRLEN ? std::string(s.data) : std::string(s.data, s.length);
}

// The GPU with everything required for using it. Shared by all programs of a JitWebGpu.
struct WebGpuDevice
{
    std::mutex mutex; ///< Dawn is not thread safe
    Handle<WGPUInstance, wgpuInstanceRelease> instance;
    Handle<WGPUAdapter, wgpuAdapterRelease> adapter;
    Handle<WGPUDevice, wgpuDeviceRelease> device;
    Handle<WGPUQueue, wgpuQueueRelease> queue;

    /** \brief Start an asynchronous operation and wait for its callback.
          \param start Receives the structure for the callback
          \param callback Called with the arguments of the callback
      */
    template <class Info, class... Args, class Start, class Callback> void Wait(Start start, Callback callback)
    {
        struct State
        {
            Callback &callback;
            bool done = false;
        } state{callback};

        Info info = {};
        info.mode = WGPUCallbackMode_AllowProcessEvents;
        info.userdata1 = &state;
        info.callback = [](Args... args, void *p, void *) {
            auto *const pState = static_cast<State *>(p);
            pState->callback(args...);
            pState->done = true;
        };
        const WGPUFuture future = start(info);

#ifdef __EMSCRIPTEN__
        // Returns to the browser until the operation is completed, this requires JSPI
        WGPUFutureWaitInfo wait = {};
        wait.future = future;
        if (wgpuInstanceWaitAny(instance.get(), 1, &wait, UINT64_MAX) != WGPUWaitStatus_Success || !state.done)
            throw ParserError(ErrorContext(ecGPU_DRIVER, -1, "Link the program with -sJSPI"));
#else
        // wgpuInstanceWaitAny is not implemented by wgpu-native
        (void)future;
        for (wgpuInstanceProcessEvents(instance.get()); !state.done; wgpuInstanceProcessEvents(instance.get()))
            std::this_thread::yield();
#endif
    }

    void Open()
    {
        if (queue)
            return;

        WGPUInstanceDescriptor descriptor = {};
#ifdef __EMSCRIPTEN__
        const auto feature = WGPUInstanceFeatureName_TimedWaitAny;
        descriptor.requiredFeatureCount = 1;
        descriptor.requiredFeatures = &feature;
#endif
        instance.reset(wgpuCreateInstance(&descriptor));
        if (!instance)
            throw ParserError(ErrorContext(ecGPU_DRIVER, -1, "wgpuCreateInstance"));

        std::string error;
        WGPURequestAdapterOptions options = {};
        options.powerPreference = WGPUPowerPreference_HighPerformance;
        Wait<WGPURequestAdapterCallbackInfo, WGPURequestAdapterStatus, WGPUAdapter, WGPUStringView>(
            [&](const auto &info) { return wgpuInstanceRequestAdapter(instance.get(), &options, info); },
            [&](WGPURequestAdapterStatus, WGPUAdapter result, WGPUStringView message) {
                adapter.reset(result);
                error = ToString(message);
            });
        if (!adapter)
            throw ParserError(ErrorContext(ecGPU_DRIVER, -1, error.empty() ? "No adapter" : error));

        // The default limits are sufficient, every implementation supports them
        Wait<WGPURequestDeviceCallbackInfo, WGPURequestDeviceStatus, WGPUDevice, WGPUStringView>(
            [&](const auto &info) { return wgpuAdapterRequestDevice(adapter.get(), nullptr, info); },
            [&](WGPURequestDeviceStatus, WGPUDevice result, WGPUStringView message) {
                device.reset(result);
                error = ToString(message);
            });
        if (!device)
            throw ParserError(ErrorContext(ecGPU_DRIVER, -1, error.empty() ? "No device" : error));
        queue.reset(wgpuDeviceGetQueue(device.get()));
    }

    /** \brief Call a function, an error of the GPU is thrown as a ParserError with the given code. */
    template <class F> void Check(EErrorCodes code, F function)
    {
        constexpr WGPUErrorFilter filters[] = {WGPUErrorFilter_Validation, WGPUErrorFilter_OutOfMemory};
        for (const auto filter : filters)
            wgpuDevicePushErrorScope(device.get(), filter);
        function();

        std::string error;
        for (std::size_t i = 0; i < std::size(filters); ++i)
        {
            Wait<WGPUPopErrorScopeCallbackInfo, WGPUPopErrorScopeStatus, WGPUErrorType, WGPUStringView>(
                [&](const auto &info) { return wgpuDevicePopErrorScope(device.get(), info); },
                [&](WGPUPopErrorScopeStatus status, WGPUErrorType type, WGPUStringView message) {
                    if (error.empty() && (status != WGPUPopErrorScopeStatus_Success || type != WGPUErrorType_NoError))
                        error = message.length ? ToString(message) : "Device lost";
                });
        }
        if (!error.empty())
            throw ParserError(ErrorContext(code, -1, error));
    }
};

constexpr std::size_t BLOCK_SIZE = 1024;

/** \brief Convert a column. Numbers vanishing in single precision become infinite, the CPU calculates these points. */
static float *ToFloat(std::span<const double> column, float *dest)
{
    // Transfers take most of the time. The compiler must be able to vectorize both loops, the third one is rare.
    constexpr double smallest = (std::numeric_limits<float>::min)();
    constexpr auto limit = std::bit_cast<std::uint64_t>(smallest);
    for (std::size_t first = 0; first < column.size(); first += BLOCK_SIZE)
    {
        const auto block = column.subspan(first, std::min(BLOCK_SIZE, column.size() - first));
        for (std::size_t i = 0; i < block.size(); ++i)
            dest[i] = static_cast<float>(block[i]);

        // The highest bit is set for 0 < |x| < smallest
        std::uint64_t lost = 0;
        for (const double value : block)
        {
            const std::uint64_t bits = (std::bit_cast<std::uint64_t>(value) & (UINT64_MAX >> 1)) - 1;
            lost |= (bits - (limit - 1)) & ~bits;
        }
        for (std::size_t i = 0; lost >> 63 && i < block.size(); ++i)
        {
            if (block[i] != 0 && std::abs(block[i]) < smallest)
                dest[i] = std::numeric_limits<float>::infinity();
        }
        dest += block.size();
    }
    return dest;
}

/** \brief Returns true if all values are finite. */
static bool IsFinite(std::span<const float> values)
{
    unsigned invalid = 0;
    for (const float value : values)
        invalid |= !(std::abs(value) <= (std::numeric_limits<float>::max)());
    return invalid == 0;
}

struct WebGpuProgram::Impl
{
    // Default limits of WebGPU: 128 MiB for a buffer, 256 threads for a group and 65535 groups.
    // The rows are divided into parts: the CPU copies one of them while the GPU calculates another one.
    static constexpr std::size_t MAX_SIZE = 128 * 1024 * 1024 / sizeof(float);
    static constexpr std::size_t MAX_ROWS = 1 << 18;
    static constexpr std::size_t GROUP_SIZE = 256;

    /** \brief The memory for one part of the rows. */
    struct Part
    {
        Buffer data; ///< Used by the kernel, which can not access memory visible to the CPU
        Buffer upload;
        Buffer download;
        Handle<WGPUBindGroup, wgpuBindGroupRelease> bindings;
        std::size_t inputCapacity = 0;
        std::size_t resultCapacity = 0;
    };

    std::shared_ptr<WebGpuDevice> gpu;
    WebGpuKernel kernel;
    Handle<WGPUComputePipeline, wgpuComputePipelineRelease> pipeline;
    std::array<Part, 2> parts;

    Impl(std::shared_ptr<WebGpuDevice> device, WebGpuKernel &&source)
        : gpu(std::move(device))
        , kernel(std::move(source))
    {}

    ~Impl()
    {
        // Other programs may use the GPU at the same time
        const std::scoped_lock lock(gpu->mutex);
        parts = {};
        pipeline.reset();
    }

    void CreatePipeline()
    {
        WGPUShaderSourceWGSL source = {};
        source.chain.sType = WGPUSType_ShaderSourceWGSL;
        source.code = ToView(kernel.source);
        WGPUShaderModuleDescriptor descriptor = {};
        descriptor.nextInChain = &source.chain;
        const Handle<WGPUShaderModule, wgpuShaderModuleRelease> shader(
            wgpuDeviceCreateShaderModule(gpu->device.get(), &descriptor));

        WGPUComputePipelineDescriptor compute = {};
        compute.compute.module = shader.get();
        compute.compute.entryPoint = ToView("evaluate");
        pipeline.reset(wgpuDeviceCreateComputePipeline(gpu->device.get(), &compute));
    }

    /** \brief Number of elements in front of the values, see WebGpuKernel. */
    std::size_t HeaderSize() const { return 2 + 2 * kernel.names.size(); }

    Buffer CreateBuffer(std::size_t size, WGPUBufferUsage usage)
    {
        WGPUBufferDescriptor descriptor = {};
        descriptor.size = size * sizeof(float);
        descriptor.usage = usage;
        return Buffer(wgpuDeviceCreateBuffer(gpu->device.get(), &descriptor));
    }

    void Reserve(Part &part, std::size_t inputs, std::size_t results)
    {
        auto &[data, upload, download, bindings, inputCapacity, resultCapacity] = part;
        if (inputs <= inputCapacity && results <= resultCapacity)
            return;

        // Keep the larger size of both if possible, calls with columns and single values may alternate
        if ((std::max)(inputs, inputCapacity) + (std::max)(results, resultCapacity) <= MAX_SIZE)
        {
            inputs = (std::max)(inputs, inputCapacity);
            results = (std::max)(results, resultCapacity);
        }
        inputCapacity = resultCapacity = 0;
        gpu->Check(ecGPU_DRIVER, [&] {
            data = CreateBuffer(inputs + results,
                                WGPUBufferUsage_Storage | WGPUBufferUsage_CopyDst | WGPUBufferUsage_CopySrc);
            upload = CreateBuffer(inputs, WGPUBufferUsage_MapWrite | WGPUBufferUsage_CopySrc);
            download = CreateBuffer(results, WGPUBufferUsage_MapRead | WGPUBufferUsage_CopyDst);

            const Handle<WGPUBindGroupLayout, wgpuBindGroupLayoutRelease> layout(
                wgpuComputePipelineGetBindGroupLayout(pipeline.get(), 0));
            WGPUBindGroupEntry entry = {};
            entry.buffer = data.get();
            entry.size = WGPU_WHOLE_SIZE;
            WGPUBindGroupDescriptor descriptor = {};
            descriptor.layout = layout.get();
            descriptor.entryCount = 1;
            descriptor.entries = &entry;
            bindings.reset(wgpuDeviceCreateBindGroup(gpu->device.get(), &descriptor));
        });
        inputCapacity = inputs;
        resultCapacity = results;
    }

    /** \brief Access a buffer until the returned object is destroyed. */
    std::unique_ptr<WGPUBufferImpl, Releaser<wgpuBufferUnmap>> Map(const Buffer &buffer, WGPUMapMode mode,
                                                                   std::size_t bytes)
    {
        std::string error = "wgpuBufferMapAsync";
        bool success = false;
        gpu->Wait<WGPUBufferMapCallbackInfo, WGPUMapAsyncStatus, WGPUStringView>(
            [&](const auto &info) { return wgpuBufferMapAsync(buffer.get(), mode, 0, bytes, info); },
            [&](WGPUMapAsyncStatus status, WGPUStringView message) {
                success = status == WGPUMapAsyncStatus_Success;
                if (message.length)
                    error = ToString(message);
            });
        if (!success)
            throw ParserError(ErrorContext(ecGPU_DRIVER, -1, error));
        return std::unique_ptr<WGPUBufferImpl, Releaser<wgpuBufferUnmap>>(buffer.get());
    }

    /** \brief Number of columns to be copied from the GPU including the result. */
    static std::size_t GetWidth(const std::vector<std::span<double>> &targets)
    {
        std::size_t width = 1 + targets.size();
        while (width > 1 && targets[width - 2].empty())
            --width;
        return width;
    }

    /** \brief Start calculating the rows beginning with FIRST. */
    void Start(const Part &part, std::size_t first, std::size_t rows,
               const std::vector<std::span<const double>> &columns, std::size_t inputs,
               const std::vector<std::span<double>> &targets)
    {
        const auto &[data, upload, download, bindings, inputCapacity, resultCapacity] = part;
        const std::size_t inputBytes = inputs * sizeof(float);
        const std::size_t resultBytes = GetWidth(targets) * rows * sizeof(float);

        {
            const auto mapped = Map(upload, WGPUMapMode_Write, inputBytes);
            auto *const begin = static_cast<float *>(wgpuBufferGetMappedRange(upload.get(), 0, inputBytes));
            if (!begin)
                throw ParserError(ErrorContext(ecGPU_DRIVER, -1, "wgpuBufferGetMappedRange"));
            std::vector<std::uint32_t> header = {static_cast<std::uint32_t>(rows), static_cast<std::uint32_t>(inputs)};
            float *dest = begin + HeaderSize();
            for (const auto &column : columns)
            {
                const bool single = column.size() == 1;
                header.push_back(static_cast<std::uint32_t>(dest - begin));
                header.push_back(single ? 0 : UINT32_MAX);
                dest = ToFloat(single ? column : column.subspan(first, rows), dest);
            }
            std::memcpy(begin, header.data(), header.size() * sizeof(header[0]));
        }

        gpu->Check(ecGPU_DRIVER, [&] {
            const Handle<WGPUCommandEncoder, wgpuCommandEncoderRelease> encoder(
                wgpuDeviceCreateCommandEncoder(gpu->device.get(), nullptr));
            wgpuCommandEncoderCopyBufferToBuffer(encoder.get(), upload.get(), 0, data.get(), 0, inputBytes);
            const Handle<WGPUComputePassEncoder, wgpuComputePassEncoderRelease> pass(
                wgpuCommandEncoderBeginComputePass(encoder.get(), nullptr));
            wgpuComputePassEncoderSetPipeline(pass.get(), pipeline.get());
            wgpuComputePassEncoderSetBindGroup(pass.get(), 0, bindings.get(), 0, nullptr);
            wgpuComputePassEncoderDispatchWorkgroups(
                pass.get(), static_cast<std::uint32_t>((rows + GROUP_SIZE - 1) / GROUP_SIZE), 1, 1);
            wgpuComputePassEncoderEnd(pass.get());
            wgpuCommandEncoderCopyBufferToBuffer(encoder.get(), data.get(), inputBytes, download.get(), 0, resultBytes);
            const Handle<WGPUCommandBuffer, wgpuCommandBufferRelease> commands(
                wgpuCommandEncoderFinish(encoder.get(), nullptr));
            const WGPUCommandBuffer submitted = commands.get();
            wgpuQueueSubmit(gpu->queue.get(), 1, &submitted);
        });
    }

    /** \brief Wait for the GPU and store the results. */
    void Finish(const Part &part, std::size_t first, std::size_t rows,
                const std::vector<std::span<const double>> &columns, std::span<double> results,
                const std::vector<std::span<double>> &targets)
    {
        const Buffer &download = part.download;
        const std::size_t width = GetWidth(targets);
        const std::size_t resultBytes = width * rows * sizeof(float);
        const auto mapped = Map(download, WGPUMapMode_Read, resultBytes);
        const auto *values = static_cast<const float *>(wgpuBufferGetConstMappedRange(download.get(), 0, resultBytes));
        if (!values)
            throw ParserError(ErrorContext(ecGPU_DRIVER, -1, "wgpuBufferGetConstMappedRange"));

        // Outputs may use the memory of the inputs. Calculate the remaining points before overwriting anything.
        std::vector<std::size_t> invalid;
        std::vector<double> corrected;
        for (std::size_t i = 0; i < rows; ++i)
        {
            if (i % BLOCK_SIZE == 0 && IsFinite({values + i, std::min(BLOCK_SIZE, rows - i)}))
            {
                i += BLOCK_SIZE - 1;
                continue;
            }
            if (std::isfinite(values[i]))
                continue;

            // All variables must be numbers, an assignment may have changed the type
            for (const auto &variable : kernel.variables)
                variable->SetScalar(0, false);
            for (std::size_t j = 0; j < columns.size(); ++j)
                kernel.inputs[j]->SetScalar(columns[j][columns[j].size() == 1 ? 0 : first + i], false);
            float_type result;
            if (!kernel.cpu.Eval(result))
                throw ParserError(ErrorContext(ecBACKEND_UNSUPPORTED));
            invalid.push_back(i);
            corrected.push_back(result);
            for (const Value *target : kernel.targets)
                corrected.push_back(*target->GetRealPtr());
        }

        for (std::size_t j = 0; j < width; ++j)
        {
            const auto dest = j ? targets[j - 1] : results;
            if (dest.empty())
                continue;
            std::copy_n(values + j * rows, rows, dest.data() + first);
            for (std::size_t k = 0; k < invalid.size(); ++k)
                dest[first + invalid[k]] = corrected[k * (1 + targets.size()) + j];
        }
    }
};

WebGpuProgram::WebGpuProgram(std::shared_ptr<WebGpuDevice> device, WebGpuKernel &&kernel)
    : m_impl(std::make_unique<Impl>(std::move(device), std::move(kernel)))
{
    const std::scoped_lock lock(m_impl->gpu->mutex);
    m_impl->gpu->Open();
    m_impl->gpu->Check(ecGPU_COMPILER, [&] { m_impl->CreatePipeline(); });
}

WebGpuProgram::~WebGpuProgram() = default;

void WebGpuProgram::Eval(std::span<const BatchInput> inputs, std::span<double> results,
                         std::span<const BatchOutput> outputs)
{
    const WebGpuKernel &kernel = m_impl->kernel;
    if (inputs.size() != kernel.names.size())
        throw ParserError(ErrorContext(ecCOLUMN_COUNT));

    // Validate all columns before writing anything, including for empty batches.
    std::vector<std::span<const double>> columns(inputs.size());
    std::vector<std::span<double>> targets(kernel.outputs.size());
    BindColumns(kernel.names, inputs, results.size(), columns);
    BindColumns(kernel.outputs, outputs, results.size(), targets);
    if (results.empty())
        return;

    const std::size_t singles =
        std::ranges::count(columns, std::size_t(1), [](const auto &column) { return column.size(); });
    const std::size_t fixed = m_impl->HeaderSize() + singles;
    const std::size_t width = columns.size() - singles;
    const std::size_t maxRows =
        fixed < Impl::MAX_SIZE ? std::min(Impl::MAX_ROWS, (Impl::MAX_SIZE - fixed) / (width + 1 + targets.size())) : 0;
    if (maxRows == 0)
        throw ParserError(ErrorContext(ecGPU_TOO_LARGE));

    const std::scoped_lock lock(m_impl->gpu->mutex);
    const std::size_t most = std::min(maxRows, results.size());
    const std::size_t count = (results.size() + maxRows - 1) / maxRows;
    const auto rows = [&](std::size_t i) { return std::min(maxRows, results.size() - i * maxRows); };
    auto &parts = m_impl->parts;
    for (std::size_t i = 0; i < std::min(count, parts.size()); ++i)
        m_impl->Reserve(parts[i], fixed + width * most, (1 + targets.size()) * most);
    for (std::size_t i = 0; i <= count; ++i)
    {
        if (i < count)
            m_impl->Start(parts[i % 2], i * maxRows, rows(i), columns, fixed + width * rows(i), targets);
        if (i > 0)
            m_impl->Finish(parts[(i - 1) % 2], (i - 1) * maxRows, rows(i - 1), columns, results, targets);
    }
}

JitWebGpu::JitWebGpu()
    : m_device(std::make_shared<WebGpuDevice>())
{}

std::string JitWebGpu::GetAdapterName() const
{
    const std::scoped_lock lock(m_device->mutex);
    m_device->Open();
    WGPUAdapterInfo info = {};
    wgpuAdapterGetInfo(m_device->adapter.get(), &info);
    // Browsers hide the details
    std::string name;
    for (const auto &part : {info.device, info.description, info.vendor, info.architecture})
    {
        if (part.length && !(name = ToString(part)).empty())
            break;
    }
    wgpuAdapterInfoFreeMembers(info);
    return name;
}

} // namespace mup
