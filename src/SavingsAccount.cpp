#include "bank/SavingsAccount.hpp"

#include <cmath>
#include <iomanip>
#include <limits>
#include <ostream>
#include <stdexcept>
#include <utility>

namespace bank {

SavingsAccount::SavingsAccount(std::string accountNumber,
                               std::string owner,
                               Cents balance,
                               std::int32_t annualInterestBasisPoints)
    : Account(std::move(accountNumber), std::move(owner), balance),
      annualInterestBasisPoints_(annualInterestBasisPoints) {
    if (balance < 0) {
        throw std::invalid_argument("储蓄账户的初始余额不能为负数");
    }
    if (annualInterestBasisPoints < 0 || annualInterestBasisPoints > 100'000) {
        throw std::invalid_argument("年利率必须在 0% 到 1000% 之间");
    }
}

std::int32_t SavingsAccount::annualInterestBasisPoints() const noexcept {
    return annualInterestBasisPoints_;
}

std::string_view SavingsAccount::type() const noexcept {
    return "储蓄账户";
}

Cents SavingsAccount::settle() {
    if (balance() == 0 || annualInterestBasisPoints_ == 0) {
        return 0;
    }
    const auto calculated =
        static_cast<long double>(balance()) * annualInterestBasisPoints_ / 10'000.0L;
    if (calculated > static_cast<long double>(std::numeric_limits<Cents>::max())) {
        throw std::overflow_error("结算利息超出支持范围");
    }
    const auto interest = static_cast<Cents>(std::llround(calculated));
    if (interest > 0) {
        deposit(interest);
    }
    return interest;
}

void SavingsAccount::writeCsv(std::ostream& output) const {
    output << "SAVINGS," << std::quoted(accountNumber(), '"', '"') << ','
           << std::quoted(owner(), '"', '"') << ','
           << balance() << ',' << annualInterestBasisPoints_ << ',';
}

}  // namespace bank
