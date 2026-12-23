cmake_minimum_required(VERSION 3.20)
project(GeneticLife LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()
add_library(core
    src/life/Field.cpp src/life/GameOfLife.cpp
    src/ga/GeneticAlgorithm.cpp src/ga/Variant24.cpp src/ga/LifeFitness.cpp
    src/ga/RouletteSelection.cpp src/ga/UniformCrossover.cpp src/ga/ReverseMutation.cpp
    src/experiments/ExperimentRunner.cpp src/experiments/ResultWriter.cpp
    src/experiments/Statistics.cpp src/experiments/SvgPlotter.cpp src/visualization/Visualizer.cpp
)
target_include_directories(core PUBLIC include)
add_executable(genetic src/main.cpp)
target_link_libraries(genetic PRIVATE core)

include(CTest)
if(BUILD_TESTING)
    add_executable(core_tests tests/tests.cpp)
    target_link_libraries(core_tests PRIVATE core)
    add_test(NAME core_tests COMMAND core_tests)
    add_test(NAME bad_series COMMAND genetic --run --series 10)
    set_tests_properties(bad_series PROPERTIES WILL_FAIL TRUE)
endif()
if(BUILD_TESTING AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/results/statistics.csv")
    add_test(NAME verify_research COMMAND core_tests "${CMAKE_CURRENT_SOURCE_DIR}/results")
endif()
