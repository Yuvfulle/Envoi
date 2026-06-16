#include "source.h"

#include <fstream>
#include <sstream>
#include <stdexcept>

namespace envoi {

Source::Source(std::string filename, std::string text): filename_(std::move(filename)), text_(std::move(text)) {}

Source Source::load_file(const std::string& path) {
    std::ifstream file(path, std::ios::binary);
    if (!file) throw std::runtime_error("Failed to open file: " + path);

    std::stringstream buf;
    buf << file.rdbuf();
    
    return Source(path, buf.str());
}

}
