#pragma once

#include "bank/bank.hpp"

#include <filesystem>
#include <iosfwd>

namespace bank {

// Runs the interactive menu until the user quits or input ends.
// The bank is saved to data_file after every change.
void run_cli(Bank& bank, const std::filesystem::path& data_file, std::istream& in,
             std::ostream& out);

}  // namespace bank
