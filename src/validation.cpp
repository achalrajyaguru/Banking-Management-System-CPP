// Input validation for customer profiles.
//
// These checks are deliberately simple (no regex, no external libs). They
// catch the common mistakes - typos in emails, letters in phone numbers,
// impossible dates - without trying to be a full RFC-compliant validator.

#include "validation.hpp"

#include "bank/bank.hpp"
#include "text.hpp"

#include <cctype>

namespace bank::validate {
namespace {

void require_printable(std::string_view value, const std::string& field) {
    for (unsigned char c : value)
        if (std::iscntrl(c)) throw BankError(field + " contains invalid characters");
}

std::string bounded(std::string_view value, const std::string& field, std::size_t max,
                    bool required) {
    value = text::trim(value);
    if (required && value.empty()) throw BankError(field + " cannot be empty");
    if (value.size() > max)
        throw BankError(field + " is too long (max " + std::to_string(max) + " characters)");
    require_printable(value, field);
    return std::string(value);
}

bool is_leap(int y) { return (y % 4 == 0 && y % 100 != 0) || y % 400 == 0; }

int days_in_month(int y, int m) {
    static const int kDays[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    return m == 2 && is_leap(y) ? 29 : kDays[m - 1];
}

}  // namespace

std::string name(std::string_view value, const std::string& field) {
    return bounded(value, field, 40, true);
}

std::string email(std::string_view value) {
    std::string e = text::lower(bounded(value, "Email", 60, true));
    std::size_t at = e.find('@');
    bool ok = at != std::string::npos && at > 0 && e.find('@', at + 1) == std::string::npos &&
              e.find(' ') == std::string::npos;
    if (ok) {
        std::string domain = e.substr(at + 1);
        std::size_t dot = domain.find('.');
        ok = dot != std::string::npos && dot > 0 && domain.back() != '.';
    }
    if (!ok) throw BankError("Email '" + e + "' is not valid (expected name@example.com)");
    return e;
}

std::string phone(std::string_view value) {
    std::string p = bounded(value, "Phone", 20, true);
    int digits = 0;
    for (char c : p) {
        if (std::isdigit(static_cast<unsigned char>(c)))
            ++digits;
        else if (std::string_view(" -+()").find(c) == std::string_view::npos)
            throw BankError("Phone may only contain digits, spaces and + - ( )");
    }
    if (digits < 7 || digits > 15) throw BankError("Phone must have 7 to 15 digits");
    return p;
}

std::string date_of_birth(std::string_view value, std::time_t now) {
    std::string d = bounded(value, "Date of birth", 10, true);
    auto bad = [&] { return BankError("Date of birth '" + d + "' must be a real date as YYYY-MM-DD"); };
    if (d.size() != 10 || d[4] != '-' || d[7] != '-') throw bad();
    auto y = text::parse_int<int>(std::string_view(d).substr(0, 4));
    auto m = text::parse_int<int>(std::string_view(d).substr(5, 2));
    auto day = text::parse_int<int>(std::string_view(d).substr(8, 2));
    if (!y || !m || !day || *y < 1900 || *m < 1 || *m > 12 || *day < 1 ||
        *day > days_in_month(*y, *m))
        throw bad();

    std::tm today = *std::localtime(&now);
    int ty = today.tm_year + 1900, tmon = today.tm_mon + 1, td = today.tm_mday;
    bool birthday_passed = tmon > *m || (tmon == *m && td >= *day);
    int age = ty - *y - (birthday_passed ? 0 : 1);
    if (age < 0) throw BankError("Date of birth cannot be in the future");
    if (age < 18) throw BankError("Customer must be at least 18 years old");
    return d;
}

std::string address(std::string_view value) { return bounded(value, "Address", 100, false); }

}  // namespace bank::validate
