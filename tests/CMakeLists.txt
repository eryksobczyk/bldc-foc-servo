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

add_executable(test_cli_line
    test_cli_line.c
    ../firmware/common/cli_line.c)
target_include_directories(test_cli_line PRIVATE ../firmware/common)
target_compile_options(test_cli_line PRIVATE -Wall -Wextra -Werror)
target_link_libraries(test_cli_line PRIVATE unity)
add_test(NAME cli_line COMMAND test_cli_line)

add_executable(test_cli_args
    test_cli_args.c
    ../firmware/common/cli_args.c)
target_include_directories(test_cli_args PRIVATE ../firmware/common)
target_compile_options(test_cli_args PRIVATE -Wall -Wextra -Werror)
target_link_libraries(test_cli_args PRIVATE unity)
add_test(NAME cli_args COMMAND test_cli_args)

add_executable(test_angle
    test_angle.c
    ../firmware/control/angle.c)
target_include_directories(test_angle PRIVATE ../firmware/control)
target_compile_options(test_angle PRIVATE -Wall -Wextra -Werror -Wdouble-promotion)
target_link_libraries(test_angle PRIVATE unity m)
add_test(NAME angle COMMAND test_angle)

add_executable(test_modulation
    test_modulation.c
    ../firmware/control/modulation.c)
target_include_directories(test_modulation PRIVATE ../firmware/control)
target_compile_options(test_modulation PRIVATE -Wall -Wextra -Werror -Wdouble-promotion)
target_link_libraries(test_modulation PRIVATE unity m)
add_test(NAME modulation COMMAND test_modulation)

add_executable(test_mt6701_frame
    test_mt6701_frame.c
    ../firmware/common/mt6701_frame.c)
target_include_directories(test_mt6701_frame PRIVATE ../firmware/common)
target_compile_options(test_mt6701_frame PRIVATE -Wall -Wextra -Werror)
target_link_libraries(test_mt6701_frame PRIVATE unity)
add_test(NAME mt6701_frame COMMAND test_mt6701_frame)