cmake_minimum_required(VERSION 3.16)
project(PROTAGONIST_RCS01_Core VERSION 0.2.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(protagonist_rcs01 INTERFACE)
target_include_directories(protagonist_rcs01 INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)

add_executable(test_rcs01 tests/test_rcs01.cpp)
target_link_libraries(test_rcs01 PRIVATE protagonist_rcs01)

add_executable(test_history tests/test_history.cpp)
target_link_libraries(test_history PRIVATE protagonist_rcs01)

add_executable(test_checkpoint tests/test_checkpoint.cpp)
target_link_libraries(test_checkpoint PRIVATE protagonist_rcs01)

add_executable(test_temporal tests/test_temporal.cpp)
target_link_libraries(test_temporal PRIVATE protagonist_rcs01)

add_executable(test_temporal_engine tests/test_temporal_engine.cpp)
target_link_libraries(test_temporal_engine PRIVATE protagonist_rcs01)

add_executable(test_temporal_advanced tests/test_temporal_advanced.cpp)
target_link_libraries(test_temporal_advanced PRIVATE protagonist_rcs01)

add_executable(test_shared_conformance tests/test_shared_conformance.cpp)
target_link_libraries(test_shared_conformance PRIVATE protagonist_rcs01)
target_compile_definitions(test_shared_conformance PRIVATE PROTAGONIST_VECTOR_FILE=\"${CMAKE_CURRENT_SOURCE_DIR}/../visual-lab/rcs01_conformance_v1.tsv\")

if(MSVC)
    target_compile_options(test_rcs01 PRIVATE /W4 /permissive-)
    target_compile_options(test_history PRIVATE /W4 /permissive-)
    target_compile_options(test_checkpoint PRIVATE /W4 /permissive-)
    target_compile_options(test_temporal PRIVATE /W4 /permissive-)
    target_compile_options(test_temporal_engine PRIVATE /W4 /permissive-)
    target_compile_options(test_temporal_advanced PRIVATE /W4 /permissive-)
    target_compile_options(test_shared_conformance PRIVATE /W4 /permissive-)
else()
    target_compile_options(test_rcs01 PRIVATE -Wall -Wextra -Wpedantic -Wconversion)
    target_compile_options(test_history PRIVATE -Wall -Wextra -Wpedantic -Wconversion)
    target_compile_options(test_checkpoint PRIVATE -Wall -Wextra -Wpedantic -Wconversion)
    target_compile_options(test_temporal PRIVATE -Wall -Wextra -Wpedantic -Wconversion)
    target_compile_options(test_temporal_engine PRIVATE -Wall -Wextra -Wpedantic -Wconversion)
    target_compile_options(test_temporal_advanced PRIVATE -Wall -Wextra -Wpedantic -Wconversion)
    target_compile_options(test_shared_conformance PRIVATE -Wall -Wextra -Wpedantic -Wconversion)
endif()

enable_testing()
add_test(NAME rcs01_core_tests COMMAND test_rcs01)
add_test(NAME rcs01_history_tests COMMAND test_history)
add_test(NAME rcs01_checkpoint_tests COMMAND test_checkpoint)
add_test(NAME rcs01_temporal_tests COMMAND test_temporal)
add_test(NAME rcs01_temporal_engine_tests COMMAND test_temporal_engine)
add_test(NAME rcs01_temporal_advanced_tests COMMAND test_temporal_advanced)
add_test(NAME rcs01_shared_conformance_tests COMMAND test_shared_conformance)
