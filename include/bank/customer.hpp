#pragma once

#include <cstdint>
#include <ctime>
#include <string>

namespace bank {

using CustomerId = std::uint32_t;

// The editable part of a customer profile.
struct CustomerInfo {
    std::string first_name;
    std::string last_name;
    std::string email;
    std::string phone;
    std::string date_of_birth;  // YYYY-MM-DD
    std::string address;        // optional
};

struct Customer {
    CustomerId id = 0;
    std::time_t joined = 0;
    CustomerInfo info;

    std::string full_name() const { return info.first_name + " " + info.last_name; }
};

}  // namespace bank
