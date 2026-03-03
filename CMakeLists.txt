cmake_minimum_required(VERSION 3.20)
project(veritas VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# Treat warnings as errors per quality bar
add_compile_options(-Wall -Wextra -Werror)

# Needed to suppress warning for pybind11
if(POLICY CMP0148)
  cmake_policy(SET CMP0148 OLD)
endif()

set(CMAKE_MODULE_PATH ${CMAKE_MODULE_PATH} "${CMAKE_SOURCE_DIR}")

# Find dependencies
find_package(Z3 REQUIRED)
find_package(GTest REQUIRED)
find_package(benchmark REQUIRED)
find_package(nlohmann_json REQUIRED)
find_package(pybind11 REQUIRED)
find_package(tomlplusplus REQUIRED)

# Includes
include_directories(src src/schema src/solver src/testgen src/reward)

# Targets
add_library(schema_lib STATIC src/schema/schema_inferrer.cpp)
target_link_libraries(schema_lib PUBLIC nlohmann_json::nlohmann_json)
target_include_directories(schema_lib PUBLIC src)

add_library(solver_lib STATIC src/solver/z3_bridge.cpp)
target_link_libraries(solver_lib PUBLIC Z3::Z3)
target_include_directories(solver_lib PUBLIC src)

add_library(testgen_lib STATIC src/testgen/test_generator.cpp)
target_link_libraries(testgen_lib PUBLIC schema_lib solver_lib)
target_include_directories(testgen_lib PUBLIC src)

add_library(reward_lib STATIC src/reward/reward_scorer.cpp)
target_link_libraries(reward_lib PUBLIC schema_lib testgen_lib tomlplusplus::tomlplusplus)
target_include_directories(reward_lib PUBLIC src)

# Python Bindings
pybind11_add_module(veritas_binding src/bindings/veritas_bindings.cpp)
set_target_properties(veritas_binding PROPERTIES OUTPUT_NAME veritas)
target_link_libraries(veritas_binding PRIVATE schema_lib testgen_lib reward_lib)

# CLI Tool
add_executable(veritas_cli src/cli/veritas_cli.cpp)
target_link_libraries(veritas_cli PUBLIC schema_lib testgen_lib reward_lib)

# Tests
enable_testing()
add_executable(test_schema tests/test_schema.cpp)
target_link_libraries(test_schema PUBLIC GTest::gtest_main schema_lib)
add_test(NAME test_schema COMMAND test_schema)

add_executable(test_z3_bridge tests/test_z3_bridge.cpp)
target_link_libraries(test_z3_bridge PUBLIC GTest::gtest_main solver_lib)
add_test(NAME test_z3_bridge COMMAND test_z3_bridge)

add_executable(test_reward_scorer tests/test_reward_scorer.cpp)
target_link_libraries(test_reward_scorer PUBLIC GTest::gtest_main reward_lib)
add_test(NAME test_reward_scorer COMMAND test_reward_scorer)

add_executable(test_integration tests/test_integration.cpp)
target_link_libraries(test_integration PUBLIC GTest::gtest_main reward_lib schema_lib testgen_lib solver_lib)
add_test(NAME test_integration COMMAND test_integration)

# Benchmarks
add_executable(veritas_benchmark benchmarks/benchmark.cpp)
target_link_libraries(veritas_benchmark PUBLIC benchmark::benchmark schema_lib testgen_lib reward_lib solver_lib)
