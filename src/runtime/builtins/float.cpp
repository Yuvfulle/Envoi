#include "internal.h"

#include "../error.h"
#include "../heap.h"
#include "../value.h"
#include "helpers.h"
#include "../../interp/interpreter.h"

#include <cmath>
#include <optional>
#include <string>
#include <vector>

namespace envoi::run_time::builtins {


long long float_to_int_or_throw(double x) {
    double t = std::trunc(x);

    const double upper =  9223372036854775808.0;

    const double lower = -9223372036854775808.0;

    if (t >= upper || t < lower) {
        raise_argument("Float.to_int: value out of Int range");
    }

    return static_cast<long long>(t);
}

void require_float(const char* who, const std::vector<Value>& args) {
    check_param_count(who, args.size(), 1);

    if (!args[0].is_float()) {
        raise_argument(std::string("Float.") + who + " expects Float, got " + type_name(args[0]));
    }
}


std::optional<Value> try_float(interp::Interpreter& Interp, Value& receiver,const std::string& name, std::vector<Value>& args) {
    if (name == "__add__") { 
        require_float("__add__", args); 

        return Value::floating(receiver.f + args[0].f); 
    }

    if (name == "__sub__") { 
        require_float("__sub__", args); 
        
        return Value::floating(receiver.f - args[0].f); 
    }

    if (name == "__mul__") { 
        require_float("__mul__", args); 

        return Value::floating(receiver.f * args[0].f); 
    }

    if (name == "__div__") {
        require_float("__div__", args);

        return Value::floating(receiver.f / args[0].f);
    }


    if (name == "__lt__") { 
        require_float("__lt__", args);

        return Value::boolean(receiver.f <  args[0].f); 
    }

    if (name == "__gt__") { 
        require_float("__gt__", args); 

        return Value::boolean(receiver.f >  args[0].f); 
    }

    if (name == "__le__") { 
        require_float("__le__", args); 

        return Value::boolean(receiver.f <= args[0].f); 
    }

    if (name == "__ge__") { 
        require_float("__ge__", args); 


        return Value::boolean(receiver.f >= args[0].f); 
    }

    if (name == "__eq__") {
        check_param_count("__eq__", args.size(), 1);

        if (!args[0].is_float()) {
            return Value::boolean(false);
        }

        return Value::boolean(receiver.f == args[0].f);
    }

    if (name == "negate") {
        check_param_count("negate", args.size(), 0);

        return Value::floating(-receiver.f);
    }

    if (name == "abs") {
        check_param_count("abs", args.size(), 0);

        return Value::floating(std::fabs(receiver.f));
    }

    if (name == "to_int") {
        check_param_count("to_int", args.size(), 0);

        return Value::integer(float_to_int_or_throw(receiver.f));
    }

    if (name == "to_string") {
        check_param_count("to_string", args.size(), 0);

        return Value::string(Interp.heap().alloc<Str>(builtin_to_string(receiver)));
    }

    return std::nullopt;
}

}
