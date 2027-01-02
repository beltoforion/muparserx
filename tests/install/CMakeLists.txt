# A project using the installed library
cmake_minimum_required(VERSION 3.17)
project(muparserx_install_test LANGUAGES CXX)
enable_testing()

set(MUPARSERX_PACKAGE muparserx CACHE STRING "muparserx or muparserxl, the variant using long double")
find_package(${MUPARSERX_PACKAGE} 5 CONFIG REQUIRED)

add_executable(install_test main.cpp)
target_link_libraries(install_test PRIVATE ${MUPARSERX_PACKAGE}::${MUPARSERX_PACKAGE})
if(TARGET muparserx::sljit)
    target_link_libraries(install_test PRIVATE muparserx::sljit)
    target_compile_definitions(install_test PRIVATE USE_SLJIT)
endif()
add_test(NAME install_test COMMAND install_test)
