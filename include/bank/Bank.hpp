#pragma once

#include "bank/Account.hpp"

#include <filesystem>
#include <memory>
#include <string_view>
#include <vector>

namespace bank {

class Bank {
public:
    using AccountList = std::vector<std::unique_ptr<Account>>;

    bool addAccount(std::unique_ptr<Account> account);
    Account* findAccount(std::string_view accountNumber) noexcept;
    const Account* findAccount(std::string_view accountNumber) const noexcept;

    void deposit(std::string_view accountNumber, Cents amount);
    void withdraw(std::string_view accountNumber, Cents amount);
    void transfer(std::string_view fromAccountNumber,
                  std::string_view toAccountNumber,
                  Cents amount);
    Cents settle(std::string_view accountNumber);

    void sortByAccountNumber();
    void sortByBalanceDescending();

    std::size_t load(const std::filesystem::path& path);
    void save(const std::filesystem::path& path) const;

    const AccountList& accounts() const noexcept;
    std::size_t size() const noexcept;

private:
    Account& requireAccount(std::string_view accountNumber);
    AccountList accounts_;
};

}  // namespace bank
