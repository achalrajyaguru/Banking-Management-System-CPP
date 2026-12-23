// Text menu for the terminal.
//
// Kept separate from the Bank class so the banking logic can be tested
// without a keyboard, and so a different front end (GUI, web) could reuse
// the same core later. run_cli() takes streams instead of using cin/cout
// directly for the same reason - the tests feed it a scripted session.

#include "bank/cli.hpp"

#include "text.hpp"

#include <ctime>
#include <functional>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>
#include <vector>

namespace bank {
namespace {

constexpr const char* kCurrency = "Rs. ";

struct EndOfInput {};  // thrown when input closes; ends the session cleanly

class Console {
public:
    Console(std::istream& in, std::ostream& out) : in_(in), out_(out) {}

    std::string text(const std::string& prompt) {
        out_ << prompt << std::flush;
        std::string line;
        if (!std::getline(in_, line)) throw EndOfInput{};
        return std::string(text::trim(line));
    }

    // Shows the current value; an empty answer keeps it.
    std::string edit(const std::string& label, const std::string& current) {
        std::string value = text(label + " [" + current + "]: ");
        return value.empty() ? current : value;
    }

    long long integer(const std::string& prompt, long long min, long long max) {
        while (true) {
            auto value = text::parse_int<long long>(text(prompt));
            if (value && *value >= min && *value <= max) return *value;
            out_ << "  Please enter a whole number from " << min << " to " << max << ".\n";
        }
    }

    Cents money(const std::string& prompt, bool allow_zero = false) {
        while (true) {
            auto value = parse_money(text(prompt));
            if (value && (*value > 0 || allow_zero)) return *value;
            out_ << "  Enter an amount like 250 or 99.95.\n";
        }
    }

    std::uint32_t id(const std::string& prompt) {
        return static_cast<std::uint32_t>(
            integer(prompt, 1, std::numeric_limits<std::uint32_t>::max()));
    }

