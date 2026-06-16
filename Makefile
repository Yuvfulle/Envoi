CXXFLAGS := -std=c++20 -Wall -Wextra -Wpedantic -O2 -Isrc

SRC := \
	src/main.cpp \
	src/diag/source.cpp \
	src/diag/diagnostic.cpp \
	src/parser/ast_print.cpp \
	src/parser/parser.cpp \
	src/interp/env.cpp \
	src/interp/interpreter.cpp \
	src/lexer/print.cpp \
	src/lexer/lexer.cpp \
	src/runtime/io.cpp \
	src/runtime/value.cpp \
	src/runtime/gc.cpp \
	src/runtime/builtins/int.cpp \
	src/runtime/builtins/str.cpp \
	src/runtime/builtins/bool.cpp \
	src/runtime/builtins/float.cpp \
	src/runtime/builtins/dispatch.cpp \
	src/runtime/builtins/block.cpp \
	src/runtime/builtins/array.cpp \
	src/runtime/builtins/nil.cpp \
	src/sema/sema.cpp \
	src/sema/builtins.cpp \
	src/sema/class_table.cpp \
	src/sema/resolver.cpp

envoi: $(SRC)
	g++ $(CXXFLAGS) $(SRC) -o envoi
