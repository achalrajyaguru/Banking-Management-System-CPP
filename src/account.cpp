// String names for the account and transaction enums. These names are
// what ends up in the data file, so don't rename them casually - old
// files would stop loading.

#include "bank/account.hpp"

#include <array>
#include <utility>

namespace bank {
namespace {

constexpr std::array<std::pair<AccountType, const char*>, 2> kAccountTypes{{
    {AccountType::Savings, "Savings"},
    {AccountType::Checking, "Checking"},
}};

constexpr std::array<std::pair<TxType, const char*>, 6> kTxTypes{{
    {TxType::Open, "Open"},
    {TxType::Deposit, "Deposit"},
    {TxType::Withdrawal, "Withdrawal"},
    {TxType::TransferIn, "TransferIn"},
    {TxType::TransferOut, "TransferOut"},
    {TxType::Interest, "Interest"},
}};

template <typename Enum, std::size_t N>
std::string name_of(const std::array<std::pair<Enum, const char*>, N>& table, Enum value) {
    for (const auto& [e, name] : table)
        if (e == value) return name;
    return "Unknown";
}

template <typename Enum, std::size_t N>
std::optional<Enum> value_of(const std::array<std::pair<Enum, const char*>, N>& table,
                             std::string_view text) {
    for (const auto& [e, name] : table)
        if (text == name) return e;
    return std::nullopt;
}

}  // namespace

std::string to_string(AccountType type) { return name_of(kAccountTypes, type); }
std::string to_string(TxType type) { return name_of(kTxTypes, type); }

std::optional<AccountType> account_type_from_string(std::string_view text) {
    return value_of(kAccountTypes, text);
}

std::optional<TxType> tx_type_from_string(std::string_view text) {
    return value_of(kTxTypes, text);
}

}  // namespace bank
