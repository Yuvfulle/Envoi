#pragma once

#include "../value.h"

#include <optional>
#include <string>
#include <vector>

namespace envoi::interp { class Interpreter; }

namespace envoi::run_time::builtins {

std::optional<Value> try_int(interp::Interpreter& Interp, Value& receiver,const std::string& name, std::vector<Value>& args);

std::optional<Value> try_float(interp::Interpreter& Interp, Value& receiver,const std::string& name, std::vector<Value>& args);

std::optional<Value> try_array(interp::Interpreter& Interp, Value& receiver,const std::string& name, std::vector<Value>& args);

std::optional<Value> try_nil(interp::Interpreter& Interp, Value& receiver,const std::string& name, std::vector<Value>& args);

std::optional<Value> try_str(interp::Interpreter& Interp, Value& receiver,const std::string& name, std::vector<Value>& args);

std::optional<Value> try_bool(interp::Interpreter& Interp, Value& receiver,const std::string& name, std::vector<Value>& args);

std::optional<Value> try_block(interp::Interpreter& Interp, Value& receiver,const std::string& name, std::vector<Value>& args);

} // namespace envoi::rt::builtins
