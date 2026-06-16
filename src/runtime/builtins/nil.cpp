#include "internal.h"

#include "../heap.h"
#include "../value.h"
#include "helpers.h"
#include "../../interp/interpreter.h"

#include <optional>
#include <string>
#include <vector>

namespace envoi::run_time::builtins {

std::optional<Value> try_nil(interp::Interpreter& Interp, Value& receiver,const std::string& name, std::vector<Value>& args) {
    if (name == "__eq__") {
        check_param_count("__eq__", args.size(), 1);

        return Value::boolean(args[0].is_nil());
    }

    if (name == "to_string") {
        check_param_count("to_string", args.size(), 0);

        return Value::string(Interp.heap().alloc<Str>(builtin_to_string(receiver)));
    }

    return std::nullopt;
}

}
