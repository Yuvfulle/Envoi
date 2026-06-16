#pragma once

#include <string>

namespace envoi { class Reporter; }

namespace envoi::sema {

class ClassTable;

void analyze(const std::string& filename, Reporter& reporter, ClassTable& class_table);

}
