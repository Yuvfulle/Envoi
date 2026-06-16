#include "internal.h"

#include "../error.h"
#include "../heap.h"
#include "../value.h"
#include "helpers.h"
#include "../../interp/interpreter.h"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace envoi::run_time::builtins {

void require_int(const char* who, const std::vector<Value>& args) {
    check_param_count(who, args.size(), 1);

    if (!args[0].is_int()) {
        raise_argument(std::string("Int.") + who + " expects Int, got " + type_name(args[0]));
    }
}


std::optional<Value> try_int(interp::Interpreter& Interp, Value& receiver,const std::string& name, std::vector<Value>& args) {
    if (name == "__add__") { 
        require_int("__add__", args); 

        return Value::integer(wrap_add(receiver.i, args[0].i)); 
    }

    if (name == "__sub__") { 
        require_int("__sub__", args); 

        return Value::integer(wrap_sub(receiver.i, args[0].i)); 
    }

    if (name == "__mul__") { 
        require_int("__mul__", args); 

        return Value::integer(wrap_mul(receiver.i, args[0].i)); 
    }

    if (name == "__div__") {
        require_int("__div__", args);

        if (args[0].i == 0) {
            raise_div_zero("Int division(/) by zero");
        }

        if (receiver.i == INT64_MIN && args[0].i == -1) {
            return Value::integer(INT64_MIN);
        }

        return Value::integer(receiver.i / args[0].i);
    }

    if (name == "__mod__") {
        require_int("__mod__", args);

        if (args[0].i == 0) {
            raise_div_zero("Int division(%) by zero");
        }

        if (receiver.i == INT64_MIN && args[0].i == -1) return Value::integer(0);

        return Value::integer(receiver.i % args[0].i);
    }

    if (name == "__lt__") { 
        require_int("__lt__", args); 

        return Value::boolean(receiver.i <  args[0].i); 
    }

    if (name == "__gt__") { 
        require_int("__gt__", args);
        
        return Value::boolean(receiver.i >  args[0].i); 
    }

    if (name == "__le__") { 
        require_int("__le__", args); 

        return Value::boolean(receiver.i <= args[0].i); 
    }

    if (name == "__ge__") { 
        require_int("__ge__", args); 

        return Value::boolean(receiver.i >= args[0].i); 

    }

    if (name == "__eq__") {
        check_param_count("__eq__", args.size(), 1);

        return Value::boolean(args[0].is_int() && receiver.i == args[0].i);
    }

    if (name == "negate") {
        check_param_count("negate", args.size(), 0);

        return Value::integer(wrap_neg(receiver.i));
    }

    if (name == "abs") {
        check_param_count("abs", args.size(), 0);

        if (receiver.i < 0) {
            return Value::integer(wrap_neg(receiver.i));
        }

        return Value::integer(receiver.i);
    }

    if (name == "to_float") {
        check_param_count("to_float", args.size(), 0);

        return Value::floating(static_cast<double>(receiver.i));
    }

    if (name == "to_string") {
        check_param_count("to_string", args.size(), 0);

        return Value::string(Interp.heap().alloc<Str>(builtin_to_string(receiver)));
    }

    return std::nullopt;
}

}
