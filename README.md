<div align="center">

# 🏦 OUC 银行账户管理系统

基于 C++17 的命令行银行账户模拟程序，用一个小项目串联面向对象、STL、运算符重载与文件 I/O。

[![C++ CI](https://github.com/qiqiqisi/ouc-bank-account-symstem/actions/workflows/ci.yml/badge.svg)](https://github.com/qiqiqisi/ouc-bank-account-symstem/actions/workflows/ci.yml)
![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C?logo=cplusplus&logoColor=white)
![CMake](https://img.shields.io/badge/CMake-3.16%2B-064F8C?logo=cmake&logoColor=white)

[快速开始](#-快速开始) · [功能一览](#-功能一览) · [设计说明](#-设计说明) · [运行测试](#-运行测试)

</div>

> [!NOTE]
> 这是中国海洋大学 C++ / 面向对象程序设计课程项目，用于学习与演示，不是真实银行业务系统。

## ✨ 功能一览

- 👤 创建、查询和展示银行账户
- 💰 存款、取款与账户间转账
- 🌱 储蓄账户：按年利率结算利息，不允许透支
- 🧾 支票账户：支持透支额度，结算时收取手续费
- 🔎 使用 STL 算法按账号或余额排序、按账号查找
- 💾 使用 CSV 文件读取和保存账户数据
- 🧮 金额统一以“分”存储，避免浮点数精度误差
- 🧪 内置自动化测试，并通过 GitHub Actions 在 Windows 与 Linux 构建

## 👀 运行预览

```text
========== 银行账户管理系统 ==========
 1. 创建储蓄账户       6. 取款
 2. 创建支票账户       7. 转账
 3. 显示全部账户       8. 账户结算
 4. 查询账户           9. 按账号排序
 5. 存款              10. 按余额降序排序
 0. 保存并退出
======================================
```

示例数据启动后可看到：

```text
[储蓄账户] 20250001 | 张三 | ￥1250.00 | 年利率 2.50%
[支票账户] 20250002 | 李四 | ￥800.00 | 透支额度 ￥500.00 | 结算费 ￥5.00
```

## 🚀 快速开始

### 环境要求

- 支持 C++17 的编译器：GCC、Clang 或 MSVC
- CMake 3.16 或更高版本
- Git（仅克隆仓库时需要）

### 1. 获取项目

```bash
git clone https://github.com/qiqiqisi/ouc-bank-account-symstem.git
cd ouc-bank-account-symstem
```

### 2. 编译

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

### 3. 运行

Linux / macOS：

```bash
./build/bank_account data/accounts.csv
```

Windows 使用 Visual Studio 生成器时：

```powershell
.\build\Release\bank_account.exe data\accounts.csv
```

Windows 使用 MinGW 时：

```powershell
.\build\bank_account.exe data\accounts.csv
```

程序第一个参数是数据文件路径。省略该参数时，默认使用 `data/accounts.csv`。

## 🧠 设计说明

```mermaid
classDiagram
    class Account {
        <<abstract>>
        -accountNumber
        -owner
        -balance
        +deposit()
        +withdraw()
        +settle()*
    }
    class SavingsAccount {
        -annualInterestBasisPoints
        +settle()
    }
    class CheckingAccount {
        -overdraftLimit
        -settlementFee
        +withdraw()
        +settle()
    }
    class Bank {
        -accounts
        +addAccount()
        +findAccount()
        +transfer()
        +load()
        +save()
    }

    Account <|-- SavingsAccount
    Account <|-- CheckingAccount
    Bank o-- Account
```

### 课程知识点对应关系

| 知识点 | 项目中的实现 |
| --- | --- |
| 抽象类与继承 | `Account` 抽象基类，`SavingsAccount`、`CheckingAccount` 派生类 |
| 虚函数与多态 | 不同账户分别实现 `settle()`，支票账户重写 `withdraw()` |
| 运算符重载 | `Account::operator+=` 用于存款，`operator<<` 用于格式化展示 |
| STL 容器 | `std::vector<std::unique_ptr<Account>>` 管理多态对象 |
| STL 算法 | `std::find_if`、`std::sort`、`std::stable_sort` |
| 文件 I/O | CSV 数据的读取、校验和保存 |
| 异常处理 | 拒绝重复账号、非法金额、余额不足和损坏的数据文件 |
| 多文件工程 | 头文件、实现文件、主程序和测试分离 |

### 关键取舍

1. **不用 `double` 保存金额**：所有金额都使用 64 位整数表示“分”，避免 `0.1 + 0.2` 一类精度问题。
2. **使用智能指针管理账户**：`std::unique_ptr` 明确对象所有权，不需要手动释放内存。
3. **导入失败不覆盖原文件**：CSV 表头、字段或账户规则不合法时，程序会停止启动，避免带着残缺数据继续保存。
4. **转账失败自动回滚**：转入步骤发生异常时，已经扣除的转出金额会退回。

## 📁 项目结构

```text
.
├── .github/workflows/ci.yml    # Windows / Linux 持续集成
├── data/accounts.csv           # 可直接运行的示例数据
├── include/bank/               # 类声明
│   ├── Account.hpp
│   ├── Bank.hpp
│   ├── CheckingAccount.hpp
│   └── SavingsAccount.hpp
├── src/                        # 业务实现与命令行入口
├── tests/bank_tests.cpp        # 自动化测试
└── CMakeLists.txt              # 跨平台构建配置
```

## 💾 数据格式

账户保存为 UTF-8 CSV 文件：

```csv
type,account_number,owner,balance_cents,parameter_1,parameter_2
SAVINGS,"20250001","张三",125000,250,
CHECKING,"20250002","李四",80000,50000,500
```

| 类型 | `parameter_1` | `parameter_2` |
| --- | --- | --- |
| `SAVINGS` | 年利率，单位为基点；`250` = `2.50%` | 留空 |
| `CHECKING` | 透支额度，单位为分 | 结算手续费，单位为分 |

> [!IMPORTANT]
> 不建议直接用电子表格软件修改金额单位。比如 `125000` 表示 `1250.00` 元，而不是 125000 元。

## 🧪 运行测试

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON
cmake --build build --config Debug
ctest --test-dir build --build-config Debug --output-on-failure
```

测试覆盖金额解析、账户规则、透支边界、转账、排序，以及包含逗号和引号的 CSV 往返读写。

## 🛠️ 后续可扩展方向

- 记录每笔交易并提供账单查询
- 增加账户冻结、销户与身份验证
- 将 CSV 替换为 SQLite 数据库
- 提供图形界面或 REST API

这些能力当前没有假装实现；如果要把项目用于课程答辩，建议先彻底理解现有规则，再按老师要求选择性扩展。

## ⚠️ 使用边界

本项目没有用户认证、数据加密、并发控制、审计日志或监管合规设计。请勿存储真实身份信息、银行卡号或用于任何真实资金业务。
