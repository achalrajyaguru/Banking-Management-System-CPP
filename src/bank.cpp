// Core banking rules: customers, accounts and the money moving between them.
//
// The Bank class is the only thing allowed to change balances. Every
// operation validates first and mutates second, so a failed call (bad
// amount, missing account, not enough funds) leaves everything untouched.

#include "bank/bank.hpp"

#include "text.hpp"
#include "validation.hpp"

#include <algorithm>

namespace bank {
namespace {

constexpr Cents kMaxBalance = 1'000'000'000'000'000;  // 10 trillion; keeps int64 math safe
constexpr int kMaxInterestBp = 5000;                  // 50% a year

void require_positive(Cents amount) {
    if (amount <= 0) throw BankError("Amount must be greater than zero");
}

void require_room(const Account& account, Cents amount) {
    if (amount > kMaxBalance - account.balance)
        throw BankError("Account #" + std::to_string(account.number) +
                        " would exceed the maximum balance");
}

void require_funds(const Account& account, Cents amount) {
    if (amount > account.balance)
        throw BankError("Insufficient funds: account #" + std::to_string(account.number) +
                        " has " + format_money(account.balance));
}

bool contains(const std::string& haystack, const std::string& lower_needle) {
    return text::lower(haystack).find(lower_needle) != std::string::npos;
}

}  // namespace

// --- Customers -------------------------------------------------------------

CustomerInfo Bank::validated(CustomerInfo info, CustomerId self) const {
    CustomerInfo clean;
    clean.first_name = validate::name(info.first_name, "First name");
    clean.last_name = validate::name(info.last_name, "Last name");
    clean.email = validate::email(info.email);
    clean.phone = validate::phone(info.phone);
    clean.date_of_birth = validate::date_of_birth(info.date_of_birth, std::time(nullptr));
    clean.address = validate::address(info.address);

    for (const auto& [id, c] : customers_)
        if (id != self && c.info.email == clean.email)
            throw BankError("Email " + clean.email + " already belongs to customer " +
                            std::to_string(id));
    return clean;
}

CustomerId Bank::add_customer(CustomerInfo info) {
    CustomerInfo clean = validated(std::move(info), 0);
    CustomerId id = next_customer_++;
    Customer& c = customers_[id];
    c.id = id;
    c.joined = std::time(nullptr);
    c.info = std::move(clean);
    return id;
}

void Bank::update_customer(CustomerId id, CustomerInfo info) {
    get_customer(id);  // must exist
    customers_[id].info = validated(std::move(info), id);
}

void Bank::delete_customer(CustomerId id) {
    const Customer& c = get_customer(id);
    auto open = accounts_of(id);
    if (!open.empty())
        throw BankError(c.full_name() + " still has " + std::to_string(open.size()) +
                        " open account(s); close them first");
    customers_.erase(id);
}

const Customer* Bank::find_customer(CustomerId id) const {
    auto it = customers_.find(id);
    return it == customers_.end() ? nullptr : &it->second;
}

const Customer& Bank::get_customer(CustomerId id) const {
    if (const Customer* c = find_customer(id)) return *c;
    throw BankError("No customer with id " + std::to_string(id));
}

std::vector<const Customer*> Bank::customers() const {
    std::vector<const Customer*> out;
    for (const auto& [id, c] : customers_) out.push_back(&c);
    return out;
}

std::vector<const Customer*> Bank::search_customers(std::string_view query) const {
    std::string needle = text::lower(text::trim(query));
    std::vector<const Customer*> out;
    for (const auto& [id, c] : customers_)
        if (contains(c.full_name(), needle) || contains(c.info.email, needle) ||
            contains(c.info.phone, needle))
            out.push_back(&c);
    return out;
}

// --- Accounts --------------------------------------------------------------

AccountNumber Bank::open_account(CustomerId owner, AccountType type, Cents opening_deposit) {
    get_customer(owner);
    if (opening_deposit < 0) throw BankError("Opening deposit cannot be negative");
    if (opening_deposit > kMaxBalance) throw BankError("Opening deposit is too large");

    AccountNumber number = next_account_++;
    Account& a = accounts_[number];
    a.number = number;
    a.owner = owner;
    a.type = type;
    a.balance = opening_deposit;
    a.opened = std::time(nullptr);
    record(a, TxType::Open, opening_deposit, "Account opened");
    return number;
}

void Bank::close_account(AccountNumber number) {
    const Account& a = get_account(number);
    if (a.balance != 0)
        throw BankError("Account still holds " + format_money(a.balance) +
                        "; withdraw or transfer it first");
    accounts_.erase(number);
}

const Account* Bank::find_account(AccountNumber number) const {
    auto it = accounts_.find(number);
    return it == accounts_.end() ? nullptr : &it->second;
}

const Account& Bank::get_account(AccountNumber number) const {
    if (const Account* a = find_account(number)) return *a;
    throw BankError("No account with number #" + std::to_string(number));
}

Account& Bank::account_mut(AccountNumber number) {
    return const_cast<Account&>(get_account(number));
}

std::vector<const Account*> Bank::accounts() const {
    std::vector<const Account*> out;
    for (const auto& [n, a] : accounts_) out.push_back(&a);
    return out;
}

std::vector<const Account*> Bank::accounts_of(CustomerId owner) const {
    std::vector<const Account*> out;
    for (const auto& [n, a] : accounts_)
        if (a.owner == owner) out.push_back(&a);
    return out;
}

const Customer& Bank::owner_of(const Account& account) const {
    return get_customer(account.owner);
}

// --- Transactions ----------------------------------------------------------

void Bank::deposit(AccountNumber number, Cents amount) {
    require_positive(amount);
    Account& a = account_mut(number);
    require_room(a, amount);
    a.balance += amount;
    record(a, TxType::Deposit, amount);
}

void Bank::withdraw(AccountNumber number, Cents amount) {
    require_positive(amount);
    Account& a = account_mut(number);
    require_funds(a, amount);
    a.balance -= amount;
    record(a, TxType::Withdrawal, amount);
}

void Bank::transfer(AccountNumber from, AccountNumber to, Cents amount) {
    if (from == to) throw BankError("Cannot transfer to the same account");
    require_positive(amount);
    Account& source = account_mut(from);
    Account& target = account_mut(to);
    require_funds(source, amount);
    require_room(target, amount);

    source.balance -= amount;
    target.balance += amount;
    record(source, TxType::TransferOut, amount, "To #" + std::to_string(to));
    record(target, TxType::TransferIn, amount, "From #" + std::to_string(from));
}

Cents Bank::apply_monthly_interest(int annual_rate_bp) {
    if (annual_rate_bp <= 0 || annual_rate_bp > kMaxInterestBp)
        throw BankError("Interest rate must be between 0.01% and 50%");

    Cents total = 0;
    for (auto& [n, a] : accounts_) {
        if (a.type != AccountType::Savings || a.balance <= 0) continue;
        // balance * rate / 10000 / 12, rounded to the nearest cent.
        Cents interest = (a.balance * annual_rate_bp + 60'000) / 120'000;
        interest = std::min(interest, kMaxBalance - a.balance);
        if (interest <= 0) continue;
        a.balance += interest;
        record(a, TxType::Interest, interest, format_money(annual_rate_bp, false) + "% p.a.");
        total += interest;
    }
    return total;
}

Cents Bank::total_deposits() const {
    Cents total = 0;
    for (const auto& [n, a] : accounts_) total += a.balance;
    return total;
}

void Bank::record(Account& account, TxType type, Cents amount, std::string note) {
    account.history.push_back({std::time(nullptr), type, amount, account.balance, std::move(note)});
}

}  // namespace bank
