// Parsing and formatting for money amounts.
//
// Everything is kept in whole cents internally. Users type amounts like
// "250" or "99.95", and we turn those into integers here so the rest of
// the code never touches floating point.

#include "bank/money.hpp"

#include "text.hpp"

#include <cctype>

namespace bank {

std::optional<Cents> parse_money(std::string_view input) {
    constexpr Cents kMaxWhole = 1'000'000'000'000;  // one trillion per entry is plenty
    std::string_view s = text::trim(input);

    Cents whole = 0;
    Cents fraction = 0;
    int fraction_digits = 0;
    bool seen_dot = false;
    bool seen_digit = false;

    for (char c : s) {
        if (c == '.') {
            if (seen_dot) return std::nullopt;
            seen_dot = true;
        } else if (std::isdigit(static_cast<unsigned char>(c))) {
            seen_digit = true;
            int digit = c - '0';
            if (seen_dot) {
                if (++fraction_digits > 2) return std::nullopt;
                fraction = fraction * 10 + digit;
            } else {
                whole = whole * 10 + digit;
                if (whole > kMaxWhole) return std::nullopt;
            }
        } else {
            return std::nullopt;
        }
    }
    if (!seen_digit) return std::nullopt;
    if (fraction_digits == 1) fraction *= 10;
    return whole * 100 + fraction;
}

std::string format_money(Cents amount, bool group_thousands) {
    bool negative = amount < 0;
    Cents abs = negative ? -amount : amount;

    std::string whole = std::to_string(abs / 100);
    if (group_thousands) {
        for (int i = static_cast<int>(whole.size()) - 3; i > 0; i -= 3) whole.insert(i, ",");
    }
    Cents cents = abs % 100;
    std::string fraction = (cents < 10 ? "0" : "") + std::to_string(cents);
    return (negative ? "-" : "") + whole + "." + fraction;
}

}  // namespace bank
