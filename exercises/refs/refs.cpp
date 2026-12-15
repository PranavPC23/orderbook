#include "refs.h"

#include <string>
#include <vector>

namespace exercises {
void scale(std::vector<double>& values, double factor) {
    for (double& v : values) v *= factor;
}
double sum(const std::vector<double>& values) {
    double ans = 0.0;
    for (const double v : values) ans += v;
    return ans;
}
const std::string& longer(const std::string& a, const std::string& b) {
    if (a.length() >= b.length())
        return a;
    return b;
}
}  // namespace exercises