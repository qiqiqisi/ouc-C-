#include "bank/CheckingAccount.hpp"

#include <iomanip>
#include <limits>
#include <ostream>
#include <stdexcept>
#include <utility>

namespace bank {

CheckingAccount::CheckingAccount(std::string accountNumber,
                                 std::string owner,
                                 Cents balance,
                                 Cents overdraftLimit,
                                 Cents settlementFee)
    : Account(std::move(accountNumber), std::move(owner), balance),
      overdraftLimit_(overdraftLimit),
      settlementFee_(settlementFee) {
    if (overdraftLimit < 0) {
        throw std::invalid_argument("透支额度不能为负数");
    }
    if (settlementFee < 0) {
        throw std::invalid_argument("结算手续费不能为负数");
    }
    if (balance < -overdraftLimit) {
        throw std::invalid_argument("初始余额不能低于透支下限");
    }
}

Cents CheckingAccount::overdraftLimit() const noexcept {
    return overdraftLimit_;
}

Cents CheckingAccount::settlementFee() const noexcept {
    return settlementFee_;
}

std::string_view CheckingAccount::type() const noexcept {
    return "支票账户";
}

void CheckingAccount::withdraw(Cents amount) {
    if (amount <= 0) {
        throw std::invalid_argument("取款金额必须大于 0");
    }
    if (balance() < std::numeric_limits<Cents>::min() + amount ||
        balance() - amount < -overdraftLimit_) {
        throw std::runtime_error("余额与透支额度不足");
    }
    adjustBalance(-amount);
}

Cents CheckingAccount::settle() {
    if (settlementFee_ == 0) {
        return 0;
    }
    withdraw(settlementFee_);
    return -settlementFee_;
}

void CheckingAccount::writeCsv(std::ostream& output) const {
    output << "CHECKING," << std::quoted(accountNumber(), '"', '"') << ','
           << std::quoted(owner(), '"', '"') << ','
           << balance() << ',' << overdraftLimit_ << ',' << settlementFee_;
}

}  // namespace bank
