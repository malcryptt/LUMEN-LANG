cmake_minimum_required(VERSION 3.22)
project(lumen CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Source files
set(LUMEN_SOURCES
    src/lexer/token.cpp
    src/lexer/lexer.cpp
    src/parser/parser.cpp
    src/analysis/resolver.cpp
    src/vm/value.cpp
    src/vm/gc.cpp
    src/vm/vm.cpp
    src/compiler/compiler.cpp
    src/compiler/disassembler.cpp
)

# Main executable (temporarily just a dummy or lexer test driver until repl is built)
add_executable(lumen src/main.cpp ${LUMEN_SOURCES})

# For Windows: Prevent overriding the parent project's compiler/linker settings
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
add_subdirectory(tests/vendor/googletest)

enable_testing()

add_executable(test_lexer tests/test_lexer.cpp ${LUMEN_SOURCES})
target_link_libraries(test_lexer gtest_main)

# Test executable
add_executable(test_parser tests/test_parser.cpp)
target_link_libraries(test_parser PRIVATE GTest::gtest_main)

# Fuzzer executable
add_executable(fuzz_parser tests/fuzz/parser_fuzz.cpp)
target_compile_options(fuzz_parser PRIVATE -fsanitize=fuzzer)
target_link_options(fuzz_parser PRIVATE -fsanitize=fuzzer)

include(GoogleTest)
gtest_discover_tests(test_lexer)
gtest_discover_tests(test_parser)
