#pragma once

#include "bank/account.hpp"
#include "bank/customer.hpp"

#include <filesystem>
#include <map>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace bank {

// Thrown when an operation breaks a banking rule (insufficient funds,
// unknown account, invalid email, ...) or the data file cannot be used.
class BankError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

class Bank {
public:
    static constexpr CustomerId kFirstCustomerId = 1001;
    static constexpr AccountNumber kFirstAccountNumber = 100001;

    // --- Customers -------------------------------------------------------
    // Validates every field (adult date of birth, unique email, ...).
    CustomerId add_customer(CustomerInfo info);
    void update_customer(CustomerId id, CustomerInfo info);
    // A customer can only be deleted once all their accounts are closed.
    void delete_customer(CustomerId id);

    const Customer* find_customer(CustomerId id) const;
    const Customer& get_customer(CustomerId id) const;  // throws if missing
    std::vector<const Customer*> customers() const;     // sorted by id
    // Case-insensitive match on name, email or phone.
    std::vector<const Customer*> search_customers(std::string_view query) const;

    // --- Accounts --------------------------------------------------------
    AccountNumber open_account(CustomerId owner, AccountType type, Cents opening_deposit);
    // Only an empty account can be closed. Numbers are never reused.
    void close_account(AccountNumber number);

    const Account* find_account(AccountNumber number) const;
    const Account& get_account(AccountNumber number) const;  // throws if missing
    std::vector<const Account*> accounts() const;            // sorted by number
    std::vector<const Account*> accounts_of(CustomerId owner) const;
    const Customer& owner_of(const Account& account) const;

    // --- Transactions ----------------------------------------------------
    void deposit(AccountNumber number, Cents amount);
    void withdraw(AccountNumber number, Cents amount);
    void transfer(AccountNumber from, AccountNumber to, Cents amount);
    // Credits one month of interest to every savings account. Rate is annual,
    // in basis points (450 = 4.50%). Returns the total interest paid.
    Cents apply_monthly_interest(int annual_rate_bp);

    Cents total_deposits() const;

    // --- Persistence -----------------------------------------------------
    // Writes atomically (temp file + rename) so a crash never corrupts the data.
    void save(const std::filesystem::path& path) const;
    // Returns an empty bank if the file does not exist yet.
    static Bank load(const std::filesystem::path& path);

private:
    Account& account_mut(AccountNumber number);
    CustomerInfo validated(CustomerInfo info, CustomerId self) const;
    static void record(Account& account, TxType type, Cents amount, std::string note = "");

    std::map<CustomerId, Customer> customers_;
    std::map<AccountNumber, Account> accounts_;
    CustomerId next_customer_ = kFirstCustomerId;
    AccountNumber next_account_ = kFirstAccountNumber;
};

// Writes an account's details and transaction history as a CSV file.
void export_statement_csv(const Bank& bank, AccountNumber number,
                          const std::filesystem::path& path);

// Fills an empty bank with sample customers, accounts and transactions.
void add_demo_data(Bank& bank);

}  // namespace bank
