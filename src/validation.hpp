#pragma once

// Field validators. Each returns the cleaned value or throws BankError.

#include <ctime>
#include <string>
#include <string_view>

namespace bank::validate {

std::string name(std::string_view value, const std::string& field);
std::string email(std::string_view value);  // lower-cased
std::string phone(std::string_view value);
std::string date_of_birth(std::string_view value, std::time_t now);  // must be 18+
std::string address(std::string_view value);                         // may be empty

}  // namespace bank::validate
