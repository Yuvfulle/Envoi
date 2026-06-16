#pragma once
#include "../value.h"

#include <string>
#include <vector>

namespace envoi::interp { class Interpreter; }

namespace envoi::run_time {

Value dispatch_builtin(interp::Interpreter& Interp,Value& receiver,const std::string& name,std::vector<Value>& args);

[[noreturn]] void raise_non_instantiable(const std::string& class_name);

}
