#pragma once

#include <cstddef>
#include <cstdint>
#include <format>
#include <stdexcept>
#include <vector>

namespace orderbook::bench {
// Nearest-rank percentile of `sorted`, which must be in ascending order.
// per_mille: 500 = p50, 990 = p99, 999 = p99.9.
inline std::int64_t percentile(std::size_t per_mille, const std::vector<std::int64_t>& sorted) {
    if (per_mille > 1000)
        throw std::invalid_argument(
            std::format("Supplied per_mille: {} is greater than 1000", per_mille));
    if (per_mille == 0)
        throw std::invalid_argument(
            std::format("Supplied per_mille: {} must be atleast 1", per_mille));
    if (sorted.empty()) throw std::invalid_argument("Sorted cannot be empty");
    std::size_t idx = ((per_mille * sorted.size() + 999) / 1000) - 1;
    return sorted[idx];
}

}  // namespace orderbook::bench