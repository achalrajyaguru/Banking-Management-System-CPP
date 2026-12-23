#include "check.hpp"

using namespace bank;
using namespace test;
namespace fs = std::filesystem;

void test_demo_data() {
    Bank bank;
    add_demo_data(bank);
    CHECK(bank.customers().size() == 6);
    CHECK(bank.accounts().size() == 7);
    CHECK(bank.total_deposits() > 0);
    CHECK_THROWS(add_demo_data(bank));  // only into an empty bank
}

int main() {
    test_demo_data();
    return report("demo");
}
