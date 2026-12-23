#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace bank {

// All money is stored as whole cents (paise) so balances never pick up
// floating-point rounding errors.
using Cents = std::int64_t;

// Parses a non-negative amount such as "250", "99.9" or "99.95".
// Returns nullopt for anything else (negatives, letters, >2 decimals, huge values).
std::optional<Cents> parse_money(std::string_view text);

// Formats cents as "1,234.56" (or "1234.56" when grouping is off).
std::string format_money(Cents amount, bool group_thousands = true);

}  // namespace bank
