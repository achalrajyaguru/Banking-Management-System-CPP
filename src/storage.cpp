// Plain-text, tab-separated data file. Human-readable and portable, unlike the
// raw struct dumps the original version wrote. Format (one record per line):
//
//   BANKDATA 2
//   NEXT      <next customer id> <next account number>
//   CUSTOMER  <id> <joined> <first> <last> <email> <phone> <date of birth> <address>
//   ACCOUNT   <number> <customer id> <type> <balance cents> <opened>
//   TX        <number> <time> <type> <amount cents> <balance after> <note>

#include "bank/bank.hpp"

#include "text.hpp"

#include <algorithm>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <sstream>

namespace fs = std::filesystem;

namespace bank {
namespace {

constexpr const char* kHeader = "BANKDATA 2";

std::vector<std::string> split_tabs(const std::string& line) {
    std::vector<std::string> fields;
    std::size_t start = 0;
    while (true) {
        std::size_t tab = line.find('\t', start);
        fields.push_back(line.substr(start, tab - start));
        if (tab == std::string::npos) return fields;
        start = tab + 1;
    }
}

template <typename Int>
Int number_field(const std::string& field) {
    if (auto value = text::parse_int<Int>(field)) return *value;
    throw std::invalid_argument("bad number '" + field + "'");
}

std::time_t time_field(const std::string& field) {
    return static_cast<std::time_t>(number_field<long long>(field));
}

std::string csv_field(const std::string& value) {
    if (value.find_first_of(",\"\n") == std::string::npos) return value;
    std::string quoted = "\"";
    for (char c : value) quoted += (c == '"') ? std::string("\"\"") : std::string(1, c);
    return quoted + "\"";
}

}  // namespace

void Bank::save(const fs::path& path) const {
    fs::path tmp = path;
    tmp += ".tmp";
    {
        std::ofstream out(tmp, std::ios::trunc);
        if (!out) throw BankError("Cannot write " + tmp.string());
        out << kHeader << '\n' << "NEXT\t" << next_customer_ << '\t' << next_account_ << '\n';
        for (const auto& [id, c] : customers_) {
            const CustomerInfo& i = c.info;
            out << "CUSTOMER\t" << id << '\t' << static_cast<long long>(c.joined) << '\t'
                << i.first_name << '\t' << i.last_name << '\t' << i.email << '\t' << i.phone
                << '\t' << i.date_of_birth << '\t' << i.address << '\n';
        }
        for (const auto& [number, a] : accounts_) {
            out << "ACCOUNT\t" << number << '\t' << a.owner << '\t' << to_string(a.type) << '\t'
                << a.balance << '\t' << static_cast<long long>(a.opened) << '\n';
            for (const auto& t : a.history) {
                out << "TX\t" << number << '\t' << static_cast<long long>(t.time) << '\t'
                    << to_string(t.type) << '\t' << t.amount << '\t' << t.balance_after << '\t'
                    << t.note << '\n';
            }
        }
        out.flush();
        if (!out) throw BankError("Failed while writing " + tmp.string());
    }
    std::error_code ec;
    fs::rename(tmp, path, ec);  // replaces the old file in one step
    if (ec) throw BankError("Cannot replace " + path.string() + ": " + ec.message());
}

Bank Bank::load(const fs::path& path) {
    Bank bank;
    std::error_code ec;
    if (!fs::exists(path, ec)) return bank;

    std::ifstream in(path);
    if (!in) throw BankError("Cannot read " + path.string());

    std::size_t line_no = 1;
    auto fail = [&](const std::string& why) {
        throw BankError(path.string() + ":" + std::to_string(line_no) + ": " + why);
    };

    std::string line;
    if (!std::getline(in, line) || text::trim(line) != kHeader) fail("not a bank data file");

    while (std::getline(in, line)) {
        ++line_no;
        if (!line.empty() && line.back() == '\r') line.pop_back();  // tolerate CRLF
        if (line.empty()) continue;
        std::vector<std::string> f = split_tabs(line);
        try {
            if (f[0] == "NEXT" && f.size() == 3) {
                bank.next_customer_ = number_field<CustomerId>(f[1]);
                bank.next_account_ = number_field<AccountNumber>(f[2]);
            } else if (f[0] == "CUSTOMER" && f.size() == 9) {
                Customer c;
                c.id = number_field<CustomerId>(f[1]);
                c.joined = time_field(f[2]);
                c.info = {f[3], f[4], f[5], f[6], f[7], f[8]};
                if (!bank.customers_.emplace(c.id, std::move(c)).second)
                    fail("duplicate customer " + f[1]);
            } else if (f[0] == "ACCOUNT" && f.size() == 6) {
                Account a;
                a.number = number_field<AccountNumber>(f[1]);
                a.owner = number_field<CustomerId>(f[2]);
                if (!bank.find_customer(a.owner)) fail("account for unknown customer " + f[2]);
                auto type = account_type_from_string(f[3]);
                if (!type) fail("unknown account type '" + f[3] + "'");
                a.type = *type;
                a.balance = number_field<Cents>(f[4]);
                if (a.balance < 0) fail("negative balance");
                a.opened = time_field(f[5]);
                if (!bank.accounts_.emplace(a.number, std::move(a)).second)
                    fail("duplicate account #" + f[1]);
            } else if (f[0] == "TX" && f.size() == 7) {
                auto it = bank.accounts_.find(number_field<AccountNumber>(f[1]));
                if (it == bank.accounts_.end()) fail("transaction for unknown account #" + f[1]);
                Transaction t;
                t.time = time_field(f[2]);
                auto type = tx_type_from_string(f[3]);
                if (!type) fail("unknown transaction type '" + f[3] + "'");
                t.type = *type;
                t.amount = number_field<Cents>(f[4]);
                t.balance_after = number_field<Cents>(f[5]);
                t.note = f[6];
                it->second.history.push_back(std::move(t));
            } else {
                fail("unrecognised line");
            }
        } catch (const std::invalid_argument& e) {
            fail(e.what());
        }
    }

    // Never hand out an id or number that is already taken.
    for (const auto& [id, c] : bank.customers_)
        bank.next_customer_ = std::max(bank.next_customer_, id + 1);
    for (const auto& [number, a] : bank.accounts_)
        bank.next_account_ = std::max(bank.next_account_, number + 1);
    return bank;
}

void export_statement_csv(const Bank& bank, AccountNumber number, const fs::path& path) {
    const Account& account = bank.get_account(number);
    const Customer& owner = bank.owner_of(account);
    std::ofstream out(path, std::ios::trunc);
    if (!out) throw BankError("Cannot write " + path.string());

    out << "Account," << account.number << '\n'
        << "Customer," << owner.id << '\n'
        << "Holder," << csv_field(owner.full_name()) << '\n'
        << "Type," << to_string(account.type) << '\n'
        << "Balance," << format_money(account.balance, false) << "\n\n"
        << "Date,Type,Amount,Balance,Note\n";
    for (const auto& t : account.history) {
        std::ostringstream date;
        date << std::put_time(std::localtime(&t.time), "%Y-%m-%d %H:%M:%S");
        out << date.str() << ',' << to_string(t.type) << ',' << format_money(t.amount, false)
            << ',' << format_money(t.balance_after, false) << ',' << csv_field(t.note) << '\n';
    }
    if (!out) throw BankError("Failed while writing " + path.string());
}

}  // namespace bank
