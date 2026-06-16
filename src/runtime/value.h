#pragma once

#include <cstdint>
#include <string>

namespace envoi::sema { 
    struct ClassInfo; 
}

namespace envoi::run_time {

struct Str;
struct Array;
struct Block;
struct Object;

enum class Tag : std::uint8_t {
    Nil, 
    Bool, Int, Float,
    Str, 
    Array,
    Block, 
    Object, 
    Console, 
    System
};

struct Value {
    Tag tag;
    
    union {
        long long i;
        double f;
        bool b;
        Str* s;
        Array* a;
        Block* blk;
        Object* obj;
    };

    Value() : tag(Tag::Nil), i(0) {}

    static Value nil(){ 
        Value value; 
        value.tag = Tag::Nil;   
        value.i = 0;   
        return value; 
    }

    static Value boolean(bool init){ 
        Value value; 
        value.tag = Tag::Bool;  
        value.b = init;   
        return value; 
    }

    static Value integer(long long init){ 
        Value value; 
        value.tag = Tag::Int;  
        value.i = init;   
        return value; 
    }

    static Value floating(double init){ 
        Value value; 
        value.tag = Tag::Float; 
        value.f = init;   
        return value; 
    }

    static Value string(Str* init){ 
        Value value; 
        value.tag = Tag::Str;  
        value.s = init;   
        return value; 
    }

    static Value array(Array* init){ 
        Value value; 
        value.tag = Tag::Array; 
        value.a = init;   
        return value; 
    }

    static Value block(Block* init){ 
        Value value; 
        value.tag = Tag::Block; 
        value.blk = init; 
        return value; 
    
    }
    static Value object(Object* init){ 
        Value value; 
        value.tag = Tag::Object;
        value.obj = init; 
        return value; 
    }
    static Value console(){ 
        Value value; 
        value.tag = Tag::Console; 
        value.i = 0; 
        return value; 
    }
    static Value system_(){ 
        Value value; 
        value.tag = Tag::System;  
        value.i = 0; 
        return value; 
    }

    bool is_nil() const {
        return tag == Tag::Nil; 
    }

    bool is_bool() const{ 
        return tag == Tag::Bool; 
    }

    bool is_int()const { 
        return tag == Tag::Int; 
    }

    bool is_float()const { 
        return tag == Tag::Float; 
    }

    bool is_str()const { 
        return tag == Tag::Str; 
    }
};

std::string type_name(const Value& value);

bool value_is_class(const Value& value, const std::string& class_name);

std::string builtin_to_string(const Value& value);

bool same_identity(const Value& a, const Value& b);

}
