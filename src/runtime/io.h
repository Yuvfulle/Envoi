#pragma once

#include "value.h"

#include <string>
#include <vector>

namespace envoi::run_time {

class Heap;

void set_program_args(std::vector<std::string> args);

Value call_console_method(Heap& heap, const std::string& name, std::vector<Value>& args);
Value call_system_method (Heap& heap, const std::string& name, std::vector<Value>& args);

}
