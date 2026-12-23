// Entry point: parses command-line flags, loads the data file and hands
// control to the menu.

#include "bank/cli.hpp"

#include <iostream>
#include <string>

namespace {

void usage(std::ostream& out, const char* program) {
    out << "Usage: " << program << " [--demo] [data-file]\n\n"
        << "Interactive banking system. Data is saved to data-file after every change\n"
        << "(default: bank_data.txt).\n\n"
        << "  --demo   fill an empty data file with sample customers and accounts\n"
        << "  --help   show this message\n";
}

}  // namespace

int main(int argc, char** argv) {
    std::filesystem::path data_file = "bank_data.txt";
    bool demo = false;
    bool have_file = false;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "-h" || arg == "--help") {
            usage(std::cout, argv[0]);
            return 0;
        } else if (arg == "--demo") {
            demo = true;
        } else if (!have_file && !arg.empty() && arg[0] != '-') {
            data_file = arg;
            have_file = true;
        } else {
            usage(std::cerr, argv[0]);
            return 1;
        }
    }

    try {
        bank::Bank bank = bank::Bank::load(data_file);
        if (demo) {
            bank::add_demo_data(bank);
            bank.save(data_file);
            std::cout << "Loaded sample data into " << data_file.string() << ".\n\n";
        }
        bank::run_cli(bank, data_file, std::cin, std::cout);
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << '\n';
        return 1;
    }
    return 0;
}
