#include "bank/Account.hpp"

#include <algorithm>
#include <cctype>
#include <limits>
#include <ostream>
#include <stdexcept>
#include <utility>

namespace bank {
namespace {

bool isBlank(std::string_view value) {
    return value.empty() || std::all_of(value.begin(), value.end(), [](unsigned char character) {
               return std::isspace(character) != 0;
           });
}

void validateSingleLine(std::string_view value, std::string_view fieldName) {
    if (isBlank(value)) {
        throw std::invalid_argument(std::string(fieldName) + "不能为空");
    }
    if (value.find_first_of("\r\n") != std::string_view::npos) {
        throw std::invalid_argument(std::string(fieldName) + "不能包含换行符");
    }
}

}  // namespace

std::string formatMoney(Cents amount) {
    const bool negative = amount < 0;
    const auto absolute = negative
                              ? static_cast<std::uint64_t>(-(amount + 1)) + 1U
                              : static_cast<std::uint64_t>(amount);
    const auto whole = absolute / 100U;
    const auto fraction = absolute % 100U;

    std::string result = negative ? "-" : "";
    result += std::to_string(whole);
    result += '.';
    if (fraction < 10U) {
        result += '0';
    }
    result += std::to_string(fraction);
    return result;
}

Cents parseMoney(std::string_view text) {
    const auto first = text.find_first_not_of(" \t");
    const auto last = text.find_last_not_of(" \t");
    if (first == std::string_view::npos) {
        throw std::invalid_argument("金额不能为空");
    }
    text = text.substr(first, last - first + 1U);

    bool negative = false;
    if (text.front() == '+' || text.front() == '-') {
        negative = text.front() == '-';
        text.remove_prefix(1U);
    }
    if (text.empty()) {
        throw std::invalid_argument("金额格式无效");
    }

    const auto decimalPosition = text.find('.');
    if (decimalPosition != std::string_view::npos &&
        text.find('.', decimalPosition + 1U) != std::string_view::npos) {
        throw std::invalid_argument("金额格式无效");
    }

    const auto wholePart = text.substr(0U, decimalPosition);
    const auto fractionPart = decimalPosition == std::string_view::npos
                                  ? std::string_view{}
                                  : text.substr(decimalPosition + 1U);
    if (wholePart.empty() || fractionPart.size() > 2U) {
        throw std::invalid_argument("金额最多保留两位小数");
    }

    auto allDigits = [](std::string_view value) {
        return std::all_of(value.begin(), value.end(), [](unsigned char character) {
            return std::isdigit(character) != 0;
        });
    };
    if (!allDigits(wholePart) || (!fractionPart.empty() && !allDigits(fractionPart))) {
        throw std::invalid_argument("金额只能包含数字和小数点");
    }

    std::uint64_t whole = 0U;
    constexpr auto maxPositive = static_cast<std::uint64_t>(std::numeric_limits<Cents>::max());
    constexpr auto maxAbsolute = maxPositive + 1U;
    const auto limit = negative ? maxAbsolute : maxPositive;
    for (const char character : wholePart) {
        const auto digit = static_cast<std::uint64_t>(character - '0');
        if (whole > (limit / 100U - digit) / 10U) {
            throw std::out_of_range("金额超出支持范围");
        }
        whole = whole * 10U + digit;
    }

    std::uint64_t fraction = 0U;
    if (!fractionPart.empty()) {
        fraction = static_cast<std::uint64_t>(fractionPart.front() - '0') * 10U;
        if (fractionPart.size() == 2U) {
            fraction += static_cast<std::uint64_t>(fractionPart.back() - '0');
        }
    }

    if (whole > (limit - fraction) / 100U) {
        throw std::out_of_range("金额超出支持范围");
    }
    const auto absolute = whole * 100U + fraction;
    if (negative && absolute == maxAbsolute) {
        return std::numeric_limits<Cents>::min();
    }

    const auto signedValue = static_cast<Cents>(absolute);
    return negative ? -signedValue : signedValue;
}

Account::Account(std::string accountNumber, std::string owner, Cents balance)
    : accountNumber_(std::move(accountNumber)), owner_(std::move(owner)), balance_(balance) {
    validateSingleLine(accountNumber_, "账号");
    validateSingleLine(owner_, "户名");
}

const std::string& Account::accountNumber() const noexcept {
    return accountNumber_;
}

const std::string& Account::owner() const noexcept {
    return owner_;
}

Cents Account::balance() const noexcept {
    return balance_;
}

void Account::deposit(Cents amount) {
    if (amount <= 0) {
        throw std::invalid_argument("存款金额必须大于 0");
    }
    adjustBalance(amount);
}

void Account::withdraw(Cents amount) {
    if (amount <= 0) {
        throw std::invalid_argument("取款金额必须大于 0");
    }
    if (amount > balance_) {
        throw std::runtime_error("余额不足");
    }
    adjustBalance(-amount);
}

Account& Account::operator+=(Cents amount) {
    deposit(amount);
    return *this;
}

void Account::adjustBalance(Cents amount) {
    if ((amount > 0 && balance_ > std::numeric_limits<Cents>::max() - amount) ||
        (amount < 0 && balance_ < std::numeric_limits<Cents>::min() - amount)) {
        throw std::overflow_error("账户余额超出支持范围");
    }
    balance_ += amount;
}

std::ostream& operator<<(std::ostream& output, const Account& account) {
    output << '[' << account.type() << "] " << account.accountNumber() << " | "
           << account.owner() << " | ￥" << formatMoney(account.balance());
    return output;
}

}  // namespace bank
