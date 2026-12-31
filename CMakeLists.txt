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
option(MUPARSERX_SLJIT "Download sljit and test the just-in-time compiler" OFF)

include(GNUInstallDirs)

########################################################################
# Library
########################################################################
file(GLOB sources CONFIGURE_DEPENDS src/*.cpp)
file(GLOB headers CONFIGURE_DEPENDS include/muparserx/*.h)
add_library(muparserx ${sources} ${headers})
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
    SOVERSION ${PROJECT_VERSION})

# Programs using the library need the same definition. The name differs because the variants are not compatible.
set(library_name muparserx)
if(MUPARSERX_LONG_DOUBLE)
    set(library_name muparserxl)
    set_target_properties(muparserx PROPERTIES OUTPUT_NAME ${library_name})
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
# sljit, required by programs using JitSljit.h but not by muparserx itself
########################################################################
if(MUPARSERX_SLJIT)
    if(MUPARSERX_LONG_DOUBLE)
        message(FATAL_ERROR "MUPARSERX_SLJIT can not be combined with MUPARSERX_LONG_DOUBLE")
    endif()
    if(CMAKE_VERSION VERSION_LESS 3.18)
        message(FATAL_ERROR "MUPARSERX_SLJIT requires CMake 3.18")
    endif()

    enable_language(C)
    find_package(Threads REQUIRED)
    include(FetchContent)
    # There are no releases. The folder sljit_src has no CMakeLists.txt, only the source code is needed.
    FetchContent_Declare(sljit
        GIT_REPOSITORY https://github.com/zherczeg/sljit.git
        GIT_TAG 763ae05ee8d75f6ba15aca28273fca5ffb5a31b1
        SOURCE_SUBDIR sljit_src)
    FetchContent_MakeAvailable(sljit)

    add_library(muparserx_sljit STATIC ${sljit_SOURCE_DIR}/sljit_src/sljitLir.c)
    target_include_directories(muparserx_sljit SYSTEM PUBLIC ${sljit_SOURCE_DIR}/sljit_src)
    target_compile_definitions(muparserx_sljit PUBLIC SLJIT_CONFIG_AUTO=1 SLJIT_DEBUG=0 SLJIT_VERBOSE=0)
    target_link_libraries(muparserx_sljit PUBLIC Threads::Threads)
endif()

########################################################################
# Examples and tests
########################################################################
if(BUILD_EXAMPLES)
    add_executable(example sample/example.cpp)
    target_link_libraries(example PRIVATE muparserx::muparserx muparserx_options)
endif()

if(BUILD_TESTS)
    enable_testing()
    add_executable(muparserx_test tests/main.cpp tests/Test.cpp tests/TestJit.cpp)
    target_link_libraries(muparserx_test PRIVATE muparserx::muparserx muparserx_options)
    add_test(NAME muparserx_test COMMAND muparserx_test)
    if(MUPARSERX_SLJIT)
        target_link_libraries(muparserx_test PRIVATE muparserx_sljit)
        target_compile_definitions(muparserx_test PRIVATE MUP_TEST_SLJIT)
    endif()
endif()

########################################################################
# Installation
########################################################################
if(MUPARSERX_INSTALL)
    include(CMakePackageConfigHelpers)
    set(config_dir ${CMAKE_INSTALL_LIBDIR}/cmake/muparserx)

    install(TARGETS muparserx EXPORT muparserxTargets
        LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
        ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
    install(FILES ${headers} DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/muparserx)
    install(EXPORT muparserxTargets NAMESPACE muparserx:: DESTINATION ${config_dir})

    configure_package_config_file(cmake/muparserxConfig.cmake.in muparserxConfig.cmake
        INSTALL_DESTINATION ${config_dir})
    write_basic_package_version_file(muparserxConfigVersion.cmake COMPATIBILITY SameMajorVersion)
    install(FILES
        ${PROJECT_BINARY_DIR}/muparserxConfig.cmake
        ${PROJECT_BINARY_DIR}/muparserxConfigVersion.cmake
        DESTINATION ${config_dir})

    configure_file(cmake/muparserx.pc.in muparserx.pc @ONLY)
    install(FILES ${PROJECT_BINARY_DIR}/muparserx.pc DESTINATION ${CMAKE_INSTALL_LIBDIR}/pkgconfig)
endif()

message(STATUS "Building muparserx version: ${PROJECT_VERSION}")
