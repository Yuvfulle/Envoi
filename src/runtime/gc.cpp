#include "gc.h"

#include "heap.h"
#include "../interp/env.h"
#include "../sema/class_table.h"   // нужен полный тип ClassInfo для Object::gc_type_name

#include <cassert>
#include <iostream>
#include <map>
#include <string>
#include <utility>

namespace envoi::run_time {

bool gc_log    = false;
bool gc_stress = false;

const char* Object::gc_type_name() const {
    if(cls){
        return cls->name.c_str();
    }
    return "Object";

}


void Marker::mark(GcObject* obj) {
    if (!obj || obj->marked) {
        return;
    }
    obj->marked = true;
    gray_.push_back(obj);
}

void Marker::mark_value(const Value& value) {
    switch (value.tag) {
        case Tag::Str:   
            mark(value.s);
            break;

        case Tag::Array:  
            mark(value.a);
            break;

        case Tag::Block:  
            mark(value.blk); 
            break;

        case Tag::Object: 
            mark(value.obj); 
            break;

        default: 
            break;
    }
}

void Marker::mark_reachable() {
    while (!gray_.empty()) {
        GcObject* object = gray_.back();
        gray_.pop_back();
        object->trace(*this);

    }
}

void Block::trace(Marker& marker) {
    if (environment) {
        marker.mark(environment);
    }
    marker.mark_value(lexical_self);

    for (Value& value : bound_args){
        marker.mark_value(value);
    }
}


void print_deleted(const std::map<std::string, int>& counts) {
    bool first = true;
    for (const auto& [name, count] : counts) {
        if (!first) {
            std::cerr << ", ";
        }
        std::cerr << name << " * " << count;
        first = false;
    }
}



Heap::~Heap() {
    if (gc_log) {
        std::map<std::string, int> by_type;

        for (GcObject* object : objects_) {
            ++by_type[object->gc_type_name()];
        }

        std::cerr 
        << "[gc] === final ===\n"
        << "  total allocs:   " << total_allocs_   << "\n"
        << "  total collects: " << total_collects_ << "\n"
        << "  still alive:    " << live_count_     << "\n";

        for (const auto& [name, count] : by_type) {
            std::cerr << "    " << name << " * " << count << "\n";
        }

        
        const bool balanced = temp_roots_.empty() && vec_pins_.empty();

        std::cerr 
        << "  pins at end:    val=" << temp_roots_.size()
        << " vec=" << vec_pins_.size()
        << (balanced ? "  (balanced)" : " (UNBALANCED — Pin/Unpin RAII bug)")
        << "\n";
    }

    for (GcObject* object : objects_){
        delete object;
    }
}

void Heap::set_roots(PrimordialRoots* primordial) { 
    primordial_roots_ = primordial; 
}

void Heap::try_collect() {
    if (gc_stress || allocs_since_collect_ >= threshold_) {
        collect();
    }
}

std::size_t Heap::collect() {
    const std::size_t before = live_count_;
    const std::size_t allocs_before = allocs_since_collect_;
    std::map<std::string, int> freed_by_type;


    Marker marker;
    if (primordial_roots_) {
        primordial_roots_->trace_roots(marker);
    }
    trace_pins(marker);
    marker.mark_reachable();

    if (gc_log) {
        for (GcObject* object : objects_) {
            if (!object->marked) {
                ++freed_by_type[object->gc_type_name()];
            }
        }
    }
    sweep();

    allocs_since_collect_ = 0;

    threshold_ = std::max<std::size_t>(2048, live_count_ * 2);
    ++total_collects_;

    if (gc_log) {
        
        std::cerr 
        << "[gc] #" << total_collects_ << " collect: live "
        << before << " -> " << live_count_
        << "  freed " << (before - live_count_)
        << "  threshold -> " << threshold_ << "\n"
        << "  pins: val=" << temp_roots_.size()
        << " vec=" << vec_pins_.size()
        << "  allocs since last: " << allocs_before << "\n";

        if (!freed_by_type.empty()) {
            std::cerr << "  freed: ";
            print_deleted(freed_by_type);
            std::cerr << "\n";
        }

        std::map<std::string, int> live_by_type;

        for (GcObject* object : objects_){
            ++live_by_type[object->gc_type_name()];
        }

        if (!live_by_type.empty()) {
            std::cerr << "  live:  ";
            print_deleted(live_by_type);
            std::cerr << "\n";
        }
    }
    return live_count_;
}

void Heap::sweep() {
    std::vector<GcObject*> alive;
    alive.reserve(live_count_);

    for (GcObject* object : objects_) {
        if (object->marked) {
            object->marked = false;
            alive.push_back(object);
        } else {
            delete object;
            --live_count_;
        }
    }

    objects_ = std::move(alive);
}

void Heap::trace_pins(Marker& marker) {
    for (Value* value : temp_roots_){
        marker.mark_value(*value);
    }

    for (std::vector<Value>* vec : vec_pins_) {

        for (Value& val : *vec) {
            marker.mark_value(val);
        }
        
    }
}

void Heap::pin_value(Value* value){ 
    temp_roots_.push_back(value); 
}

void Heap::unpin_value(){
    temp_roots_.pop_back();
}

void Heap::pin_values(std::vector<Value>* values){ 
    vec_pins_.push_back(values); 
}
void Heap::unpin_values(){
    vec_pins_.pop_back();
}



PinValue::PinValue(Heap& heap, Value& val) : heap_(heap){ 
    heap.pin_value(&val); 
}

PinValue::~PinValue(){ 
    heap_.unpin_value(); 

}

PinValues::PinValues(Heap& heap, std::vector<Value>& values) : heap_(heap) { 
    heap.pin_values(&values); 
}

PinValues::~PinValues(){ 
    heap_.unpin_values(); 
}


}
