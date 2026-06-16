#include "builtins.h"

#include "../error.h"
#include "../value.h"
#include "helpers.h"
#include "internal.h"
#include "../../interp/interpreter.h"

#include <optional>
#include <string>
#include <vector>

namespace envoi::run_time {

[[noreturn]] void raise_non_instantiable(const std::string& cls) {
    raise_argument("class '" + cls + "' is not instantiable through 'new' ");
}

Value dispatch_builtin(interp::Interpreter& Interp,Value& receiver,const std::string& name,std::vector<Value>& args) {
    namespace builtin = ::envoi::run_time::builtins;

    std::optional<Value> result;

    switch (receiver.tag) {
        case Tag::Int:
            result = builtin::try_int(Interp, receiver, name, args); 
            break;

        case Tag::Float:
            result = builtin::try_float(Interp, receiver, name, args); 
            break;

        case Tag::Bool:   
            result = builtin::try_bool (Interp, receiver, name, args); 
            break;

        case Tag::Str:    
            result = builtin::try_str  (Interp, receiver, name, args); 
            break;

        case Tag::Array:  
            result = builtin::try_array(Interp, receiver, name, args); 
            break;

        case Tag::Block:  
            result = builtin::try_block(Interp, receiver, name, args); 
            break;

        case Tag::Nil:    
            result = builtin::try_nil(Interp, receiver, name, args); 
            break;

        case Tag::Object:
            break;
        case Tag::Console:
        case Tag::System:
            // Console/System в io
            break;
    }

    if (result) {
        return *result;
    }

    if (name == "identical_to") {
        builtin::check_param_count("identical_to", args.size(), 1);

        return Value::boolean(same_identity(receiver, args[0]));
    }

    if (name == "__eq__") {
        builtin::check_param_count("__eq__", args.size(), 1);

        return Value::boolean(same_identity(receiver, args[0]));
    }

    raise_no_method("method '" + name + "' is not defined on " + type_name(receiver));
}

}
