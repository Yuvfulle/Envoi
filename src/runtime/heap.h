#pragma once

#include "gc.h"

#include <cstdint>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace envoi { 
    struct BlockLit; 
}

namespace envoi::sema { 
    struct ClassInfo; 
}

namespace envoi::interp { 
    class Env; 
}

namespace envoi::run_time {

struct Cell : public GcObject {
    Value value;

    explicit Cell(Value val) : value(val) {}

    void trace(Marker& visitor) override {
        visitor.mark_value(value);
    }

    const char* gc_type_name() const override { 
        return "Cell"; 
    }
};


struct Str : public GcObject {
    std::string data;         
    Str() = default;
    explicit Str(std::string str) : data(std::move(str)) {}

    void trace(Marker&) override {
    }
    
    const char* gc_type_name() const override { 
        return "Str"; 
    }
};

struct Array : public GcObject {
    std::vector<Value> elements;

    void trace(Marker& visitor) override {
        for (Value& element : elements) {
            visitor.mark_value(element);
        }
    }
    const char* gc_type_name() const override { 
        return "Array"; 
    }

};

struct Object : public GcObject {
    sema::ClassInfo* cls = nullptr;

    std::unordered_map<std::string, Value> fields;

    void trace(Marker& visitor) override {
        for (auto& field : fields) {
            visitor.mark_value(field.second);
        }
    }
    const char* gc_type_name() const override;
};

struct Block : public GcObject {
    BlockLit* literal = nullptr;
    interp::Env* environment = nullptr;

    Value lexical_self;
    std::uint64_t enclosing_method_id = 0;

    std::vector<Value> bound_args;

    void trace(Marker& visitor) override;

    const char* gc_type_name() const override { 
        return "Block"; 
    }

};

}
