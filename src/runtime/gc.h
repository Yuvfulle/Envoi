#pragma once

#include "value.h"

#include <cstddef>
#include <vector>

namespace envoi::run_time {

extern bool gc_log;
extern bool gc_stress;

class Marker;

class GcObject {
public:
    virtual ~GcObject() = default;
    virtual void trace(Marker& v) = 0;

    virtual const char* gc_type_name() const {
        return "GcObject";
    }

    bool marked = false;
};

class Marker {
public:
    void mark(GcObject* object);
    void mark_value(const Value& value);
    void mark_reachable();

private:
    std::vector<GcObject*> gray_;
};


class Heap {
public:
    Heap() = default;
    ~Heap();

    Heap(const Heap&) = delete;
    Heap& operator=(const Heap&) = delete;

    struct PrimordialRoots {
        virtual ~PrimordialRoots() = default;
        virtual void trace_roots(Marker& v) = 0;
    };

    void set_roots(PrimordialRoots* r);

    template <typename T, typename... Args>
    T* alloc(Args&&... args) {
                
        T* obj = new T(std::forward<Args>(args)...);

        objects_.push_back(obj);

        ++live_count_;
        ++allocs_since_collect_;
        ++total_allocs_;
        return obj;
    }

    void try_collect();

    std::size_t collect();

    void pin_value(Value* value);
    void unpin_value();
    void pin_values(std::vector<Value>* values);
    void unpin_values();

private:
    std::vector<GcObject*> objects_;
    PrimordialRoots* primordial_roots_ = nullptr;

    std::vector<Value*> temp_roots_;
    std::vector<std::vector<Value>*> vec_pins_;

    std::size_t live_count_ = 0;
    std::size_t allocs_since_collect_ = 0;
    std::size_t threshold_ = 2048;
    std::size_t total_allocs_ = 0;
    std::size_t total_collects_ = 0;

    void sweep();
    void trace_pins(Marker& v);
};


class PinValue {
public:
    PinValue(Heap& h, Value& v);
    ~PinValue();
    
    PinValue(const PinValue&) = delete;
    PinValue& operator=(const PinValue&) = delete;

private:
    Heap& heap_;
};

class PinValues {
public:
    PinValues(Heap& heap, std::vector<Value>& values);
    ~PinValues();

    PinValues(const PinValues&) = delete;
    PinValues& operator=(const PinValues&) = delete;

private:
    Heap& heap_;
};

}
