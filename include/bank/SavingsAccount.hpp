#pragma once

#include "bank/Account.hpp"

#include <cstdint>

namespace bank {

class SavingsAccount final : public Account {
public:
    SavingsAccount(std::string accountNumber,
                   std::string owner,
                   Cents balance,
                   std::int32_t annualInterestBasisPoints);

    std::int32_t annualInterestBasisPoints() const noexcept;
    std::string_view type() const noexcept override;
    Cents settle() override;
    void writeCsv(std::ostream& output) const override;

private:
    std::int32_t annualInterestBasisPoints_;
};

}  // namespace bank
