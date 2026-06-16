#include "io.h"
#include "gc.h"
#include "heap.h"
#include "signals.h"

#include <iostream>
#include <string>

namespace envoi::run_time {

std::vector<std::string> g_args;

void set_program_args(std::vector<std::string> args) {
    g_args = std::move(args);
}

Value call_console_method(Heap& heap, const std::string& name, std::vector<Value>& args) {
    if (name == "print") {
        if (args.size() != 1) {
            raise_argument("Console.print expects 1 argument, got " + std::to_string(args.size()));
        }

        std::cout << builtin_to_string(args[0]) << '\n';

        return Value::nil();
    }
    if (name == "input") {
        if (!args.empty()) {
            raise_argument("Console.input expects 0 arguments, got " + std::to_string(args.size()));
        }

        std::string line;

        if (!std::getline(std::cin, line)) {
            return Value::string(heap.alloc<Str>(""));
        }
        
        return Value::string(heap.alloc<Str>(std::move(line)));
    }

    raise_no_method("method '" + name + "' is not defined on Console");

}

Value call_system_method(Heap& heap, const std::string& name, std::vector<Value>& args) {
    if (name == "args") {
        if (!args.empty()) {
            raise_argument("System.args expects 0 arguments, got " + std::to_string(args.size()));
        }

        Array* arr = heap.alloc<Array>();

        arr->elements.reserve(g_args.size());

        for (const auto& sys_argument : g_args) {
            arr->elements.push_back(Value::string(heap.alloc<Str>(sys_argument)));
        }
        return Value::array(arr);
    }
    if (name == "exit") {
        if (args.size() != 1) {
            raise_argument("System.exit expects 1 argument, got " + std::to_string(args.size()));
        }

        if (!args[0].is_int()) {
            raise_argument("System.exit requires Int, got " + type_name(args[0]));
        }

        throw ExitSig{static_cast<unsigned char>(args[0].i)};
    }
    if (name == "panic") {
        if (args.size() != 1) {
            raise_argument("System.panic expects 1 argument, got " + std::to_string(args.size()));
        }

        if (!args[0].is_str()) {
            raise_argument("System.panic requires String, got " + type_name(args[0]));
        }

        raise_panic(args[0].s->data);
    }
    
    raise_no_method("method '" + name + "' is not defined on System");
}

}
