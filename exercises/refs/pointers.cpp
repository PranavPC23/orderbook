#include "pointers.h"

#include <cstddef>
#include <optional>
#include <vector>

namespace exercises {
const double* find_first_above(const std::vector<double>& values, double threshold) {
    if (values.empty()) return nullptr;
    for (std::size_t i = 0; i < values.size(); ++i) {
        if (values[i] > threshold) return &values[i];
    }
    return nullptr;
}
bool safe_divide(int numerator, int denominator, int& quotient) {
    if (denominator == 0) return false;
    quotient = numerator / denominator;
    return true;
}
std::optional<int> divide(int numerator, int denominator) {
    if (denominator == 0) return std::nullopt;
    return numerator / denominator;
}
void reset_if_present(int* target) {
    if (target) *target = 0;
}
}  // namespace exercises