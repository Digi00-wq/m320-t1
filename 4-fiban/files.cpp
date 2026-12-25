#include "files.hpp"

#include <fstream>
#include <sstream>

std::optional<std::string> readFileContents(absl::string_view path) {
    std::ifstream file{std::string(path), std::ios::binary};

    if (!file.good())
        return std::nullopt;

    std::ostringstream ss;
    ss << file.rdbuf();

    return ss.str();
}

bool writeFileContents(absl::string_view path, absl::string_view contents) {
    std::ofstream file{std::string(path), std::ios::binary};

    file.write(contents.data(), contents.size());

    if (file.good())
        return true;

    return false;
}
