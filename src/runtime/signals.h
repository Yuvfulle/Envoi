#pragma once

#include "error.h"
#include "value.h"

#include <cstdint>

namespace envoi::run_time {

struct ReturnSig {
    std::uint64_t target_id;
    Value value;
};

struct StopSig {
    std::uint64_t target_id;
};

struct AgainSig {
    std::uint64_t target_id;
};

struct ExitSig {
    int code;
};

}
