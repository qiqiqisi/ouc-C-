#pragma once

#include "bank/Account.hpp"

namespace bank {

class CheckingAccount final : public Account {
public:
    CheckingAccount(std::string accountNumber,
                    std::string owner,
                    Cents balance,
                    Cents overdraftLimit,
                    Cents settlementFee);

    Cents overdraftLimit() const noexcept;
    Cents settlementFee() const noexcept;
    std::string_view type() const noexcept override;
    void withdraw(Cents amount) override;
    Cents settle() override;
    void writeCsv(std::ostream& output) const override;

private:
    Cents overdraftLimit_;
    Cents settlementFee_;
};

}  // namespace bank
