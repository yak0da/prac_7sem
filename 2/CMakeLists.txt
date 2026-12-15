cmake_minimum_required(VERSION 3.20)
project(func_library LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Общая библиотека для демонстрации и тестов.
add_library(func
    src/function.cpp
    src/factory.cpp
    src/root.cpp
    src/plot.cpp
)
target_include_directories(func PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_options(func PRIVATE -Wall -Wextra -Wpedantic)

# Демонстрация публичного интерфейса из main.cpp.
add_executable(func_demo src/main.cpp)
target_link_libraries(func_demo PRIVATE func)
target_compile_options(func_demo PRIVATE -Wall -Wextra -Wpedantic)

# Подключаем фиксированную версию GoogleTest и GoogleMock.
include(FetchContent)
if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()
FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.zip
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

# Собираем тесты и регистрируем их в CTest.
enable_testing()
add_executable(func_tests
    tests/test_functions.cpp
    tests/test_arithmetic.cpp
    tests/test_derivative.cpp
    tests/test_root.cpp
    tests/test_plot.cpp
)
target_link_libraries(func_tests PRIVATE func GTest::gtest_main GTest::gmock)
target_compile_options(func_tests PRIVATE -Wall -Wextra -Wpedantic)
include(GoogleTest)
gtest_discover_tests(func_tests)
