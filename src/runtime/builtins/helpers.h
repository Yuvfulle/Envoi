#pragma once

#include "../error.h"
#include "../value.h"

#include <cstddef>
#include <cstdint>
#include <string>

namespace envoi::run_time::builtins {

inline void check_param_count(const char* who, std::size_t got, std::size_t want) {
    if (got != want) {
        raise_argument(std::string("'") + who + "' expects " + std::to_string(want) + " args, got " + std::to_string(got));
    }
}


inline void check_arg_tag(const char* who, int idx, Tag want, const char* want_name,const Value& value) {
    if (value.tag != want) {
        raise_argument(std::string("'") + who + "' expects " + want_name + " for argument " + std::to_string(idx + 1) + ", got " + type_name(value));
    }
}


inline long long wrap_add(long long a, long long b) {
    return static_cast<long long>(static_cast<std::uint64_t>(a) + static_cast<std::uint64_t>(b));
}


inline long long wrap_sub(long long a, long long b) {
    return static_cast<long long>(static_cast<std::uint64_t>(a) - static_cast<std::uint64_t>(b));
}


inline long long wrap_mul(long long a, long long b) {
    return static_cast<long long>(static_cast<std::uint64_t>(a) * static_cast<std::uint64_t>(b));
}

inline long long wrap_neg(long long a) {
    return static_cast<long long>(static_cast<std::uint64_t>(0) - static_cast<std::uint64_t>(a));
}

}
