#include "internal.h"

#include "../error.h"
#include "../heap.h"
#include "../value.h"
#include "helpers.h"
#include "../../interp/interpreter.h"

#include <optional>
#include <string>
#include <vector>

namespace envoi::run_time::builtins {

std::optional<Value> try_bool(interp::Interpreter& Interp,Value& receiver,const std::string& name,std::vector<Value>& args) {
    if (name == "__eq__") {
        check_param_count("__eq__", args.size(), 1);

        return Value::boolean(args[0].is_bool() && receiver.b == args[0].b);
    }

    if (name == "not") {
        check_param_count("not", args.size(), 0);

        return Value::boolean(!receiver.b);
    }

    if (name == "if_true") {
        check_param_count("if_true", args.size(), 1);
        check_arg_tag("if_true", 0, Tag::Block, "Block", args[0]);

        if (receiver.b) {
            std::vector<Value> empty;

            return Interp.call_block_checked(args[0].blk, empty, "Bool.if_true");
        }

        return Value::nil();
    }

    if (name == "if_false") {
        check_param_count("if_false", args.size(), 1);
        check_arg_tag("if_false", 0, Tag::Block, "Block", args[0]);

        if (!receiver.b) {
            std::vector<Value> empty;

            return Interp.call_block_checked(args[0].blk, empty, "Bool.if_false");
        }

        return Value::nil();
    }

    if (name == "if_else") {
        check_param_count("if_else", args.size(), 2);
        
        check_arg_tag("if_else", 0, Tag::Block, "Block", args[0]);
        check_arg_tag("if_else", 1, Tag::Block, "Block", args[1]);

        std::vector<Value> empty;
        Block* block_to_call = nullptr;

        if (receiver.b) {
            block_to_call = args[0].blk;
        } else {
            block_to_call = args[1].blk;
        }

        return Interp.call_block_checked(block_to_call, empty, "Bool.if_else");
    }

    if (name == "and") {
        check_param_count("and", args.size(), 1);
        check_arg_tag("and", 0, Tag::Block, "Block", args[0]);

        if (!receiver.b) return Value::boolean(false);

        std::vector<Value> empty;
        Value result = Interp.call_block_checked(args[0].blk, empty, "Bool.and");

        if (!result.is_bool()) {
            raise_argument("Bool.and: block must return Bool, got " + type_name(result));
        }

        return result;
    }

    if (name == "or") {
        check_param_count("or", args.size(), 1);
        check_arg_tag("or", 0, Tag::Block, "Block", args[0]);

        if (receiver.b) {
            return Value::boolean(true);
        }

        std::vector<Value> empty;
        Value result = Interp.call_block_checked(args[0].blk, empty, "Bool.or");

        if (!result.is_bool()) {
            raise_argument("Bool.or: block must return Bool, got " + type_name(result));
        }

        return result;
    }

    if (name == "to_string") {
        check_param_count("to_string", args.size(), 0);

        return Value::string(Interp.heap().alloc<Str>(builtin_to_string(receiver)));
    }

    return std::nullopt;
}

}
