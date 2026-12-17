cmake_minimum_required(VERSION 3.16)
project(microgrid_sched_c C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

add_compile_options(-Wall -Wextra -Wpedantic -Werror)

add_library(microgrid_sched src/microgrid_sched.c)
target_include_directories(microgrid_sched PUBLIC include)

add_executable(microgrid-sched src/main.c)
target_link_libraries(microgrid-sched PRIVATE microgrid_sched)

enable_testing()
add_executable(test_microgrid_sched tests/test_microgrid_sched.c)
target_link_libraries(test_microgrid_sched PRIVATE microgrid_sched)
add_test(NAME microgrid_sched_unit_tests COMMAND test_microgrid_sched)
