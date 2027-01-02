# Creates the target WebGPU::WebGPU for the C interface webgpu.h. WebGPU_ROOT is the folder of an unpacked release of
# Dawn (https://github.com/google/dawn/releases) or wgpu-native (https://github.com/gfx-rs/wgpu-native/releases).
if(NOT TARGET WebGPU::WebGPU)
    add_library(WebGPU::WebGPU INTERFACE IMPORTED)
    if(EMSCRIPTEN)
        # Emscripten downloads this port when it is used for the first time
        set_target_properties(WebGPU::WebGPU PROPERTIES
            INTERFACE_COMPILE_OPTIONS --use-port=emdawnwebgpu
            INTERFACE_LINK_OPTIONS --use-port=emdawnwebgpu)
        set(WebGPU_LIBRARY emdawnwebgpu)
    else()
        find_package(Threads QUIET)
        find_package(Dawn CONFIG QUIET PATH_SUFFIXES lib64/cmake/Dawn)
        if(TARGET dawn::webgpu_dawn)
            set_target_properties(WebGPU::WebGPU PROPERTIES INTERFACE_LINK_LIBRARIES dawn::webgpu_dawn)
            set(WebGPU_LIBRARY dawn::webgpu_dawn)
        else()
            find_path(WebGPU_INCLUDE_DIR webgpu/webgpu.h)
            find_library(WebGPU_LIBRARY NAMES wgpu_native webgpu_dawn PATH_SUFFIXES lib64)
            if(WebGPU_INCLUDE_DIR AND WebGPU_LIBRARY)
                set_target_properties(WebGPU::WebGPU PROPERTIES
                    INTERFACE_INCLUDE_DIRECTORIES "${WebGPU_INCLUDE_DIR}"
                    INTERFACE_LINK_LIBRARIES "${WebGPU_LIBRARY}")
            endif()
        endif()
    endif()
endif()

include(FindPackageHandleStandardArgs)
find_package_handle_standard_args(WebGPU REQUIRED_VARS WebGPU_LIBRARY)
