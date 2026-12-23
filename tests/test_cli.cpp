#include "check.hpp"
#include "bank/cli.hpp"

#include <sstream>

using namespace bank;
using namespace test;
namespace fs = std::filesystem;

void test_cli_session() {
    fs::path file = temp_file("cli.txt");
    Bank bank;
    std::istringstream in(
        "1\nJane\nDoe\njane@example.com\n+1 555 0199\n1992-03-04\n\n\n"  // add customer
        "7\n1001\n1\n100\n\n"                                            // open savings
        "11\n100001\n50.25\n\n"                                          // deposit
        "12\n100001\n1000\n\n"                                           // too much -> error
        "5\n1001\n\n\nJANE.DOE@example.com\n\n\nLondon\n\n"              // update email+address
        "abc\n"                                                          // bad menu choice
        "6\n1001\ny\n\n"                                                 // delete -> blocked
        "0\n");
    std::ostringstream out;
    run_cli(bank, file, in, out);
    const std::string log = out.str();

    CHECK(contains(log, "Added customer 1001 (Jane Doe)"));
    CHECK(contains(log, "Opened Savings account #100001 for Jane Doe"));
    CHECK(contains(log, "Rs. 150.25"));
    CHECK(contains(log, "Error: Insufficient funds"));
    CHECK(contains(log, "Customer 1001 updated"));
    CHECK(contains(log, "Please enter a whole number"));
    CHECK(contains(log, "still has 1 open account(s)"));

    Bank saved = Bank::load(file);  // autosaved after each change
    CHECK(saved.get_account(100001).balance == 15025);
    CHECK(saved.get_customer(1001).info.email == "jane.doe@example.com");
    CHECK(saved.get_customer(1001).info.address == "London");

    std::istringstream eof_in("2\n");  // input ends without choosing Quit
    std::ostringstream eof_out;
    run_cli(bank, file, eof_in, eof_out);
    CHECK(contains(eof_out.str(), "Goodbye"));
    fs::remove(file);
}

int main() {
    test_cli_session();
    return report("cli");
}
