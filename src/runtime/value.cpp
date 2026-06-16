#include "value.h"
#include "heap.h"

#include "../sema/class_table.h"

#include <cstdio>
#include <string>
#include <unordered_set>

namespace envoi::run_time {

std::string type_name(const Value& value) {
    switch (value.tag) {
        case Tag::Nil:
            return "Nil";

        case Tag::Bool:
            return "Bool";

        case Tag::Int:
            return "Int";

        case Tag::Float:
            return "Float";

        case Tag::Str:
            return "String";

        case Tag::Array:
            return "Array";

        case Tag::Block:
            return "Block";

        case Tag::Object:
            if (value.obj && value.obj->cls) {
                return value.obj->cls->name;
            }
            return "Object";
            
        case Tag::Console: 
            return "Console";

        case Tag::System:  
            return "System";
    }

    return "";
}


bool builtin_is(Tag tag, const std::string& class_name) {
    if (class_name == "Object") return true;
    switch (tag) {
        case Tag::Int:   
            return class_name == "Int" || class_name == "Number";

        case Tag::Float:
            return class_name == "Float" || class_name == "Number";

        case Tag::Bool:
            return class_name == "Bool";

        case Tag::Nil:
            return class_name == "Nil";

        case Tag::Str:
            return class_name == "String";

        case Tag::Array: 
            return class_name == "Array";

        case Tag::Block: 
            return class_name == "Block";

        case Tag::Console:

        case Tag::System:

        case Tag::Object: 
            return false;
    }
    return false;
}


bool value_is_class(const Value& value, const std::string& class_name) {
    if (value.tag == Tag::Object) {
        const sema::ClassInfo* cls = nullptr;

        if (value.obj) {
            cls = value.obj->cls;
        }

        while (cls) {
            if (cls->name == class_name) {
                return true;
            }
            cls = cls->parent_info;
        }

        return class_name == "Object";
    }
    return builtin_is(value.tag, class_name);
}

bool same_identity(const Value& left, const Value& right) {
    if (left.tag != right.tag) {
        return false;
    }

    switch (left.tag) {
        case Tag::Nil:
            return true;

        case Tag::Bool:
            return left.b == right.b;

        case Tag::Int:
            return left.i == right.i;

        case Tag::Float:
            return left.f == right.f;

        case Tag::Str:
            return left.s == right.s;

        case Tag::Array:
            return left.a == right.a;

        case Tag::Block:
            return left.blk == right.blk;

        case Tag::Object:
            return left.obj == right.obj;

        case Tag::Console:
        case Tag::System:
            return true;
    }

    return false;
}



std::string int_to_str(long long x) {
    return std::to_string(x);
}

std::string float_to_str(double x) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%.4f", x);
    std::string string(buf);

    return string;
}


std::string to_string_rec(const Value& v, std::unordered_set<const Array*>& seen);

std::string array_to_str(const Array* array, std::unordered_set<const Array*>& seen) {
    if (!array || array->elements.empty()) {
        return "[]";
    }
    if (seen.count(array)) {
        return "[...]";
    }

    seen.insert(array);

    std::string out = "[";

    for (size_t i = 0; i < array->elements.size(); ++i) {
        if (i){
            out += ", ";
        }
        out += to_string_rec(array->elements[i], seen);
    }

    out += "]";
    seen.erase(array);

    return out;
}

std::string to_string_rec(const Value& value, std::unordered_set<const Array*>& seen) {
    switch (value.tag) {
        case Tag::Nil:
            return "nil";

        case Tag::Bool:
            if (value.b) {
                return "true";
            }
            return "false";

        case Tag::Int:
            return int_to_str(value.i);

        case Tag::Float:
            return float_to_str(value.f);

        case Tag::Str:
            return value.s->data;

        case Tag::Array:
            return array_to_str(value.a, seen);

        case Tag::Block:
            return "<Block>";

        case Tag::Object: {
            std::string class_name = "Object";

            if (value.obj && value.obj->cls) {
                class_name = value.obj->cls->name;
            }
            
            return "<" + class_name + ">";
        }

        case Tag::Console:
            return "<Console>";

        case Tag::System:
            return "<System>";
    }

    return "<>";
}


std::string builtin_to_string(const Value& value) {
    std::unordered_set<const Array*> seen;
    
    return to_string_rec(value, seen);
}

}
