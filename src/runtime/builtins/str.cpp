#include "internal.h"

#include "../error.h"
#include "../gc.h"
#include "../heap.h"
#include "../value.h"
#include "helpers.h"
#include "../../interp/interpreter.h"

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace envoi::run_time::builtins {

std::optional<Value> try_str(interp::Interpreter& Interp, Value& receiver,const std::string& name, std::vector<Value>& args) {
    Heap& heap = Interp.heap();

    if (name == "__add__") {
        check_param_count("__add__", args.size(), 1);

        if (!args[0].is_str()) {
            raise_argument("String.__add__ expects String but got " + type_name(args[0]));
        }

        Str* out = heap.alloc<Str>();

        out->data.reserve(receiver.s->data.size() + args[0].s->data.size());

        out->data += receiver.s->data;
        out->data += args[0].s->data;

        return Value::string(out);
    }

    if (name == "__eq__") {
        check_param_count("__eq__", args.size(), 1);

        if (!args[0].is_str()) {
            return Value::boolean(false);
        }

        return Value::boolean(receiver.s->data == args[0].s->data);
    }

    if (name == "length") {
        check_param_count("length", args.size(), 0);

        return Value::integer(receiver.s->data.size());//потом статикатс а то ругается
    }

    if (name == "__get_index__") {
        check_param_count("__get_index__", args.size(), 1);

        if (!args[0].is_int()) {
            raise_argument("String.__get_index__ expects Int index, got " + type_name(args[0]));
        }

        const std::string& data = receiver.s->data;
        long long idx = args[0].i;

        if (idx < 0 || static_cast<std::size_t>(idx) >= data.size()) {
            raise_index_oob("String index " + std::to_string(idx) + " out of bounds [0, " + std::to_string(data.size()) + ")");
        }

        Str* out = heap.alloc<Str>();
        out->data.push_back(data[idx]);//ругань

        return Value::string(out);
    }

    if (name == "substring") {
        check_param_count("substring", args.size(), 2);

        if (!args[0].is_int()) {
            raise_argument("String.substring expects Int for argument 1, got " + type_name(args[0]));
        }

        if (!args[1].is_int()) {
            raise_argument("String.substring expects Int for argument 2, got " + type_name(args[1]));
        }

        const std::string& data = receiver.s->data;

        long long start = args[0].i;
        long long end   = args[1].i;

        if (start < 0 || end < start || end > data.size()) {
            raise_index_oob("String.substring [" + std::to_string(start) + ", " + std::to_string(end) + ") out of bounds [0, " + std::to_string(data.size()) + "]");
        }

        Str* out = heap.alloc<Str>();
        out->data = data.substr(start, (end - start));//ругается

        return Value::string(out);
    }

    if (name == "split") {
        check_param_count("split", args.size(), 1);

        if (!args[0].is_str()) {
            raise_argument("String.split expects String delimiter, got " + type_name(args[0]));
        }

        const std::string& data = receiver.s->data;

        const std::string& delim = args[0].s->data;

        if (delim.empty()) {
            raise_argument("String.split: delimiter must be non-empty");
        }


        Array* array = heap.alloc<Array>();
        std::size_t pos = 0;

        while (true) {
            std::size_t found = data.find(delim, pos);
            Str* piece = heap.alloc<Str>();

            if (found == std::string::npos) {
                piece->data = data.substr(pos,data.size() - pos);
                array->elements.push_back(Value::string(piece));
                break;
            }

            piece->data = data.substr(pos, found - pos);
            array->elements.push_back(Value::string(piece));
            pos = found + delim.size();
        }

        return Value::array(array);
    }

    if (name == "to_string") {
        check_param_count("to_string", args.size(), 0);

        return receiver;
    }

    return std::nullopt;
}

}
