cmake_minimum_required(VERSION 3.16)

project(ouc_bank_account_system VERSION 1.0.0 LANGUAGES CXX)

option(BUILD_TESTING "Build automated tests" ON)

add_library(bank_core
    src/Account.cpp
    src/Bank.cpp
    src/CheckingAccount.cpp
    src/SavingsAccount.cpp
)

target_include_directories(bank_core PUBLIC include)
target_compile_features(bank_core PUBLIC cxx_std_17)

if(MSVC)
    target_compile_options(bank_core PRIVATE /W4 /permissive- /utf-8)
else()
    target_compile_options(bank_core PRIVATE -Wall -Wextra -Wpedantic -Wshadow)
endif()

add_executable(bank_account src/main.cpp)
target_link_libraries(bank_account PRIVATE bank_core)

if(MSVC)
    target_compile_options(bank_account PRIVATE /W4 /permissive- /utf-8)
else()
    target_compile_options(bank_account PRIVATE -Wall -Wextra -Wpedantic -Wshadow)
endif()

include(CTest)
if(BUILD_TESTING)
    add_executable(bank_tests tests/bank_tests.cpp)
    target_link_libraries(bank_tests PRIVATE bank_core)
    if(MSVC)
        target_compile_options(bank_tests PRIVATE /W4 /permissive- /utf-8)
    else()
        target_compile_options(bank_tests PRIVATE -Wall -Wextra -Wpedantic -Wshadow)
    endif()
    add_test(NAME bank_tests COMMAND bank_tests)
endif()
