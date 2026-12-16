#include "string_utils.h"
namespace exercises {
std::string_view trim(std::string_view s) {
    std::size_t start = s.find_first_not_of(' ');
    if (start != std::string_view::npos) {
        std::size_t end = s.find_last_not_of(' ');
        return s.substr(start, end - start + 1);
    }
    return "";
}
std::vector<std::string_view> split(std::string_view line, char delim) {
    std::vector<std::string_view> pieces;
    std::size_t start = 0;
    for (std::size_t i = 0; i < line.size(); ++i) {
        if (line[i] == delim) {
            pieces.push_back(line.substr(start, i - start));
            start = i + 1;
        }
    }
    pieces.push_back(line.substr(start));
    return pieces;
}
std::string to_upper_copy(std::string_view s) {
    std::string out;
    for (char c : s) {
        if (c >= 'a' && c <= 'z')
            out +=
                static_cast<char>(c - 'a' + 'A');  // fix: no magic numbers, no int→char narrowing
        else
            out += c;
    }
    return out;
}
}  // namespace exercises