#pragma once

#include <cstddef>
#include <iosfwd>
#include <string>
#include <vector>

namespace envoi {

enum class Level {
    Error,
    Warning,
    Info,
};

struct Location {
    std::string filename;
    int line = 1;
    int column = 1;
};

struct Issue {
    Level level = Level::Error;
    Location location;
    std::string message;
};

class Reporter {
public:
    Reporter() = default;

    void error(Location loc, std::string msg);

    bool has_errors() const {
        return !issues_.empty();
    }
    std::size_t error_count() const {
        return issues_.size();
    }

    const std::vector<Issue>& issues() const {
        return issues_;
    }

    void print_all(std::ostream& out) const;

private:
    std::vector<Issue> issues_;
};

}
