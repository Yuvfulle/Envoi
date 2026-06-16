#pragma once

#include <string>

namespace envoi {

class Source {
public:
    Source(std::string filename, std::string text);

    static Source load_file(const std::string& path);

    const std::string& filename() const{ 
        return filename_; 
    }

    const std::string& text() const{ 

        return text_; 
    }

private:
    std::string filename_;
    std::string text_;
};

}
