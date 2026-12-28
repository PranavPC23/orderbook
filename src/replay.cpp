#include "orderbook/replay.h"

#include <cctype>
#include <charconv>
#include <format>
#include <stdexcept>
#include <string>
#include <vector>

#include "orderbook/order.h"
#include "orderbook/order_book.h"
#include "orderbook/trade.h"

namespace orderbook {

namespace {

void to_upper(std::string& s) {
    for (char& c : s) {
        c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    }
}
std::vector<std::string_view> split(const std::string_view line) {
    std::vector<std::string_view> pieces;
    std::size_t start = line.find_first_not_of(' ');
    while (start != std::string_view::npos) {
        std::size_t end = line.find_first_of(' ', start);
        pieces.push_back(line.substr(start, end - start));
        start = line.find_first_not_of(' ', end);
    }
    return pieces;
}

template <typename T>
T parse_number(std::string_view text, std::string_view field) {
    T value{};
    auto [ptr, ec] = std::from_chars(text.data(), text.data() + text.size(), value);
    if (ec == std::errc()) {
        if (ptr != (text.data() + text.size()))
            throw std::runtime_error(std::format("Could not parse {}: {}", field, text));
    } else if (ec == std::errc::invalid_argument)
        throw std::runtime_error(std::format("Could not parse {}: {}", field, text));
    else if (ec == std::errc::result_out_of_range)
        throw std::runtime_error(
            std::format("Could not parse {}: {} is out of range", field, text));
    return value;
}
Side parse_side(std::string_view text) {
    std::string str{text};
    to_upper(str);
    if (str == "BUY")
        return Side::Buy;
    else if (str == "SELL")
        return Side::Sell;
    else
        throw std::runtime_error(std::format("Could not parse side: unknown keyword {}", text));
}
}  // namespace

ReplaySummary replay(std::istream& in) {
    std::string line;
    OrderBook book{};
    ReplaySummary summary{};
    std::uint64_t line_count{0};
    while (std::getline(in, line)) {
        line_count++;
        Event event{};
        if (line.find_first_not_of(' ') == std::string::npos) continue;
        try {
            event = parse_line(line);
        } catch (const std::runtime_error& e) {
            summary.err = std::format("{} on line {}", e.what(), line_count);
            break;
        }
        summary.events++;
        if (std::holds_alternative<NewLimitOrder>(event)) {
            auto new_order = std::get<NewLimitOrder>(event);
            try {
                Order o{new_order.id, new_order.side, new_order.price, new_order.quantity};
                std::vector<Trade> trades = book.add(o);
                summary.trades += trades.size();
                for (Trade trade: trades) summary.traded_quantity += trade.quantity;
            } catch (const std::invalid_argument&) {
                summary.rejected_orders++;
            }
        }
        else {
            auto cancel_order = std::get<CancelOrder>(event);
            auto cancel_qty = book.cancel(cancel_order.id);
            if (cancel_qty == std::nullopt) summary.cancels_not_found++;
        }
    }
    // getline also stops on a read error, not only at the end of the file
    if (in.bad()) summary.err = std::format("Could not read past line {}", line_count);
    summary.resting_orders = book.size();
    summary.best_ask = book.best_ask();
    summary.best_bid = book.best_bid();
    return summary;
}

Event parse_line(std::string_view line) {
    std::vector<std::string_view> pieces = split(line);
    if (pieces.empty()) throw std::runtime_error("Could not parse: empty line");
    std::string order_type_string(pieces[0]);
    to_upper(order_type_string);
    if (order_type_string == "LIMIT") {
        if (pieces.size() > 5)
            throw std::runtime_error(std::format(
                "Could not parse LIMIT order: more than 5 fields supplied, received {} fields",
                pieces.size()));
        else if (pieces.size() < 5)
            throw std::runtime_error(std::format(
                "Could not parse LIMIT order: less than 5 fields supplied, received {} fields",
                pieces.size()));
        NewLimitOrder o{};
        o.id = parse_number<OrderID>(pieces[1], "id");
        o.side = parse_side(pieces[2]);
        o.price = parse_number<Price>(pieces[3], "price");
        o.quantity = parse_number<Quantity>(pieces[4], "quantity");
        return o;
    } else if (order_type_string == "CANCEL") {
        if (pieces.size() > 2)
            throw std::runtime_error(std::format(
                "Could not parse CANCEL order: more than 2 fields supplied, received {} fields",
                pieces.size()));
        else if (pieces.size() < 2)
            throw std::runtime_error(std::format(
                "Could not parse CANCEL order: less than 2 fields supplied, received {} fields",
                pieces.size()));
        CancelOrder o{};
        o.id = parse_number<OrderID>(pieces[1], "id");
        return o;
    } else
        throw std::runtime_error(
            std::format("Could not parse: Unidentified Order Type Keyword {}", pieces[0]));
}
}  // namespace orderbook