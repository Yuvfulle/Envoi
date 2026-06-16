#include "internal.h"

#include "../gc.h"
#include "../heap.h"
#include "../error.h"
#include "../value.h"
#include "helpers.h"
#include "../../interp/interpreter.h"

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace envoi::run_time::builtins {

std::optional<Value> try_array(interp::Interpreter& Interp, Value& receiver,const std::string& name, std::vector<Value>& args) {
    auto* array = receiver.a;

    if (name == "length") {
        check_param_count("length", args.size(), 0);

        return Value::integer(static_cast<long long>(array->elements.size()));
    }

    if (name == "push") {
        check_param_count("push", args.size(), 1);

        array->elements.push_back(args[0]);

        return Value::nil();
    }

    if (name == "__get_index__") {
        check_param_count("__get_index__", args.size(), 1);

        if (!args[0].is_int()) {
            raise_argument("Array.__get_index__ expects Int index, got " + type_name(args[0]));
        }

        long long idx = args[0].i;
        std::size_t len = array->elements.size();

        if (idx < 0 || idx >= len) {
            raise_index_oob("Array index " + std::to_string(idx) + " is out of bounds");
        }

        return array->elements[idx];
    }

    if (name == "__set_index__") {
        check_param_count("__set_index__", args.size(), 2);

        if (!args[0].is_int()) {
            raise_argument("Array.__set_index__ expects Int index, got " + type_name(args[0]));
        }

        long long idx = args[0].i;
        std::size_t len = array->elements.size();

        if (idx < 0 || idx >= len) {
            raise_index_oob("Array index " + std::to_string(idx) + " out of bounds [0, " + std::to_string(len) + ")");
        }

        array->elements[idx] = args[1];

        return Value::nil();
    }

    if (name == "each") {
        check_param_count("each", args.size(), 1);
        check_arg_tag("each", 0, Tag::Block, "Block", args[0]);

        Block* block = args[0].blk;

        for (std::size_t i = 0; i < array->elements.size(); ++i) {

            std::vector<Value> call_args = { 
                array->elements[i] 
            };
            PinValues pin(Interp.heap(), call_args);

            Interp.call_block_checked(block, call_args, "Array.each");
        }

        return Value::nil();
    }

    if (name == "transform") {
        check_param_count("transform", args.size(), 1);
        check_arg_tag("transform", 0, Tag::Block, "Block", args[0]);

        Block* block = args[0].blk;

        Array* result = Interp.heap().alloc<Array>();

        Value result_value = Value::array(result);
        PinValue pin_result(Interp.heap(), result_value);

        std::size_t count = array->elements.size();
        result->elements.reserve(count);

        for (std::size_t i = 0; i < count; ++i) {

            std::vector<Value> call_args = { 
                array->elements[i] 
            };
            PinValues pin_args(Interp.heap(), call_args);

            result->elements.push_back(Interp.call_block_checked(block, call_args, "Array.transform"));
        }

        return result_value;
    }

    if (name == "filter") {
        check_param_count("filter", args.size(), 1);
        check_arg_tag("filter", 0, Tag::Block, "Block", args[0]);

        Block* block = args[0].blk;

        Array* result = Interp.heap().alloc<Array>();
        Value result_value = Value::array(result);
        PinValue pin_result(Interp.heap(), result_value);

        std::size_t count = array->elements.size();

        for (std::size_t i = 0; i < count; ++i) {
            std::vector<Value> call_args = { 
                array->elements[i] 
            };
            PinValues pin_args(Interp.heap(), call_args);

            Value keep = Interp.call_block_checked(block, call_args, "Array.filter");

            if (!keep.is_bool()) {
                raise_argument("Array.filter: block must return Bool, got " + type_name(keep));
            }

            if (keep.b) {
                result->elements.push_back(array->elements[i]);
            }
        }

        return result_value;
    }

    return std::nullopt;
}

}
