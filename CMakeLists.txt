cmake_minimum_required(VERSION 3.17)

# The version is defined in Defines.h
file(READ include/muparserx/Defines.h defines_h)
string(REGEX MATCH "MUP_PARSER_VERSION [^0-9]*([0-9]+\\.[0-9]+\\.[0-9]+)" _ "${defines_h}")
if(NOT CMAKE_MATCH_1)
    message(FATAL_ERROR "Failed to extract the version number from Defines.h")
endif()
project(muparserx VERSION ${CMAKE_MATCH_1} LANGUAGES CXX)

# Examples, tests and the installation are off by default if muparserx is a part of another project
set(top_level OFF)
if(CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR)
    set(top_level ON)
    if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
        set(CMAKE_BUILD_TYPE Release CACHE STRING "Debug, Release, RelWithDebInfo or MinSizeRel" FORCE)
    endif()
endif()

option(BUILD_SHARED_LIBS "Build a shared library" OFF)
option(BUILD_EXAMPLES "Build the example application" ${top_level})
option(BUILD_TESTS "Build the tests" ${top_level})
option(MUPARSERX_INSTALL "Install muparserx" ${top_level})
option(MUPARSERX_LONG_DOUBLE "Calculate with long double instead of double" OFF)
option(MUPARSERX_CUDA "Build the CUDA backend" OFF)
option(MUPARSERX_WEBGPU "Build the WebGPU backend" OFF)

include(GNUInstallDirs)

# Releases with the same major and minor version are binary compatible
set(so_version ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR})

