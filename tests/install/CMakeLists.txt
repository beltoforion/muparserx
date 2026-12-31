# A project using the installed library
cmake_minimum_required(VERSION 3.17)
project(muparserx_install_test LANGUAGES CXX)
enable_testing()

find_package(muparserx 5 CONFIG REQUIRED)

add_executable(install_test main.cpp)
target_link_libraries(install_test PRIVATE muparserx::muparserx)
add_test(NAME install_test COMMAND install_test)
