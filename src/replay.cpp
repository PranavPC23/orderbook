#include "orderbook/replay.h"

#include <vector>

namespace orderbook {

ReplaySummary replay([[maybe_unused]] std::istream& in) {
    return ReplaySummary{};
}

std::vector<std::string_view> split(const std::string_view line) {
    std::vector<std::string_view> pieces;
    std::string_view current_str = line;
    std::size_t start = current_str.find_first_not_of(' ');
    current_str = current_str.substr(start);
    while (start < current_str.length()) {
        start = current_str.find_first_of(' ');
        pieces.push_back(current_str.substr(0, start));
        current_str = current_str.substr(start);
        start = current_str.find_last_not_of(' ');
        current_str = current_str.substr(start);
    }
    return pieces;

}
Event parse_line(std::string_view line) {
    return Event{};
}
}