# Banking Management System (C++17)

A terminal banking app with customer profiles, savings and checking accounts,
deposits, withdrawals, transfers, interest and CSV statements. Data is saved to
a plain-text file after every change.

I first wrote this in 2017 as a college mini project to practise OOP and file
handling in C++. Looking at it again years later, it didn't even compile on a
current compiler, so I rebuilt it properly. This README is partly a write-up of
that rebuild: what was wrong, what I changed and why.

![CI](https://github.com/achalrajyaguru/Banking-Management-System-CPP/actions/workflows/ci.yml/badge.svg)

## Contents

- [Quick start](#quick-start)
- [Features](#features)
- [The original version and its problems](#the-original-version-and-its-problems)
- [Architecture](#architecture)
- [Data model](#data-model)
- [How the main operations work](#how-the-main-operations-work)
- [Design decisions](#design-decisions)
- [Before and after](#before-and-after)
- [Testing and CI](#testing-and-ci)
- [Project layout](#project-layout)
- [What I'd add next](#what-id-add-next)

## Quick start

You need CMake 3.16+ and a C++17 compiler (GCC 9+, Clang 10+ or MSVC 2019+).

```bash
git clone https://github.com/achalrajyaguru/Banking-Management-System-CPP.git
cd Banking-Management-System-CPP
cmake -S . -B build
cmake --build build

# Start with some sample customers so there's something to look at
./build/bank --demo

# Or start empty, optionally with your own data file
./build/bank
./build/bank my_bank.txt
```

On Windows the binary ends up in `build\Release\bank.exe`.

`--demo` only works on an empty data file, so it won't overwrite anything you
already have. Delete `bank_data.txt` to start over.

### Sample session

```text
=== Banking Management System ===
Data file: bank_data.txt (6 customers, 7 accounts)

Customers
   1. Add customer
   2. List customers
   3. View customer profile
   4. Search customers (name, email or phone)
   5. Update customer details
   6. Delete customer

Accounts
   7. Open account
   8. List all accounts
   9. View account and transaction history
  10. Close account

Transactions
  11. Deposit
  12. Withdraw
  13. Transfer

Reports & admin
  14. Bank summary
  15. Export account statement (CSV)
  16. Apply monthly interest to savings

   0. Quit
Choose an option: 3
Customer ID: 1001

  Customer 1001: Priya Sharma
  ===========================
  Email:          priya.sharma@example.com
  Phone:          +91 90000 00001
  Date of birth:  1988-04-12
  Address:        12 MG Road, Bengaluru
  Customer since: 2026-12-23

  Number   Type      Holder                  Opened                   Balance
  ---------------------------------------------------------------------------
  100001   Savings   Priya Sharma (1001)     2026-12-23         Rs. 37,123.33
  100002   Checking  Priya Sharma (1001)     2026-12-23          Rs. 3,749.25
  Total balance: Rs. 40,872.58

Choose an option: 14

  Bank summary
  ============
  Customers:          6
  Savings accounts:   4 holding Rs. 221,937.33
  Checking accounts:  3 holding Rs. 61,199.75
  Total deposits:     Rs. 283,137.08
  Largest account:    #100003 (Rahul Mehta, Rs. 170,566.67)
```

## Features

**Customers**
- Add, view, search, update and delete customer profiles
- Each profile has name, email, phone, date of birth and an optional address
- Validation: real dates only, customer must be 18+, emails must look like
  emails and be unique, phone numbers need 7 to 15 digits
- Search matches on name, email or phone, case-insensitive
- A customer can't be deleted while they still have open accounts

**Accounts**
- Savings and checking accounts, several per customer
- Account numbers are generated automatically and never reused
- Full transaction history per account
- Accounts can only be closed once the balance is zero

**Transactions**
- Deposit, withdraw and transfer, with balance checks
- Monthly interest on savings accounts at a rate you enter

**Reports**
- Bank-wide summary (totals by account type, largest account)
- Export any account's statement to CSV, which opens in Excel or Sheets

**General**
- Auto-saves after every change, using a write-then-rename so a crash can't
  leave a half-written file
- Bad input re-prompts instead of crashing or quitting
- Builds and passes tests on Linux, macOS and Windows

## The original version and its problems

The 2017 version was a single `bank.cpp` file of about 190 lines. It did add,
show, search, edit and delete records, but it had real problems:

1. **It didn't compile anymore.** It did `if (infile.read(...) > 0)`, which
   compares a stream to an int. Old compilers let it through; modern ones don't.
2. **Buffer overflows.** Names were `char[10]` read with `cin >>`, so any name
   longer than 9 characters wrote past the end of the array.
3. **Raw memory dumps as a file format.** Records were saved with
   `write(reinterpret_cast<char*>(this), sizeof(*this))`. The file only worked
   on the same compiler and platform, and changing the class broke every
   existing file.
4. **Money as `float`.** `float` can't represent most decimal amounts exactly,
   so balances drift after a few operations.
5. **No bounds checks.** Asking for record 0, -1 or 99 read garbage or wrote
   past the end of the file.
6. **Delete could lose data.** It removed the original file before checking
   that the new copy was written.
7. **Input handling.** Typing a letter at the menu could loop forever, and any
   invalid choice just exited the program.
8. **No real banking.** You could edit a balance directly, but there was no
   deposit, withdrawal or transfer, and no history of what happened.

## Architecture

The app is split into layers so the banking logic doesn't know anything about
the terminal, and the terminal code doesn't know how data is stored.

```mermaid
flowchart TD
    main["main.cpp<br/>parses --demo / --help / data file"]
    cli["cli.cpp<br/>menu, prompts, tables"]
    bank["Bank (bank.cpp)<br/>customers, accounts, transactions"]
    validation["validation.cpp<br/>names, email, phone, date of birth"]
    money["money.cpp<br/>parse / format amounts"]
    storage["storage.cpp<br/>save, load, CSV export"]
    demo["demo.cpp<br/>sample data"]
    file[("bank_data.txt")]
    csv[("statement_N.csv")]

    main --> cli
    main --> demo
    main --> storage
    cli --> bank
    cli --> money
    demo --> bank
    bank --> validation
    bank --> money
    bank --> storage
    storage --> file
    storage --> csv
```

- **`Bank`** is the only class that changes balances. The CLI asks it to do
  things and shows the result or the error.
- **`cli.cpp`** reads from an `std::istream` and writes to an `std::ostream`
  instead of using `cin`/`cout` directly. That's what lets the tests drive a
  full menu session from a string.
- **`storage.cpp`** handles the file format. Swapping it for SQLite later
  wouldn't touch the banking rules.

## Data model

```mermaid
erDiagram
    CUSTOMER ||--o{ ACCOUNT : owns
    ACCOUNT ||--o{ TRANSACTION : records

    CUSTOMER {
        uint32 id "starts at 1001"
        string first_name
        string last_name
        string email "unique, lower-cased"
        string phone
        string date_of_birth "YYYY-MM-DD, 18+"
        string address "optional"
        time joined
    }
    ACCOUNT {
        uint32 number "starts at 100001"
        uint32 owner "customer id"
        enum type "Savings or Checking"
        int64 balance "in cents"
        time opened
    }
    TRANSACTION {
        time time
        enum type "Open, Deposit, Withdrawal, TransferIn, TransferOut, Interest"
        int64 amount "in cents"
        int64 balance_after
        string note
    }
```

One customer can have many accounts, and each account keeps its full
transaction history. The data file is tab-separated text, one record per line:

```text
BANKDATA 2
NEXT      1007    100008
CUSTOMER  1001    1798008500  Priya  Sharma  priya.sharma@example.com  +91 90000 00001  1988-04-12  12 MG Road, Bengaluru
ACCOUNT   100001  1001        Savings  3712333  1798008500
TX        100001  1798008500  Deposit  1200000  3700000
```

## How the main operations work

### Adding a customer

```mermaid
sequenceDiagram
    actor User
    participant CLI
    participant Bank
    participant Validation
    participant Storage

    User->>CLI: name, email, phone, DOB, address
    CLI->>Bank: add_customer(info)
    Bank->>Validation: check each field
    Validation-->>Bank: cleaned values (trimmed, email lower-cased)
    Bank->>Bank: email already used by someone else?
    alt any check fails
        Bank-->>CLI: BankError("...")
        CLI-->>User: Error: ... (back to menu, nothing saved)
    else all good
        Bank->>Bank: assign next customer id
        Bank-->>CLI: id
        CLI->>Storage: save()
        CLI-->>User: Added customer 1007
    end
```

### Transferring money

Every check happens before any balance changes, so a transfer either fully
happens or doesn't happen at all.

```mermaid
flowchart TD
    start([transfer from A to B]) --> same{A == B?}
    same -- yes --> err1[Error: same account]
    same -- no --> pos{amount > 0?}
    pos -- no --> err2[Error: amount must be positive]
    pos -- yes --> exist{both accounts exist?}
    exist -- no --> err3[Error: no such account]
    exist -- yes --> funds{A has enough?}
    funds -- no --> err4[Error: insufficient funds]
    funds -- yes --> move[A.balance -= amount<br/>B.balance += amount]
    move --> log[Record TransferOut on A<br/>Record TransferIn on B]
    log --> save[Save to disk]
```

### Saving safely

```mermaid
sequenceDiagram
    participant Bank
    participant Disk

    Bank->>Disk: write everything to bank_data.txt.tmp
    Bank->>Disk: flush and check for write errors
    alt write failed
        Bank-->>Bank: throw, old bank_data.txt untouched
    else write ok
        Bank->>Disk: rename .tmp over bank_data.txt
        Note over Disk: rename replaces the file in one step,<br/>so there is never a half-written data file
    end
```

## Design decisions

**Money as whole cents (`int64_t`).** `Rs. 99.95` is stored as `9995`. Integer
math is exact, so balances never drift the way they did with `float`. Interest
is calculated in integers too, rounded to the nearest cent.

**Plain-text data file.** I can open it in any editor, diff it in git, and it
works across platforms. The loader checks every line and reports the line
number if something is wrong, instead of silently reading garbage.

**Account numbers and customer ids are never reused.** The next id is stored in
the file. If account #100004 is closed, no one else ever gets #100004, so old
statements and transfer notes always point to the right account.

**No deleting customers who still have accounts.** A real bank wouldn't let a
customer record disappear while money is still attached to it. You close the
accounts first, which means withdrawing or transferring the balance out.

**Closing requires a zero balance.** Same reasoning: money shouldn't vanish
because someone picked the wrong menu option.

**Validate first, change second.** Every `Bank` method runs all of its checks
before touching any data, so an error never leaves things half-updated.

**Errors as exceptions.** Rule violations throw `BankError` with a readable
message. The menu catches it, shows the message and carries on.

## Before and after

| | 2017 version | Now |
|---|---|---|
| Compiles on modern compilers | No | Yes (GCC, Clang, MSVC) |
| Code structure | One 190-line file | Library, CLI and tests split across ~20 files |
| Customer data | First and last name in fixed `char[10]` | Full profile: name, email, phone, DOB, address |
| Customers vs accounts | Same thing | Separate. One customer, many accounts |
| Money type | `float` | `int64_t` cents |
| File format | Raw memory dump | Validated plain text |
| Saving | Could lose data on delete | Atomic write-then-rename |
| Deposits / withdrawals / transfers | None (edit balance by hand) | Yes, with balance checks |
| Transaction history | None | Every change recorded |
| Interest | None | Monthly interest on savings |
| Search | By position in file | By name, email or phone |
| Reports | None | Bank summary, CSV statements |
| Input validation | None | Every field, every prompt |
| Bad menu input | Exits or loops forever | Re-prompts |
| Tests | None | 6 test suites, run in CI |

## Testing and CI

There are no test framework dependencies. `tests/check.hpp` has two small
macros, `CHECK` and `CHECK_THROWS`, and each test file is its own executable:

| Suite | What it covers |
|---|---|
| `test_money` | Parsing and formatting amounts, rejecting bad input |
| `test_customers` | Validation, unique emails, update, search, delete rules |
| `test_accounts` | Deposits, withdrawals, transfers, failed operations changing nothing, interest |
| `test_storage` | Save/load round trip, rejecting corrupt files, CSV export |
| `test_demo` | Sample data loads and only goes into an empty bank |
| `test_cli` | A full scripted menu session, including bad input and error messages |

```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

GitHub Actions builds the project and runs all suites on Ubuntu, macOS and
Windows for every push and pull request
([`.github/workflows/ci.yml`](.github/workflows/ci.yml)).

## Project layout

```text
include/bank/       public headers
  money.hpp         Cents type, parse_money, format_money
  customer.hpp      Customer and CustomerInfo
  account.hpp       Account, Transaction and their enums
  bank.hpp          Bank class, BankError, CSV export, demo data
  cli.hpp           run_cli
src/
  money.cpp         amount parsing and formatting
  account.cpp       enum <-> string names
  validation.cpp    customer field checks
  bank.cpp          banking rules
  storage.cpp       data file and CSV statements
  demo.cpp          sample customers for --demo
  cli.cpp           terminal menu
  main.cpp          command-line entry point
tests/              one executable per suite
```

## What I'd add next

- **PIN login** for customers, with hashed PINs, so a customer only sees their
  own accounts
- **SQLite storage** behind the same interface, once the data gets bigger
- **Overdraft limits and fees** for checking accounts
- **Scheduled transfers** and standing orders
- **A small GUI** (Qt or Dear ImGui) on top of the same `Bank` core
- **Audit log** of who changed what, separate from transaction history
