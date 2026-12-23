#include "check.hpp"

using namespace bank;
using namespace test;
namespace fs = std::filesystem;

void test_accounts() {
    Bank bank;
    CustomerId owner = bank.add_customer(person("Alan", "alan@example.com"));
    AccountNumber a = bank.open_account(owner, AccountType::Savings, 10000);
    AccountNumber b = bank.open_account(owner, AccountType::Checking, 0);
    CHECK(a == Bank::kFirstAccountNumber);
    CHECK(b == a + 1);
    CHECK(bank.accounts_of(owner).size() == 2);
    CHECK(bank.owner_of(bank.get_account(a)).id == owner);

    bank.deposit(a, 2550);
    CHECK(bank.get_account(a).balance == 12550);
    bank.withdraw(a, 550);
    CHECK(bank.get_account(a).balance == 12000);
    bank.transfer(a, b, 2000);
    CHECK(bank.get_account(a).balance == 10000);
    CHECK(bank.get_account(b).balance == 2000);
    CHECK(bank.get_account(a).history.size() == 4);
    CHECK(bank.get_account(b).history.back().type == TxType::TransferIn);
    CHECK(bank.total_deposits() == 12000);

    CHECK_THROWS(bank.withdraw(a, 10001));    // insufficient funds
    CHECK_THROWS(bank.deposit(a, 0));         // non-positive
    CHECK_THROWS(bank.deposit(999, 100));     // unknown account
    CHECK_THROWS(bank.transfer(a, a, 100));   // same account
    CHECK_THROWS(bank.transfer(b, a, 2001));  // insufficient funds
    CHECK(bank.get_account(b).balance == 2000);  // failed transfer changed nothing
    CHECK_THROWS(bank.open_account(owner, AccountType::Savings, -1));

    CHECK_THROWS(bank.close_account(b));  // still has money
    bank.withdraw(b, 2000);
    bank.close_account(b);
    CHECK(bank.find_account(b) == nullptr);
    CHECK(bank.open_account(owner, AccountType::Savings, 0) == b + 1);  // numbers not reused
}

void test_interest() {
    Bank bank;
    CustomerId owner = bank.add_customer(person("Ivy", "ivy@example.com"));
    AccountNumber s = bank.open_account(owner, AccountType::Savings, 120000);
    AccountNumber c = bank.open_account(owner, AccountType::Checking, 120000);
    CHECK(bank.apply_monthly_interest(1000) == 1000);  // 10% of 1200.00 / 12 = 10.00
    CHECK(bank.get_account(s).balance == 121000);
    CHECK(bank.get_account(c).balance == 120000);
    CHECK(bank.get_account(s).history.back().type == TxType::Interest);
    CHECK_THROWS(bank.apply_monthly_interest(0));
    CHECK_THROWS(bank.apply_monthly_interest(5001));
}

int main() {
    test_accounts();
    test_interest();
    return report("accounts");
}
