#pragma once
#include <string>
#include <string_view>
#include <vector>

namespace exercises {
std::string_view trim(std::string_view s);
std::vector<std::string_view> split(std::string_view line, char delim);
std::string to_upper_copy(std::string_view s);
}  // namespace exercises