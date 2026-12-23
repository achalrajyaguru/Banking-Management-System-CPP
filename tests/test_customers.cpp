#include "check.hpp"

using namespace bank;
using namespace test;
namespace fs = std::filesystem;

void test_customers() {
    Bank bank;
    CustomerId ada = bank.add_customer({" Ada ", "Lovelace", "ADA@Example.com", "+44 20 7946 0000",
                                        "1990-12-10", ""});
    CHECK(ada == Bank::kFirstCustomerId);
    const Customer& c = bank.get_customer(ada);
    CHECK(c.info.first_name == "Ada");             // trimmed
    CHECK(c.info.email == "ada@example.com");      // lower-cased
    CHECK(c.full_name() == "Ada Lovelace");

    // Validation
    CHECK_THROWS(bank.add_customer(person("", "a@b.co")));
    CHECK_THROWS(bank.add_customer(person(std::string(41, 'a'), "a@b.co")));
    CHECK_THROWS(bank.add_customer(person("Tab\tName", "a@b.co")));
    CHECK_THROWS(bank.add_customer(person("Bob", "not-an-email")));
    CHECK_THROWS(bank.add_customer(person("Bob", "bob@nodot")));
    CHECK_THROWS(bank.add_customer(person("Bob", "ada@example.com")));  // email taken
    CustomerInfo bad_phone = person("Bob", "bob@example.com");
    bad_phone.phone = "12ab";
    CHECK_THROWS(bank.add_customer(bad_phone));
    CustomerInfo bad_dob = person("Bob", "bob@example.com");
    for (const char* dob : {"1990-02-30", "1990/01/01", "2099-01-01", "1899-12-31", "abcd-ef-gh"}) {
        bad_dob.date_of_birth = dob;
        CHECK_THROWS(bank.add_customer(bad_dob));
    }
    bad_dob.date_of_birth = "2000-02-29";  // leap day is fine
    CustomerId bob = bank.add_customer(bad_dob);
    CHECK(bank.customers().size() == 2);

    // Update
    CustomerInfo updated = bank.get_customer(bob).info;
    updated.address = "221B Baker Street";
    updated.email = "bob.new@example.com";
    bank.update_customer(bob, updated);
    CHECK(bank.get_customer(bob).info.address == "221B Baker Street");
    updated.email = "ada@example.com";
    CHECK_THROWS(bank.update_customer(bob, updated));  // can't steal another's email
    CHECK(bank.get_customer(bob).info.email == "bob.new@example.com");
    CHECK_THROWS(bank.update_customer(9999, updated));

    // Search
    CHECK(bank.search_customers("LOVELACE").size() == 1);
    CHECK(bank.search_customers("bob.new@").size() == 1);
    CHECK(bank.search_customers("555").size() == 1);  // phone
    CHECK(bank.search_customers("nobody").empty());

    // Delete: blocked while accounts are open
    AccountNumber acc = bank.open_account(bob, AccountType::Checking, 500);
    CHECK_THROWS(bank.delete_customer(bob));
    bank.withdraw(acc, 500);
    bank.close_account(acc);
    bank.delete_customer(bob);
    CHECK(bank.find_customer(bob) == nullptr);
    CHECK_THROWS(bank.open_account(bob, AccountType::Savings, 0));
}

int main() {
    test_customers();
    return report("customers");
}
