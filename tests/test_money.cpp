#include "check.hpp"

using namespace bank;
using namespace test;
namespace fs = std::filesystem;

void test_money() {
    CHECK(parse_money("0") == 0);
    CHECK(parse_money("12") == 1200);
    CHECK(parse_money(" 12.5 ") == 1250);
    CHECK(parse_money("12.34") == 1234);
    CHECK(parse_money(".5") == 50);
    CHECK(!parse_money("12.345"));
    CHECK(!parse_money("-1"));
    CHECK(!parse_money("abc"));
    CHECK(!parse_money(""));
    CHECK(!parse_money("1.2.3"));
    CHECK(!parse_money("99999999999999999999"));

    CHECK(format_money(123456789) == "1,234,567.89");
    CHECK(format_money(123456789, false) == "1234567.89");
    CHECK(format_money(5) == "0.05");
    CHECK(format_money(-150) == "-1.50");
    CHECK(format_money(100000) == "1,000.00");
}

int main() {
    test_money();
    return report("money");
}
