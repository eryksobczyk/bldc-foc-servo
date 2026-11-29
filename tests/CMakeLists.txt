cmake_minimum_required(VERSION 3.22)
project(host_tests C)
set(CMAKE_C_STANDARD 11)

include(FetchContent)
FetchContent_Declare(unity
    GIT_REPOSITORY https://github.com/ThrowTheSwitch/Unity.git
    GIT_TAG v2.6.0)
FetchContent_MakeAvailable(unity)

enable_testing()

add_executable(test_ring_buffer
    test_ring_buffer.c
    ../firmware/common/ring_buffer.c)
target_include_directories(test_ring_buffer PRIVATE ../firmware/common)
target_compile_options(test_ring_buffer PRIVATE -Wall -Wextra -Werror)
target_link_libraries(test_ring_buffer PRIVATE unity)
add_test(NAME ring_buffer COMMAND test_ring_buffer)