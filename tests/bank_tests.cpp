#include "bank/Bank.hpp"
#include "bank/CheckingAccount.hpp"
#include "bank/SavingsAccount.hpp"

#include <filesystem>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>

namespace {

int failures = 0;

void check(bool condition, const std::string& message) {
    if (!condition) {
        ++failures;
        std::cerr << "[FAIL] " << message << '\n';
    }
}

template <typename Exception, typename Callable>
void checkThrows(Callable&& callable, const std::string& message) {
    try {
        callable();
        check(false, message);
    } catch (const Exception&) {
        check(true, message);
    } catch (...) {
        check(false, message + "（异常类型不匹配）");
    }
}

void testMoney() {
    check(bank::parseMoney("0") == 0, "整数金额解析");
    check(bank::parseMoney(" 12.5 ") == 1'250, "一位小数金额解析");
    check(bank::parseMoney("-0.01") == -1, "负数金额解析");
    check(bank::formatMoney(1'205) == "12.05", "金额格式化");
    checkThrows<std::invalid_argument>([] { bank::parseMoney("1.234"); },
                                       "拒绝三位小数");
}

void testAccountRules() {
    bank::SavingsAccount savings("S001", "张三", 10'000, 250);
    savings += 500;
    check(savings.balance() == 10'500, "运算符重载完成存款");
    check(savings.settle() == 263, "储蓄账户按基点计息并四舍五入");
    check(savings.balance() == 10'763, "利息计入余额");
    checkThrows<std::runtime_error>([&savings] { savings.withdraw(20'000); },
                                    "储蓄账户不可透支");

    bank::CheckingAccount checking("C001", "李四", 1'000, 5'000, 200);
    checking.withdraw(4'000);
    check(checking.balance() == -3'000, "支票账户可在额度内透支");
    checkThrows<std::runtime_error>([&checking] { checking.withdraw(2'001); },
                                    "支票账户不可超过透支额度");
    check(checking.settle() == -200, "支票账户扣除结算费");
}

void testBankOperations() {
    bank::Bank bankSystem;
    check(bankSystem.addAccount(
              std::make_unique<bank::SavingsAccount>("S002", "甲", 20'000, 100)),
          "添加储蓄账户");
    check(bankSystem.addAccount(
              std::make_unique<bank::CheckingAccount>("C002", "乙", 5'000, 2'000, 100)),
          "添加支票账户");
    check(!bankSystem.addAccount(
              std::make_unique<bank::SavingsAccount>("S002", "丙", 0, 0)),
          "拒绝重复账号");

    bankSystem.transfer("S002", "C002", 3'000);
    check(bankSystem.findAccount("S002")->balance() == 17'000, "转账扣减转出账户");
    check(bankSystem.findAccount("C002")->balance() == 8'000, "转账增加转入账户");

    bankSystem.sortByBalanceDescending();
    check(bankSystem.accounts().front()->accountNumber() == "S002", "按余额降序排序");
    bankSystem.sortByAccountNumber();
    check(bankSystem.accounts().front()->accountNumber() == "C002", "按账号排序");
}

void testPersistence() {
    const auto path = std::filesystem::temp_directory_path() / "ouc_bank_account_test.csv";
    std::error_code ignored;
    std::filesystem::remove(path, ignored);

    bank::Bank original;
    original.addAccount(std::make_unique<bank::SavingsAccount>(
        "S,003", "王\"小明", 123'456, 325));
    original.addAccount(std::make_unique<bank::CheckingAccount>(
        "C003", "赵六", -500, 10'000, 50));
    original.save(path);

    bank::Bank restored;
    check(restored.load(path) == 2U, "读取已保存账户数量");
    const auto* savings = dynamic_cast<const bank::SavingsAccount*>(restored.findAccount("S,003"));
    check(savings != nullptr, "恢复包含逗号和引号的 CSV 字段");
    check(savings != nullptr && savings->annualInterestBasisPoints() == 325,
          "恢复储蓄账户参数");
    const auto* checking = dynamic_cast<const bank::CheckingAccount*>(restored.findAccount("C003"));
    check(checking != nullptr && checking->balance() == -500, "恢复支票账户负余额");

    std::filesystem::remove(path, ignored);
}

}  // namespace

int main() {
    testMoney();
    testAccountRules();
    testBankOperations();
    testPersistence();

    if (failures == 0) {
        std::cout << "All tests passed.\n";
        return 0;
    }
    std::cerr << failures << " test(s) failed.\n";
    return 1;
}
