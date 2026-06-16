#pragma once

#include "../runtime/gc.h"
#include "../runtime/heap.h"

#include <string>
#include <utility>
#include <vector>
     
namespace envoi::interp {

class Env : public run_time::GcObject {
public:
    Env(run_time::Heap& heap, Env* parent): heap_(&heap), parent_(parent) {}

    run_time::Cell* declare(const std::string& name, run_time::Value initial);

    run_time::Cell* find(const std::string& name);

    void trace(run_time::Marker& v) override;
    
    const char* gc_type_name() const override { 
        return "Env"; 
    }

private:
    run_time::Heap* heap_;
    Env* parent_ = nullptr;
    std::vector<  std::pair<std::string, run_time::Cell*>  > cells_;
};

}
