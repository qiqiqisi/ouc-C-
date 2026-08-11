#pragma once

#include <cstdint>
#include <iosfwd>
#include <string>
#include <string_view>

namespace bank {

using Cents = std::int64_t;

std::string formatMoney(Cents amount);
Cents parseMoney(std::string_view text);

class Account {
public:
    Account(std::string accountNumber, std::string owner, Cents balance);
    virtual ~Account() = default;

    Account(const Account&) = delete;
    Account& operator=(const Account&) = delete;
    Account(Account&&) noexcept = default;
    Account& operator=(Account&&) noexcept = default;

    const std::string& accountNumber() const noexcept;
    const std::string& owner() const noexcept;
    Cents balance() const noexcept;

    void deposit(Cents amount);
    virtual void withdraw(Cents amount);
    Account& operator+=(Cents amount);

    virtual std::string_view type() const noexcept = 0;
    virtual Cents settle() = 0;
    virtual void writeCsv(std::ostream& output) const = 0;

protected:
    void adjustBalance(Cents amount);

private:
    std::string accountNumber_;
    std::string owner_;
    Cents balance_;
};

std::ostream& operator<<(std::ostream& output, const Account& account);

}  // namespace bank
