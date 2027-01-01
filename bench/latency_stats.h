#pragma once

#include <cstdint>
#include <vector>
#include <cstddef>
#include <format>

namespace orderbook::bench {
    std::int64_t percentile (std::size_t per_mille, const std::vector<std::int64_t>& sorted) {
        if (per_mille > 1000)
            throw std::invalid_argument(std::format("Supplied per_mille: {} is greater than 1000", per_mille));
        if (per_mille == 0)
            throw std::invalid_argument(std::format("Supplied per_mille: {} is equal to 0", per_mille));
        if (sorted.empty())
            throw std::invalid_argument("Sorted cannot be empty");
        std::size_t idx = ((per_mille * sorted.size() + 999) / 1000) - 1;
        return sorted[idx];
    }

}