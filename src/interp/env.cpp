#include "env.h"

namespace envoi::interp {

run_time::Cell* Env::declare(const std::string& name, run_time::Value initial) {
    run_time::Cell* cell = heap_->alloc<run_time::Cell>(initial);

    cells_.push_back(std::make_pair(name, cell));
    
    return cell;
}

run_time::Cell* Env::find(const std::string& name) {
    Env* current_env = this;

    while(current_env) {
        for (auto& [name_cell, cell] : current_env->cells_) {
            if (name_cell == name) {
                return cell;
            }
        }
        current_env = current_env->parent_;
    }
    return nullptr;
}

void Env::trace(run_time::Marker& marker) {
    if (parent_) {
        marker.mark(parent_);
    }
    for (auto& [name_cell, cell] : cells_){
        marker.mark(cell);
    }
}

}
