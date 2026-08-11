#include "bank/Bank.hpp"
#include "bank/CheckingAccount.hpp"
#include "bank/SavingsAccount.hpp"

#include <charconv>
#include <cstdint>
#include <filesystem>
#include <iostream>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#endif

namespace {

std::string prompt(std::string_view message) {
    std::cout << message;
    std::string value;
    if (!std::getline(std::cin, value)) {
        throw std::runtime_error("输入已结束");
    }
    return value;
}

int parseChoice(std::string_view text) {
    int choice = -1;
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), choice);
    if (error != std::errc{} || end != text.data() + text.size()) {
        return -1;
    }
    return choice;
}

bank::Cents promptMoney(std::string_view message) {
    return bank::parseMoney(prompt(message));
}

std::int32_t promptInterestRate() {
    const auto basisPoints = promptMoney("年利率（%，例如 2.50）：");
    if (basisPoints < 0 || basisPoints > std::numeric_limits<std::int32_t>::max()) {
        throw std::invalid_argument("年利率超出支持范围");
    }
    return static_cast<std::int32_t>(basisPoints);
}

void printAccount(const bank::Account& account) {
    std::cout << account;
    if (const auto* savings = dynamic_cast<const bank::SavingsAccount*>(&account)) {
        std::cout << " | 年利率 "
                  << bank::formatMoney(savings->annualInterestBasisPoints()) << '%';
    } else if (const auto* checking = dynamic_cast<const bank::CheckingAccount*>(&account)) {
        std::cout << " | 透支额度 ￥" << bank::formatMoney(checking->overdraftLimit())
                  << " | 结算费 ￥" << bank::formatMoney(checking->settlementFee());
    }
    std::cout << '\n';
}

void printAll(const bank::Bank& bankSystem) {
    if (bankSystem.accounts().empty()) {
        std::cout << "当前没有账户。\n";
        return;
    }
    for (const auto& account : bankSystem.accounts()) {
        printAccount(*account);
    }
}

void addSavingsAccount(bank::Bank& bankSystem) {
    auto account = std::make_unique<bank::SavingsAccount>(
        prompt("账号："), prompt("户名："), promptMoney("初始余额："), promptInterestRate());
    if (!bankSystem.addAccount(std::move(account))) {
        throw std::runtime_error("账号已存在");
    }
    std::cout << "储蓄账户创建成功。\n";
}

void addCheckingAccount(bank::Bank& bankSystem) {
    auto account = std::make_unique<bank::CheckingAccount>(
        prompt("账号："), prompt("户名："), promptMoney("初始余额："),
        promptMoney("透支额度："), promptMoney("结算手续费："));
    if (!bankSystem.addAccount(std::move(account))) {
        throw std::runtime_error("账号已存在");
    }
    std::cout << "支票账户创建成功。\n";
}

void findAndPrint(const bank::Bank& bankSystem) {
    const auto accountNumber = prompt("要查询的账号：");
    const auto* account = bankSystem.findAccount(accountNumber);
    if (account == nullptr) {
        throw std::runtime_error("未找到账户：" + accountNumber);
    }
    printAccount(*account);
}

void deposit(bank::Bank& bankSystem) {
    const auto accountNumber = prompt("账号：");
    bankSystem.deposit(accountNumber, promptMoney("存款金额："));
    std::cout << "存款成功。\n";
}

void withdraw(bank::Bank& bankSystem) {
    const auto accountNumber = prompt("账号：");
    bankSystem.withdraw(accountNumber, promptMoney("取款金额："));
    std::cout << "取款成功。\n";
}

void transfer(bank::Bank& bankSystem) {
    const auto source = prompt("转出账号：");
    const auto destination = prompt("转入账号：");
    bankSystem.transfer(source, destination, promptMoney("转账金额："));
    std::cout << "转账成功。\n";
}

void settle(bank::Bank& bankSystem) {
    const auto accountNumber = prompt("要结算的账号：");
    const auto change = bankSystem.settle(accountNumber);
    std::cout << "结算完成，本次余额变动：￥" << bank::formatMoney(change) << "\n";
}

void printMenu() {
    std::cout << "\n========== 银行账户管理系统 ==========\n"
                 " 1. 创建储蓄账户\n"
                 " 2. 创建支票账户\n"
                 " 3. 显示全部账户\n"
                 " 4. 查询账户\n"
                 " 5. 存款\n"
                 " 6. 取款\n"
                 " 7. 转账\n"
                 " 8. 账户结算\n"
                 " 9. 按账号排序\n"
                 "10. 按余额降序排序\n"
                 " 0. 保存并退出\n"
                 "======================================\n";
}

void executeChoice(int choice, bank::Bank& bankSystem) {
    switch (choice) {
        case 1:
            addSavingsAccount(bankSystem);
            break;
        case 2:
            addCheckingAccount(bankSystem);
            break;
        case 3:
            printAll(bankSystem);
            break;
        case 4:
            findAndPrint(bankSystem);
            break;
        case 5:
            deposit(bankSystem);
            break;
        case 6:
            withdraw(bankSystem);
            break;
        case 7:
            transfer(bankSystem);
            break;
        case 8:
            settle(bankSystem);
            break;
        case 9:
            bankSystem.sortByAccountNumber();
            std::cout << "已按账号排序。\n";
            break;
        case 10:
            bankSystem.sortByBalanceDescending();
            std::cout << "已按余额降序排序。\n";
            break;
        default:
            std::cout << "无效选项，请重新输入。\n";
    }
}

}  // namespace

int main(int argc, char* argv[]) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    const std::filesystem::path dataPath = argc > 1 ? argv[1] : "data/accounts.csv";
    bank::Bank bankSystem;
    try {
        const auto loaded = bankSystem.load(dataPath);
        std::cout << "已从 " << dataPath.string() << " 读取 " << loaded << " 个账户。\n";
    } catch (const std::exception& error) {
        std::cerr << "读取失败：" << error.what() << "\n为避免覆盖原数据，程序已停止。\n";
        return 1;
    }

    while (true) {
        printMenu();
        try {
            const int choice = parseChoice(prompt("请选择："));
            if (choice == 0) {
                bankSystem.save(dataPath);
                std::cout << "数据已保存，再见。\n";
                return 0;
            }
            executeChoice(choice, bankSystem);
        } catch (const std::exception& error) {
            std::cout << "操作失败：" << error.what() << '\n';
            if (!std::cin) {
                return 1;
            }
        }
    }
}
