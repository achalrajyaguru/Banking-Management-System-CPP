#include "check.hpp"

#include <fstream>
#include <sstream>

using namespace bank;
using namespace test;
namespace fs = std::filesystem;

void test_storage() {
    fs::path file = temp_file("roundtrip.txt");
    CHECK(Bank::load(file).customers().empty());  // missing file -> empty bank

    Bank bank;
    CustomerId grace = bank.add_customer(person("Grace", "grace@example.com"));
    CustomerId linus = bank.add_customer({"Linus", "Torvalds", "linus@example.com", "555-0101",
                                          "1969-12-28", ""});
    AccountNumber a = bank.open_account(grace, AccountType::Savings, 5000);
    AccountNumber b = bank.open_account(linus, AccountType::Checking, 100);
    bank.transfer(a, b, 1234);
    bank.close_account(bank.open_account(grace, AccountType::Savings, 0));
    bank.save(file);
    CHECK(!fs::exists(file.string() + ".tmp"));

    Bank loaded = Bank::load(file);
    CHECK(loaded.customers().size() == 2);
    CHECK(loaded.get_customer(grace).info.address == "1 Test Street");
    CHECK(loaded.get_customer(linus).info.address.empty());
    CHECK(loaded.get_customer(linus).info.date_of_birth == "1969-12-28");
    CHECK(loaded.accounts().size() == 2);
    CHECK(loaded.get_account(a).balance == 3766);
    CHECK(loaded.get_account(b).balance == 1334);
    CHECK(loaded.get_account(a).history.size() == 2);
    CHECK(loaded.get_account(a).history[1].note == "To #" + std::to_string(b));
    CHECK(loaded.open_account(grace, AccountType::Savings, 0) == b + 2);  // keeps NEXT
    CHECK(loaded.add_customer(person("New", "new@example.com")) == linus + 1);

    std::ofstream(file) << "garbage\n";
    CHECK_THROWS(Bank::load(file));
    std::ofstream(file) << "BANKDATA 2\nACCOUNT\t1\t7\tSavings\t100\t0\n";  // unknown customer
    CHECK_THROWS(Bank::load(file));
    std::ofstream(file) << "BANKDATA 2\nCUSTOMER\tx\t0\tA\tB\ta@b.co\t5550100\t1990-01-01\t\n";
    CHECK_THROWS(Bank::load(file));

    fs::path csv = temp_file("statement.csv");
    export_statement_csv(loaded, a, csv);
    std::stringstream content;
    {
        // Close the file before removing it below; Windows won't delete open files.
        std::ifstream in(csv);
        content << in.rdbuf();
    }
    CHECK(contains(content.str(), "Holder,Grace Tester"));
    CHECK(contains(content.str(), "TransferOut,12.34,37.66"));

    fs::remove(file);
    fs::remove(csv);
}

int main() {
    test_storage();
    return report("storage");
}
