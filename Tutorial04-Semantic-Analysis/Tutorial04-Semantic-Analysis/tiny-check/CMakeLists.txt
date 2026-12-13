cmake_minimum_required(VERSION 3.20)
project(TinyCheck LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Files you edit in the tutorial: src/UseCounter.cpp and src/TypeChecker.cpp.
# Every other file is provided and does not need changes.
add_executable(tiny-check
    src/Main.cpp
    src/Lexer.cpp
    src/Parser.cpp
    src/UseCounter.cpp
    src/TypeChecker.cpp
)
target_include_directories(tiny-check PRIVATE src)

if(MSVC)
    target_compile_options(tiny-check PRIVATE /W4)
else()
    target_compile_options(tiny-check PRIVATE -Wall -Wextra -Wpedantic)
endif()

enable_testing()
add_subdirectory(tests)