    bool confirm(const std::string& prompt) {
        std::string answer = text::lower(text(prompt + " [y/N]: "));
        return answer == "y" || answer == "yes";
    }

private:
    std::istream& in_;
    std::ostream& out_;
};

std::string clip(const std::string& s, std::size_t width) {
    return s.size() <= width ? s : s.substr(0, width - 1) + "~";
}

std::string format_time(std::time_t t, const char* format = "%Y-%m-%d %H:%M") {
    std::ostringstream out;
    out << std::put_time(std::localtime(&t), format);
    return out.str();
}

std::string amount(Cents c) { return kCurrency + format_money(c); }

void heading(std::ostream& out, const std::string& title) {
    out << "\n  " << title << "\n  " << std::string(title.size(), '=') << '\n';
}

void print_customers(std::ostream& out, const Bank& bank,
                     const std::vector<const Customer*>& customers) {
    out << "  " << std::left << std::setw(7) << "ID" << std::setw(22) << "Name" << std::setw(30)
        << "Email" << std::setw(18) << "Phone" << std::right << std::setw(9) << "Accounts" << '\n'
        << "  " << std::string(86, '-') << '\n';
    for (const Customer* c : customers) {
        out << "  " << std::left << std::setw(7) << c->id << std::setw(22)
            << clip(c->full_name(), 21) << std::setw(30) << clip(c->info.email, 29)
            << std::setw(18) << c->info.phone << std::right << std::setw(9)
            << bank.accounts_of(c->id).size() << '\n';
    }
}

void print_accounts(std::ostream& out, const Bank& bank,
                    const std::vector<const Account*>& accounts) {
    out << "  " << std::left << std::setw(9) << "Number" << std::setw(10) << "Type"
        << std::setw(24) << "Holder" << std::setw(12) << "Opened" << std::right << std::setw(20)
        << "Balance" << '\n'
        << "  " << std::string(75, '-') << '\n';
    for (const Account* a : accounts) {
        const Customer& owner = bank.owner_of(*a);
        out << "  " << std::left << std::setw(9) << a->number << std::setw(10)
            << to_string(a->type) << std::setw(24)
            << clip(owner.full_name() + " (" + std::to_string(owner.id) + ")", 23)
            << std::setw(12) << format_time(a->opened, "%Y-%m-%d") << std::right
            << std::setw(20) << amount(a->balance) << '\n';
    }
}

void print_customer(std::ostream& out, const Bank& bank, const Customer& c) {
    heading(out, "Customer " + std::to_string(c.id) + ": " + c.full_name());
    out << "  Email:          " << c.info.email << '\n'
        << "  Phone:          " << c.info.phone << '\n'
        << "  Date of birth:  " << c.info.date_of_birth << '\n'
        << "  Address:        " << (c.info.address.empty() ? "-" : c.info.address) << '\n'
        << "  Customer since: " << format_time(c.joined, "%Y-%m-%d") << "\n\n";
    auto accounts = bank.accounts_of(c.id);
    if (accounts.empty()) {
        out << "  No accounts yet.\n";
        return;
    }
    print_accounts(out, bank, accounts);
    Cents total = 0;
    for (const Account* a : accounts) total += a->balance;
    out << "  Total balance: " << amount(total) << '\n';
}

void print_account(std::ostream& out, const Bank& bank, const Account& a) {
    const Customer& owner = bank.owner_of(a);
    heading(out, to_string(a.type) + " account #" + std::to_string(a.number));
    out << "  Holder:  " << owner.full_name() << " (customer " << owner.id << ")\n"
        << "  Opened:  " << format_time(a.opened) << '\n'
        << "  Balance: " << amount(a.balance) << "\n\n"
        << "  " << std::left << std::setw(18) << "Date" << std::setw(13) << "Type" << std::right
        << std::setw(16) << "Amount" << std::setw(18) << "Balance" << "  Note\n"
        << "  " << std::string(75, '-') << '\n';
    for (const Transaction& t : a.history) {
        bool debit = t.type == TxType::Withdrawal || t.type == TxType::TransferOut;
        out << "  " << std::left << std::setw(18) << format_time(t.time) << std::setw(13)
            << to_string(t.type) << std::right << std::setw(16)
            << (debit ? "-" : "+") + format_money(t.amount) << std::setw(18)
            << format_money(t.balance_after) << "  " << t.note << '\n';
    }
}

void print_summary(std::ostream& out, const Bank& bank) {
    heading(out, "Bank summary");
    Cents savings = 0, checking = 0;
    std::size_t n_savings = 0, n_checking = 0;
    const Account* largest = nullptr;
    for (const Account* a : bank.accounts()) {
        (a->type == AccountType::Savings ? savings : checking) += a->balance;
        ++(a->type == AccountType::Savings ? n_savings : n_checking);
        if (!largest || a->balance > largest->balance) largest = a;
    }
    out << "  Customers:          " << bank.customers().size() << '\n'
        << "  Savings accounts:   " << n_savings << " holding " << amount(savings) << '\n'
        << "  Checking accounts:  " << n_checking << " holding " << amount(checking) << '\n'
        << "  Total deposits:     " << amount(bank.total_deposits()) << '\n';
    if (largest)
        out << "  Largest account:    #" << largest->number << " ("
            << bank.owner_of(*largest).full_name() << ", " << amount(largest->balance) << ")\n";
}

}  // namespace

void run_cli(Bank& bank, const std::filesystem::path& data_file, std::istream& in,
             std::ostream& out) {
    Console io(in, out);
    auto save = [&] { bank.save(data_file); };
    auto new_balance = [&](AccountNumber n) {
        out << "  New balance of #" << n << ": " << amount(bank.get_account(n).balance) << '\n';
    };
    auto ask_customer = [&]() -> const Customer& { return bank.get_customer(io.id("Customer ID: ")); };
    auto ask_account = [&](const std::string& prompt = "Account number: ") -> const Account& {
        return bank.get_account(io.id(prompt));
    };

    struct Action {
        const char* section;  // printed before the first item of each section
        const char* label;
        std::function<void()> run;
    };
    const std::vector<Action> actions = {
        // --- Customers ---
        {"Customers", "Add customer",
         [&] {
             CustomerInfo info;
             info.first_name = io.text("First name: ");
             info.last_name = io.text("Last name: ");
             info.email = io.text("Email: ");
             info.phone = io.text("Phone: ");
             info.date_of_birth = io.text("Date of birth (YYYY-MM-DD): ");
             info.address = io.text("Address (optional): ");
             CustomerId id = bank.add_customer(info);
             save();
             out << "  Added customer " << id << " (" << bank.get_customer(id).full_name()
                 << "). Open an account for them with option 7.\n";
         }},
        {nullptr, "List customers",
         [&] {
             auto all = bank.customers();
             if (all.empty())
                 out << "  No customers yet. Start the app with --demo to load sample data.\n";
             else
                 print_customers(out, bank, all);
         }},
        {nullptr, "View customer profile", [&] { print_customer(out, bank, ask_customer()); }},
        {nullptr, "Search customers (name, email or phone)",
         [&] {
             auto found = bank.search_customers(io.text("Search for: "));
             if (found.empty())
                 out << "  No matching customers.\n";
             else
                 print_customers(out, bank, found);
         }},
        {nullptr, "Update customer details",
         [&] {
             const Customer& c = ask_customer();
             out << "  Press Enter to keep the current value.\n";
             CustomerInfo info = c.info;
             info.first_name = io.edit("First name", info.first_name);
             info.last_name = io.edit("Last name", info.last_name);
             info.email = io.edit("Email", info.email);
             info.phone = io.edit("Phone", info.phone);
             info.date_of_birth = io.edit("Date of birth", info.date_of_birth);
             info.address = io.edit("Address", info.address);
             bank.update_customer(c.id, info);
             save();
             out << "  Customer " << c.id << " updated.\n";
         }},
        {nullptr, "Delete customer",
         [&] {
             const Customer& c = ask_customer();
             CustomerId id = c.id;
             if (!io.confirm("Delete customer " + std::to_string(id) + " (" + c.full_name() +
                             ")?")) {
                 out << "  Cancelled.\n";
                 return;
             }
             bank.delete_customer(id);
             save();
             out << "  Customer " << id << " deleted.\n";
         }},
        // --- Accounts ---
        {"Accounts", "Open account",
         [&] {
             const Customer& c = ask_customer();
             auto type = io.integer("Account type (1 = Savings, 2 = Checking): ", 1, 2) == 1
                             ? AccountType::Savings
                             : AccountType::Checking;
             Cents opening = io.money("Opening deposit: ", true);
             AccountNumber n = bank.open_account(c.id, type, opening);
             save();
             out << "  Opened " << to_string(type) << " account #" << n << " for "
                 << c.full_name() << ".\n";
         }},
        {nullptr, "List all accounts",
         [&] {
             auto all = bank.accounts();
             if (all.empty()) {
                 out << "  No accounts yet.\n";
                 return;
             }
             print_accounts(out, bank, all);
             out << "  " << all.size() << " account(s), total deposits "
                 << amount(bank.total_deposits()) << '\n';
         }},
        {nullptr, "View account and transaction history",
         [&] { print_account(out, bank, ask_account()); }},
        {nullptr, "Close account",
         [&] {
             const Account& a = ask_account();
             AccountNumber n = a.number;
             if (!io.confirm("Close account #" + std::to_string(n) + " of " +
                             bank.owner_of(a).full_name() + "?")) {
                 out << "  Cancelled.\n";
                 return;
             }
             bank.close_account(n);
             save();
             out << "  Account #" << n << " closed.\n";
         }},
        // --- Transactions ---
        {"Transactions", "Deposit",
         [&] {
             AccountNumber n = ask_account().number;
             bank.deposit(n, io.money("Amount to deposit: "));
             save();
             new_balance(n);
         }},
        {nullptr, "Withdraw",
         [&] {
             const Account& a = ask_account();
             AccountNumber n = a.number;
             out << "  Available: " << amount(a.balance) << '\n';
             bank.withdraw(n, io.money("Amount to withdraw: "));
             save();
             new_balance(n);
         }},
        {nullptr, "Transfer",
         [&] {
             AccountNumber from = ask_account("From account: ").number;
             AccountNumber to = ask_account("To account: ").number;
             bank.transfer(from, to, io.money("Amount to transfer: "));
             save();
             new_balance(from);
             new_balance(to);
         }},
        // --- Reports ---
        {"Reports & admin", "Bank summary", [&] { print_summary(out, bank); }},
        {nullptr, "Export account statement (CSV)",
         [&] {
             AccountNumber n = ask_account().number;
             auto path = data_file.parent_path() / ("statement_" + std::to_string(n) + ".csv");
             export_statement_csv(bank, n, path);
             out << "  Statement written to " << path.string() << '\n';
         }},
        {nullptr, "Apply monthly interest to savings",
         [&] {
             // parse_money reads "4.5" as 450 hundredths, which is exactly basis points.
             Cents bp = io.money("Annual interest rate in % (e.g. 4.5): ");
             if (bp > 5000) throw BankError("Interest rate must be between 0.01% and 50%");
             Cents paid = bank.apply_monthly_interest(static_cast<int>(bp));
             save();
             out << "  Paid " << amount(paid) << " in interest.\n";
         }},
    };

    out << "=== Banking Management System ===\n"
        << "Data file: " << data_file.string() << " (" << bank.customers().size()
        << " customers, " << bank.accounts().size() << " accounts)\n";

    try {
        while (true) {
            for (std::size_t i = 0; i < actions.size(); ++i) {
                if (actions[i].section) out << '\n' << actions[i].section << '\n';
                out << "  " << std::setw(2) << i + 1 << ". " << actions[i].label << '\n';
            }
            out << "\n   0. Quit\n";
            long long choice =
                io.integer("Choose an option: ", 0, static_cast<long long>(actions.size()));
            if (choice == 0) break;
            try {
                actions[static_cast<std::size_t>(choice - 1)].run();
            } catch (const BankError& e) {
                out << "  Error: " << e.what() << '\n';
            }
            io.text("\nPress Enter to continue...");
        }
    } catch (const EndOfInput&) {
        out << '\n';
    }
    out << "All changes are saved. Goodbye!\n";
}

}  // namespace bank
