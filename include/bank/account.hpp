#pragma once

#include "bank/customer.hpp"
#include "bank/money.hpp"

#include <cstdint>
#include <ctime>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace bank {

using AccountNumber = std::uint32_t;

enum class AccountType { Savings, Checking };

enum class TxType { Open, Deposit, Withdrawal, TransferIn, TransferOut, Interest };

std::string to_string(AccountType type);
std::string to_string(TxType type);
std::optional<AccountType> account_type_from_string(std::string_view text);
std::optional<TxType> tx_type_from_string(std::string_view text);

struct Transaction {
    std::time_t time = 0;
    TxType type = TxType::Deposit;
    Cents amount = 0;
    Cents balance_after = 0;
    std::string note;
};

// Plain data. All changes go through Bank, which enforces the rules.
struct Account {
    AccountNumber number = 0;
    CustomerId owner = 0;
    AccountType type = AccountType::Savings;
    Cents balance = 0;
    std::time_t opened = 0;
    std::vector<Transaction> history;
};

}  // namespace bank
