# A project using the installed library
cmake_minimum_required(VERSION 3.17)
project(muparserx_install_test LANGUAGES CXX)
enable_testing()

find_package(muparserx 5 CONFIG REQUIRED)

add_executable(target_test main.cpp)
target_link_libraries(target_test PRIVATE muparserx::muparserx)
add_test(NAME target_test COMMAND target_test)

# The variables and the header of older versions
add_executable(variables_test main.cpp)
target_compile_definitions(variables_test PRIVATE USE_OLD_HEADER)
target_include_directories(variables_test PRIVATE ${muparserx_INCLUDE_DIRS})
target_link_libraries(variables_test PRIVATE ${muparserx_LIBRARIES})
add_test(NAME variables_test COMMAND variables_test)