########################################################################
# Library
########################################################################
file(GLOB sources CONFIGURE_DEPENDS
    src/*.cpp src/*.h
    src/functions/*.cpp src/functions/*.h
    src/operators/*.cpp src/operators/*.h
    src/real/*.cpp src/real/*.h
    src/jit/*.cpp src/jit/*.h)
file(GLOB headers CONFIGURE_DEPENDS include/muparserx/*.h)
set(jit_headers include/muparserx/jit/IJit.h include/muparserx/jit/Batch.h)
add_library(muparserx ${sources} ${headers} ${jit_headers})
add_library(muparserx::muparserx ALIAS muparserx)

target_compile_features(muparserx PUBLIC cxx_std_20)
target_include_directories(muparserx PUBLIC
    $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)
set_target_properties(muparserx PROPERTIES
    CXX_EXTENSIONS OFF
    POSITION_INDEPENDENT_CODE ON
    WINDOWS_EXPORT_ALL_SYMBOLS ON
    VERSION ${PROJECT_VERSION}
    SOVERSION ${so_version})

# Programs using the library need the same definition. The name of the library and its package differs
# because the variants are not compatible. Both can be installed at the same time.
set(library_name muparserx)
if(MUPARSERX_LONG_DOUBLE)
    set(library_name muparserxl)
    set_target_properties(muparserx PROPERTIES OUTPUT_NAME ${library_name} EXPORT_NAME ${library_name})
    add_library(muparserxl::muparserxl ALIAS muparserx)
    target_compile_definitions(muparserx PUBLIC MUP_LONG_DOUBLE)
    set(pc_cflags " -DMUP_LONG_DOUBLE")
endif()

if(UNIX)
    target_link_libraries(muparserx PRIVATE m)
endif()

# Settings for the code of this project, not used by programs using the library
add_library(muparserx_options INTERFACE)
if(MSVC)
    target_compile_options(muparserx_options INTERFACE /MP /utf-8)
else()
    target_compile_options(muparserx_options INTERFACE -Wall -Wextra -pedantic)
    target_compile_definitions(muparserx_options INTERFACE $<$<CONFIG:Debug>:_DEBUG>)
endif()
target_link_libraries(muparserx PRIVATE $<BUILD_INTERFACE:muparserx_options>)

########################################################################
# Just-in-time compilers. Each of them is a separate library, muparserx itself does not depend on them.
########################################################################
set(config_dir ${CMAKE_INSTALL_LIBDIR}/cmake/${library_name})

# add_jit(<name> <header> <sources>...) creates the target muparserx::<name> and its installation component
function(add_jit name header)
    set(target muparserx_${name})
    add_library(${target} ${ARGN} include/muparserx/jit/${header})
    add_library(muparserx::${name} ALIAS ${target})
    set_target_properties(${target} PROPERTIES
        EXPORT_NAME ${name}
        CXX_EXTENSIONS OFF
        C_VISIBILITY_PRESET hidden
        POSITION_INDEPENDENT_CODE ON
        WINDOWS_EXPORT_ALL_SYMBOLS ON
        VERSION ${PROJECT_VERSION}
        SOVERSION ${so_version})
    target_link_libraries(${target} PUBLIC muparserx::muparserx PRIVATE $<BUILD_INTERFACE:muparserx_options>)

    if(MUPARSERX_INSTALL)
        install(TARGETS ${target} EXPORT ${target}Targets
            LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR} COMPONENT ${name}
            ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR} COMPONENT ${name}
            RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR} COMPONENT ${name})
        install(FILES include/muparserx/jit/${header}
            DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/muparserx/jit COMPONENT ${name})
        install(EXPORT ${target}Targets NAMESPACE muparserx:: DESTINATION ${config_dir} COMPONENT ${name})
    else()
        # A project containing muparserx builds only what it uses
        set_target_properties(${target} PROPERTIES EXCLUDE_FROM_ALL ON)
    endif()
endfunction()

if(EMSCRIPTEN AND NOT MUPARSERX_LONG_DOUBLE)
    add_jit(wasm JitWasm.h src/jit/wasm/JitWasm.cpp)
    target_link_options(muparserx_wasm INTERFACE -sALLOW_TABLE_GROWTH)
elseif(NOT MUPARSERX_LONG_DOUBLE)
    enable_language(C)

    # sljit can not be compiled for processors it does not support
    include(CheckCSourceCompiles)
    set(CMAKE_REQUIRED_INCLUDES ${CMAKE_CURRENT_SOURCE_DIR}/third_party/sljit/sljit_src)
    set(CMAKE_REQUIRED_DEFINITIONS -DSLJIT_CONFIG_AUTO=1)
    check_c_source_compiles("#include <sljitLir.h>\nint main(void) { return 0; }" MUPARSERX_HAS_SLJIT)
    unset(CMAKE_REQUIRED_INCLUDES)
    unset(CMAKE_REQUIRED_DEFINITIONS)

    if(MUPARSERX_HAS_SLJIT)
        find_package(Threads REQUIRED)
        set(sljit_source third_party/sljit/sljit_src/sljitLir.c)
        add_jit(sljit JitSljit.h src/jit/sljit/JitSljit.cpp ${sljit_source})
        target_include_directories(muparserx_sljit SYSTEM PRIVATE third_party/sljit/sljit_src)
        target_compile_definitions(muparserx_sljit PRIVATE SLJIT_CONFIG_AUTO=1 SLJIT_DEBUG=0 SLJIT_VERBOSE=0)
        target_link_libraries(muparserx_sljit PRIVATE Threads::Threads)
        if(NOT MSVC)
            set_source_files_properties(${sljit_source} PROPERTIES COMPILE_OPTIONS -w)
        endif()
        if(MUPARSERX_INSTALL)
            install(FILES third_party/sljit/LICENSE DESTINATION ${CMAKE_INSTALL_DOCDIR} RENAME LICENSE.sljit COMPONENT sljit)
        endif()
    endif()
endif()

# The kernels are compiled at runtime. Only this target needs the toolkit.
if(MUPARSERX_CUDA)
    if(MUPARSERX_LONG_DOUBLE)
        message(FATAL_ERROR "MUPARSERX_CUDA can not be combined with MUPARSERX_LONG_DOUBLE")
    endif()
    find_package(CUDAToolkit 11.2 REQUIRED)
    if(NOT TARGET CUDA::cuda_driver OR NOT TARGET CUDA::nvrtc)
        message(FATAL_ERROR "MUPARSERX_CUDA requires the CUDA driver library and NVRTC")
    endif()
    add_jit(cuda JitCuda.h src/jit/cuda/JitCuda.cpp src/jit/cuda/CudaProgram.cpp src/jit/cuda/CudaProgram.h)
    target_link_libraries(muparserx_cuda PRIVATE CUDA::cuda_driver CUDA::nvrtc)
endif()

# Set WebGPU_ROOT to the folder of Dawn or wgpu-native
if(MUPARSERX_WEBGPU)
    if(MUPARSERX_LONG_DOUBLE)
        message(FATAL_ERROR "MUPARSERX_WEBGPU can not be combined with MUPARSERX_LONG_DOUBLE")
    endif()
    list(APPEND CMAKE_MODULE_PATH ${CMAKE_CURRENT_SOURCE_DIR}/cmake)
    find_package(WebGPU REQUIRED)
    add_jit(webgpu JitWebGpu.h src/jit/webgpu/JitWebGpu.cpp src/jit/webgpu/WebGpuProgram.cpp src/jit/webgpu/WebGpuProgram.h)
    target_link_libraries(muparserx_webgpu PRIVATE WebGPU::WebGPU)
    if(MUPARSERX_INSTALL)
        install(FILES cmake/FindWebGPU.cmake DESTINATION ${config_dir} COMPONENT webgpu)
    endif()
endif()

########################################################################
# Examples and tests
########################################################################
if(top_level AND NOT MUPARSERX_LONG_DOUBLE)
    add_executable(long_expression_benchmark EXCLUDE_FROM_ALL benchmarks/LongExpression.cpp)
    target_link_libraries(long_expression_benchmark PRIVATE muparserx::muparserx muparserx_options)
    if(TARGET muparserx_sljit)
        target_link_libraries(long_expression_benchmark PRIVATE muparserx::sljit)
        target_compile_definitions(long_expression_benchmark PRIVATE MUP_BENCH_SLJIT)
    endif()
    if(MUPARSERX_CUDA)
        target_link_libraries(long_expression_benchmark PRIVATE muparserx::cuda)
        target_compile_definitions(long_expression_benchmark PRIVATE MUP_BENCH_CUDA)
    endif()
    if(TARGET muparserx_wasm)
        target_link_libraries(long_expression_benchmark PRIVATE muparserx::wasm)
        target_link_options(long_expression_benchmark PRIVATE -sNODERAWFS=1 -sALLOW_MEMORY_GROWTH -sSTACK_SIZE=2MB)
    endif()
endif()

if(BUILD_EXAMPLES)
    add_executable(example sample/sample-cpp/example.cpp)
    target_link_libraries(example PRIVATE muparserx::muparserx muparserx_options)
endif()

if(BUILD_TESTS)
    enable_testing()
    add_executable(muparserx_test
        tests/main.cpp
        tests/Test.cpp
        tests/TestFunctions.cpp
        tests/TestInterface.cpp
        tests/TestJit.cpp
        tests/TestMatrix.cpp
        tests/TestOperators.cpp
        tests/TestOptimizer.cpp
        tests/TestProgram.cpp
        tests/TestSyntax.cpp)
    target_link_libraries(muparserx_test PRIVATE muparserx::muparserx muparserx_options)
    add_test(NAME muparserx_test COMMAND muparserx_test)
    if(MUPARSERX_CUDA)
        add_executable(muparserx_cuda_test tests/TestCuda.cpp)
        target_link_libraries(muparserx_cuda_test PRIVATE muparserx::cuda muparserx_options CUDA::cuda_driver)
        add_test(NAME muparserx_cuda_test COMMAND muparserx_cuda_test)
        set_tests_properties(muparserx_cuda_test PROPERTIES SKIP_RETURN_CODE 77)
    endif()
    if(MUPARSERX_WEBGPU)
        add_executable(muparserx_webgpu_test tests/TestWebGpu.cpp)
        target_link_libraries(muparserx_webgpu_test PRIVATE muparserx::webgpu muparserx_options)
        if(EMSCRIPTEN)
            # There is no WebGPU in Node.js, open muparserx_webgpu_test.html with a browser
            set_target_properties(muparserx_webgpu_test PROPERTIES SUFFIX .html)
            target_link_options(muparserx_webgpu_test PRIVATE -sJSPI -sALLOW_MEMORY_GROWTH -sSTACK_SIZE=2MB)
        else()
            add_test(NAME muparserx_webgpu_test COMMAND muparserx_webgpu_test)
            set_tests_properties(muparserx_webgpu_test PROPERTIES SKIP_RETURN_CODE 77)
        endif()
    endif()
    if(TARGET muparserx_sljit)
        target_link_libraries(muparserx_test PRIVATE muparserx::sljit Threads::Threads)
        target_compile_definitions(muparserx_test PRIVATE MUP_TEST_SLJIT)
    endif()
    if(TARGET muparserx_wasm)
        target_link_libraries(muparserx_test PRIVATE muparserx::wasm)
        target_compile_definitions(muparserx_test PRIVATE MUP_TEST_WASM)
    endif()
    if(EMSCRIPTEN)
        target_link_options(muparserx_test PRIVATE -sALLOW_MEMORY_GROWTH -sSTACK_SIZE=2MB)
    endif()
endif()

########################################################################
# Installation, the components are
#   runtime  shared library
#   dev      headers, static library and the files for CMake and pkg-config
#   sljit    everything belonging to muparserx_sljit, likewise cuda, webgpu and wasm
########################################################################
if(MUPARSERX_INSTALL)
    include(CMakePackageConfigHelpers)

    install(TARGETS muparserx EXPORT muparserxTargets
        LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR} COMPONENT runtime NAMELINK_COMPONENT dev
        ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR} COMPONENT dev
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR} COMPONENT runtime)
    install(FILES ${headers} DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/muparserx COMPONENT dev)
    install(FILES ${jit_headers} DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/muparserx/jit COMPONENT dev)
    install(EXPORT muparserxTargets NAMESPACE ${library_name}:: FILE ${library_name}Targets.cmake
        DESTINATION ${config_dir} COMPONENT dev)

    configure_package_config_file(cmake/muparserxConfig.cmake.in ${library_name}Config.cmake
        INSTALL_DESTINATION ${config_dir})
    write_basic_package_version_file(${library_name}ConfigVersion.cmake COMPATIBILITY SameMajorVersion)
    install(FILES
        ${PROJECT_BINARY_DIR}/${library_name}Config.cmake
        ${PROJECT_BINARY_DIR}/${library_name}ConfigVersion.cmake
        DESTINATION ${config_dir} COMPONENT dev)

    configure_file(cmake/muparserx.pc.in ${library_name}.pc @ONLY)
    install(FILES ${PROJECT_BINARY_DIR}/${library_name}.pc DESTINATION ${CMAKE_INSTALL_LIBDIR}/pkgconfig COMPONENT dev)
endif()

message(STATUS "Building muparserx version: ${PROJECT_VERSION}")
