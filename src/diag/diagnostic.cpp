#include "diagnostic.h"

#include <ostream>
#include <utility>

namespace envoi {

const char* level_label(Level lvl) {
    switch (lvl) {
        case Level::Error: return "[Error]";
        case Level::Warning: return "[Warning]";
        case Level::Info: return "[Info]";
    }
}

void print_issue(std::ostream& out, const Issue& issue) {
    const Location& location = issue.location;

    out
    << level_label(issue.level) << ' '
    << location.filename << ':'
    << location.line << ':'
    << location.column << ": "
    << issue.message << '\n';
}

void Reporter::error(Location location, std::string msg) {
    issues_.push_back(Issue{Level::Error, std::move(location), std::move(msg)});
}

void Reporter::print_all(std::ostream& out) const {
    for (const Issue& issue : issues_) {
        print_issue(out, issue);
    }
}

}
