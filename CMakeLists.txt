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
    src/compiler/aot.cpp
    src/jit/profiler.cpp
    src/jit/ir.cpp
    src/jit/ir_builder.cpp
    src/jit/optimizer.cpp
    src/jit/regalloc.cpp
    src/jit/code_cache.cpp
    src/jit/codegen_x86.cpp
    src/jit/guard.cpp
    src/lang/bytes.cpp
    src/lang/tail_call.cpp
    src/stdlib/struct_lib.cpp
    src/stdlib/inspect_lib.cpp
    src/stdlib/serialize_lib.cpp
    src/stdlib/signal_lib.cpp
    src/stdlib/timer_lib.cpp
    src/stdlib/buffer_lib.cpp
    src/stdlib/ipc_lib.cpp
    src/stdlib/copy_lib.cpp
    src/stdlib/sys_lib.cpp
    src/stdlib/traceback_lib.cpp
    src/stdlib/warnings_lib.cpp
    src/stdlib/atexit_lib.cpp
    src/stdlib/hash_lib.cpp
    src/stdlib/uuid_lib.cpp
    src/stdlib/plot_lib.cpp
    src/stdlib/table_lib.cpp
    src/stdlib/weakref_lib.cpp
    src/stdlib/forensics_lib.cpp
    src/stdlib/steg_lib.cpp
    src/stdlib/sandbox_lib.cpp
    src/stdlib/audit_lib.cpp
    src/stdlib/smtp_lib.cpp
    src/stdlib/imap_lib.cpp
    src/stdlib/ssh_lib.cpp
    src/stdlib/icmp_lib.cpp
    src/stdlib/template_lib.cpp
    src/stdlib/pixel-auth.cpp
    src/stdlib/pixel-cron.cpp
    src/stdlib/pixel-excel.cpp
    src/stdlib/pixel-graphql.cpp
    src/stdlib/pixel-grpc.cpp
    src/stdlib/pixel-i18n.cpp
    src/stdlib/pixel-kafka.cpp
    src/stdlib/pixel-mail.cpp
    src/stdlib/pixel-metrics.cpp
    src/stdlib/pixel-pdf.cpp
    src/stdlib/pixel-redis.cpp
    src/stdlib/pixel-s3.cpp
    src/stdlib/pixel-ssh.cpp
    src/stdlib/ffi_lib.cpp
    src/stdlib/io_lib.cpp
    src/stdlib/http_lib.cpp
    src/stdlib/ml_lib.cpp
    src/stdlib/math.cpp
    src/stdlib/simd_lib.cpp
    src/stdlib/capability_lib.cpp
    src/embed/lumen.cpp
)

# Main executable — full Lumen runtime: Lexer → Parser → Compiler → VM
add_executable(lumen src/main.cpp ${LUMEN_SOURCES})
target_link_libraries(lumen PRIVATE dl pthread)

# For Windows: Prevent overriding the parent project's compiler/linker settings
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
add_subdirectory(tests/vendor/googletest)

enable_testing()

add_executable(test_lexer tests/test_lexer.cpp ${LUMEN_SOURCES})
target_link_libraries(test_lexer gtest_main)

# Test executable
add_executable(test_parser tests/test_parser.cpp ${LUMEN_SOURCES})
target_link_libraries(test_parser PRIVATE GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(test_lexer)
gtest_discover_tests(test_parser)

# Test executable for conformance
add_executable(test_conformance tests/conformance/conformance.cpp ${LUMEN_SOURCES})
target_link_libraries(test_conformance PRIVATE GTest::gtest_main)
gtest_discover_tests(test_conformance)

# Add fuzzer option if using clang
if (CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    add_executable(lumen_fuzzer tests/fuzz/fuzzer.cpp ${LUMEN_SOURCES})
    target_compile_options(lumen_fuzzer PRIVATE -fsanitize=fuzzer,address,undefined)
    target_link_options(lumen_fuzzer PRIVATE -fsanitize=fuzzer,address,undefined)
endif()

# LSP Analyzer
add_executable(lumen-analyzer tools/lsp/lumen-analyzer.cpp ${LUMEN_SOURCES})

add_executable(lumen-fmt tools/fmt/lumen-fmt.cpp ${LUMEN_SOURCES})

add_executable(lumen-install tools/pkg/lumen-install.cpp ${LUMEN_SOURCES})

add_executable(lumen-docs tools/docs/lumen-docs.cpp ${LUMEN_SOURCES})
