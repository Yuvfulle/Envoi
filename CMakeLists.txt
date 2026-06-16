cmake_minimum_required(VERSION 3.16)

project(Envoi LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)

add_executable(envoi
    src/main.cpp
    src/diag/source.cpp
    src/diag/diagnostic.cpp
    src/parser/ast_print.cpp
    src/parser/parser.cpp
    src/interp/env.cpp
    src/interp/interpreter.cpp
    src/lexer/print.cpp
    src/lexer/lexer.cpp
    src/runtime/io.cpp
    src/runtime/value.cpp
    src/runtime/gc.cpp
    src/runtime/builtins/int.cpp
    src/runtime/builtins/str.cpp
    src/runtime/builtins/bool.cpp
    src/runtime/builtins/float.cpp
    src/runtime/builtins/dispatch.cpp
    src/runtime/builtins/block.cpp
    src/runtime/builtins/array.cpp
    src/runtime/builtins/nil.cpp
    src/sema/sema.cpp
    src/sema/builtins.cpp
    src/sema/class_table.cpp
    src/sema/resolver.cpp
)

set_target_properties(envoi PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/bin"
)

target_include_directories(envoi PRIVATE src)

target_compile_options(envoi PRIVATE -Wall -Wextra -Wpedantic -O2)
