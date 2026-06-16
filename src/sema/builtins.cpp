#include "builtins.h"

#include <string_view>

namespace envoi::sema {

constexpr std::string_view PREDEFINED_CLASS_NAMES[] = {
    "Object", "Number", "Int", "Float",
    "Bool", "String", "Array", "Block", "Nil",
    "Console", "System",
};

constexpr std::string_view BUILTIN_CLASS_NAMES[] = {
    "Object", "Number", "Int", "Float",
    "Bool", "String", "Array", "Block", "Nil",
};

constexpr std::string_view FORBIDDEN_PARENT_NAMES[] = {
    "Number", "Int", "Float",
    "Bool", "String", "Array", "Block", "Nil",
    "Console", "System",
};

constexpr std::string_view GLOBAL_OBJECT_NAMES[] = {
    "Console", "System",
};

// Имена методов, которые пользователь определять НЕ может: они принадлежат
// служебному протоколу Object/Bool/Block (идентичность, управление, вызов блока).
// Операторные дандеры (__add__ … __eq__, __get_index__/__set_index__, negate, not)
// намеренно НЕ здесь — их переопределение и есть перегрузка операторов (A.2.10):
// dispatch_method уже ищет их в цепочке пользовательского класса.
constexpr std::string_view RESERVED_METHOD_NAMES[] = {
    "identical_to",
    "if_true", "if_false", "if_else", "and", "or",
    "call", "while_true",
};

template <typename Arr>
bool contains(const Arr& array, const std::string& str) {

    for (const auto& element : array) {
        if (element == str) return true;
    }

    return false;
}

 

bool is_predefined_class_name(const std::string& str){ 
    return contains(PREDEFINED_CLASS_NAMES,str); 
}

bool is_builtin_class_name(const std::string& str){ 
    return contains(BUILTIN_CLASS_NAMES,str); 
}

bool is_forbidden_parent_name(const std::string& str){ 
    return contains(FORBIDDEN_PARENT_NAMES, str); 
}

bool is_global_object_name(const std::string& str){ 
    return contains(GLOBAL_OBJECT_NAMES,str); 
}

bool is_reserved_method_name(const std::string& str){ 
    return contains(RESERVED_METHOD_NAMES,  str); 
}

}
