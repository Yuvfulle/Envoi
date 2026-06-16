#pragma once

#include <string>

namespace envoi::sema {

// User can't define his own classes with this names
bool is_predefined_class_name(const std::string& name);

bool is_builtin_class_name(const std::string& name);

// User can't use inheritance with this classes
bool is_forbidden_parent_name(const std::string& name);

bool is_global_object_name(const std::string& name);

bool is_reserved_method_name(const std::string& name);

}
