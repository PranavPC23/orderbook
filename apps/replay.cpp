#include "orderbook/replay.h"

#include <fstream>
#include <iostream>
#include <optional>
#include <string>

namespace {

std::string price_or_none(std::optional<orderbook::Price> price) {
    return price ? std::to_string(*price) : "none";
}

void print_summary(const orderbook::ReplaySummary& summary) {
    std::cout << "events            " << summary.events << '\n'
              << "trades            " << summary.trades << '\n'
              << "traded quantity   " << summary.traded_quantity << '\n'
              << "rejected orders   " << summary.rejected_orders << '\n'
              << "cancels not found " << summary.cancels_not_found << '\n'
              << "resting orders    " << summary.resting_orders << '\n'
              << "best bid          " << price_or_none(summary.best_bid) << '\n'
              << "best ask          " << price_or_none(summary.best_ask) << '\n';
}

}  // namespace

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "USAGE replay <filename>\n";
        return 1;
    }
    std::ifstream file(argv[1]);
    if (!file) {
        std::cerr << "Could not open the file to replay: " << argv[1] << '\n';
        return 1;
    }
    orderbook::ReplaySummary summary = orderbook::replay(file);
    print_summary(summary);
    if (!summary.err.empty()) {
        std::cerr << summary.err << '\n';
        return 1;
    }
    return 0;
}