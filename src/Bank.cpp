#include "bank/Bank.hpp"

#include "bank/CheckingAccount.hpp"
#include "bank/SavingsAccount.hpp"

#include <algorithm>
#include <charconv>
#include <fstream>
#include <stdexcept>
#include <string>
#include <system_error>
#include <utility>

namespace bank {
namespace {

constexpr std::string_view csvHeader =
    "type,account_number,owner,balance_cents,parameter_1,parameter_2";

std::vector<std::string> parseCsvRow(std::string_view line) {
    std::vector<std::string> fields;
    std::string field;
    bool inQuotes = false;
    bool quoteClosed = false;

    for (std::size_t index = 0; index < line.size(); ++index) {
        const char character = line[index];
        if (inQuotes) {
            if (character == '"') {
                if (index + 1U < line.size() && line[index + 1U] == '"') {
                    field += '"';
                    ++index;
                } else {
                    inQuotes = false;
                    quoteClosed = true;
                }
            } else {
                field += character;
            }
            continue;
        }

        if (character == ',') {
            fields.push_back(std::move(field));
            field.clear();
            quoteClosed = false;
        } else if (character == '"' && field.empty() && !quoteClosed) {
            inQuotes = true;
        } else if (quoteClosed) {
            throw std::runtime_error("CSV 引号后存在无效字符");
        } else {
            field += character;
        }
    }

    if (inQuotes) {
        throw std::runtime_error("CSV 引号未闭合");
    }
    fields.push_back(std::move(field));
    return fields;
}

template <typename Integer>
Integer parseInteger(std::string_view value, std::string_view fieldName) {
    if (value.empty()) {
        throw std::runtime_error(std::string(fieldName) + "不能为空");
    }
    Integer result{};
    const auto [end, error] = std::from_chars(value.data(), value.data() + value.size(), result);
    if (error != std::errc{} || end != value.data() + value.size()) {
        throw std::runtime_error(std::string(fieldName) + "不是有效整数");
    }
    return result;
}

std::unique_ptr<Account> accountFromFields(const std::vector<std::string>& fields) {
    if (fields.size() != 6U) {
        throw std::runtime_error("字段数量应为 6");
    }

    const auto balance = parseInteger<Cents>(fields[3], "余额");
    if (fields[0] == "SAVINGS") {
        if (!fields[5].empty()) {
            throw std::runtime_error("储蓄账户包含多余字段");
        }
        return std::make_unique<SavingsAccount>(
            fields[1], fields[2], balance,
            parseInteger<std::int32_t>(fields[4], "年利率基点"));
    }
    if (fields[0] == "CHECKING") {
        return std::make_unique<CheckingAccount>(
            fields[1], fields[2], balance,
            parseInteger<Cents>(fields[4], "透支额度"),
            parseInteger<Cents>(fields[5], "结算手续费"));
    }
    throw std::runtime_error("未知账户类型：" + fields[0]);
}

}  // namespace

bool Bank::addAccount(std::unique_ptr<Account> account) {
    if (!account) {
        throw std::invalid_argument("账户对象不能为空");
    }
    if (findAccount(account->accountNumber()) != nullptr) {
        return false;
    }
    accounts_.push_back(std::move(account));
    return true;
}

Account* Bank::findAccount(std::string_view accountNumber) noexcept {
    const auto iterator = std::find_if(accounts_.begin(), accounts_.end(),
                                       [accountNumber](const auto& account) {
                                           return account->accountNumber() == accountNumber;
                                       });
    return iterator == accounts_.end() ? nullptr : iterator->get();
}

const Account* Bank::findAccount(std::string_view accountNumber) const noexcept {
    const auto iterator = std::find_if(accounts_.cbegin(), accounts_.cend(),
                                       [accountNumber](const auto& account) {
                                           return account->accountNumber() == accountNumber;
                                       });
    return iterator == accounts_.cend() ? nullptr : iterator->get();
}

void Bank::deposit(std::string_view accountNumber, Cents amount) {
    requireAccount(accountNumber).deposit(amount);
}

void Bank::withdraw(std::string_view accountNumber, Cents amount) {
    requireAccount(accountNumber).withdraw(amount);
}

void Bank::transfer(std::string_view fromAccountNumber,
                    std::string_view toAccountNumber,
                    Cents amount) {
    if (fromAccountNumber == toAccountNumber) {
        throw std::invalid_argument("转出和转入账户不能相同");
    }
    Account& source = requireAccount(fromAccountNumber);
    Account& destination = requireAccount(toAccountNumber);

    source.withdraw(amount);
    try {
        destination.deposit(amount);
    } catch (...) {
        source.deposit(amount);
        throw;
    }
}

Cents Bank::settle(std::string_view accountNumber) {
    return requireAccount(accountNumber).settle();
}

void Bank::sortByAccountNumber() {
    std::sort(accounts_.begin(), accounts_.end(), [](const auto& left, const auto& right) {
        return left->accountNumber() < right->accountNumber();
    });
}

void Bank::sortByBalanceDescending() {
    std::stable_sort(accounts_.begin(), accounts_.end(), [](const auto& left, const auto& right) {
        return left->balance() > right->balance();
    });
}

std::size_t Bank::load(const std::filesystem::path& path) {
    std::ifstream input(path, std::ios::binary);
    if (!input) {
        if (!std::filesystem::exists(path)) {
            accounts_.clear();
            return 0U;
        }
        throw std::runtime_error("无法打开账户数据文件：" + path.string());
    }

    std::string header;
    if (!std::getline(input, header)) {
        throw std::runtime_error("账户数据文件为空");
    }
    if (!header.empty() && header.back() == '\r') {
        header.pop_back();
    }
    if (header.size() >= 3U && header.compare(0U, 3U, "\xEF\xBB\xBF") == 0) {
        header.erase(0U, 3U);
    }
    if (header != csvHeader) {
        throw std::runtime_error("账户数据文件表头不匹配");
    }

    AccountList loadedAccounts;
    std::string line;
    std::size_t lineNumber = 1U;
    while (std::getline(input, line)) {
        ++lineNumber;
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (line.empty()) {
            continue;
        }
        try {
            auto account = accountFromFields(parseCsvRow(line));
            const auto duplicate = std::any_of(
                loadedAccounts.cbegin(), loadedAccounts.cend(), [&account](const auto& existing) {
                    return existing->accountNumber() == account->accountNumber();
                });
            if (duplicate) {
                throw std::runtime_error("账号重复：" + account->accountNumber());
            }
            loadedAccounts.push_back(std::move(account));
        } catch (const std::exception& error) {
            throw std::runtime_error("第 " + std::to_string(lineNumber) + " 行错误：" + error.what());
        }
    }
    if (!input.eof()) {
        throw std::runtime_error("读取账户数据时发生错误");
    }

    accounts_ = std::move(loadedAccounts);
    return accounts_.size();
}

void Bank::save(const std::filesystem::path& path) const {
    const auto parent = path.parent_path();
    if (!parent.empty()) {
        std::error_code error;
        std::filesystem::create_directories(parent, error);
        if (error) {
            throw std::runtime_error("无法创建数据目录：" + error.message());
        }
    }

    std::ofstream output(path, std::ios::binary | std::ios::trunc);
    if (!output) {
        throw std::runtime_error("无法写入账户数据文件：" + path.string());
    }
    output << csvHeader << '\n';
    for (const auto& account : accounts_) {
        account->writeCsv(output);
        output << '\n';
    }
    output.flush();
    if (!output) {
        throw std::runtime_error("保存账户数据时发生错误");
    }
}

const Bank::AccountList& Bank::accounts() const noexcept {
    return accounts_;
}

std::size_t Bank::size() const noexcept {
    return accounts_.size();
}

Account& Bank::requireAccount(std::string_view accountNumber) {
    Account* account = findAccount(accountNumber);
    if (account == nullptr) {
        throw std::runtime_error("未找到账户：" + std::string(accountNumber));
    }
    return *account;
}

}  // namespace bank
