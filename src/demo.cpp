// Sample data for `bank --demo`. All people, emails and phone numbers are fictional.

#include "bank/bank.hpp"

namespace bank {

void add_demo_data(Bank& bank) {
    if (!bank.customers().empty()) throw BankError("Demo data can only be added to an empty bank");

    CustomerId priya = bank.add_customer({"Priya", "Sharma", "priya.sharma@example.com",
                                          "+91 90000 00001", "1988-04-12",
                                          "12 MG Road, Bengaluru"});
    CustomerId rahul = bank.add_customer({"Rahul", "Mehta", "rahul.mehta@example.com",
                                          "+91 90000 00002", "1975-11-30",
                                          "45 Marine Drive, Mumbai"});
    CustomerId ananya = bank.add_customer({"Ananya", "Iyer", "ananya.iyer@example.com",
                                           "+91 90000 00003", "1996-07-21",
                                           "8 Anna Salai, Chennai"});
    CustomerId vikram = bank.add_customer({"Vikram", "Singh", "vikram.singh@example.com",
                                           "+91 90000 00004", "1982-01-05",
                                           "221 Civil Lines, Jaipur"});
    CustomerId sara = bank.add_customer({"Sara", "Thomas", "sara.thomas@example.com",
                                         "+91 90000 00005", "1999-09-14",
                                         "3 Fort Kochi Road, Kochi"});
    bank.add_customer({"Arjun", "Patel", "arjun.patel@example.com", "+91 90000 00006",
                       "2001-03-02", ""});  // new customer, no accounts yet

    AccountNumber priya_sav = bank.open_account(priya, AccountType::Savings, 25'000'00);
    AccountNumber priya_chk = bank.open_account(priya, AccountType::Checking, 8'500'00);
    AccountNumber rahul_sav = bank.open_account(rahul, AccountType::Savings, 1'20'000'00);
    AccountNumber rahul_chk = bank.open_account(rahul, AccountType::Checking, 15'000'00);
    AccountNumber ananya_sav = bank.open_account(ananya, AccountType::Savings, 5'000'00);
    AccountNumber vikram_chk = bank.open_account(vikram, AccountType::Checking, 42'750'50);
    AccountNumber sara_sav = bank.open_account(sara, AccountType::Savings, 2'000'00);

    bank.deposit(priya_sav, 12'000'00);  // salary
    bank.withdraw(priya_chk, 3'250'75);
    bank.transfer(priya_chk, ananya_sav, 1'500'00);
    bank.deposit(rahul_chk, 60'000'00);
    bank.transfer(rahul_chk, rahul_sav, 50'000'00);
    bank.withdraw(vikram_chk, 7'800'00);
    bank.transfer(vikram_chk, sara_sav, 2'500'00);
    bank.deposit(ananya_sav, 3'200'00);
    bank.apply_monthly_interest(400);  // 4% p.a. on savings
}

}  // namespace bank
