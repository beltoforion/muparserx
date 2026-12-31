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
