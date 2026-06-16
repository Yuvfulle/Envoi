#include "internal.h"

#include "../heap.h"
#include "../error.h"
#include "../value.h"
#include "helpers.h"
#include "../../interp/interpreter.h"

#include <optional>
#include <string>
#include <vector>

namespace envoi::run_time::builtins {

std::optional<Value> try_block(interp::Interpreter& Interp,Value& receiver,const std::string& name,std::vector<Value>& args) {
    if (name == "call") {
        return Interp.call_block(receiver.blk, args);
    }

    if (name == "while_true") {
        check_param_count("while_true", args.size(), 1);
        check_arg_tag("while_true", 0, Tag::Block, "Block", args[0]);

        return Interp.builtin_while_true(receiver.blk, args[0].blk);
    }

    return std::nullopt;
}

}
