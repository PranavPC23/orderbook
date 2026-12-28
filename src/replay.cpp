#include "orderbook/replay.h"

namespace orderbook {

ReplaySummary replay([[maybe_unused]] std::istream& in) {
    return ReplaySummary{};
}
Event parse_line([[maybe_unused]] std::string_view line) {
    return Event{};
}
}