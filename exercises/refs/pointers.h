#pragma once

#include <optional>
#include <vector>

namespace exercises {
    const double* find_first_above(const std::vector<double>& values, double threshold);
    bool safe_divide(int numerator, int denominator, int& quotient);
    std::optional<int> divide(int numerator, int denominator);
    void reset_if_present(int* target);
}
