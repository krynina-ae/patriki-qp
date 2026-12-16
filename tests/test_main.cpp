// Запуск всех модульных тестов: qp_tests (или ctest).

#include <exception>
#include <iostream>

#include "test_framework.hpp"

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

int main() {
#ifdef _WIN32
    // Отчёт печатается в UTF-8; после тестов возвращаем прежнюю кодовую страницу.
    const UINT previous_code_page = GetConsoleOutputCP();
    SetConsoleOutputCP(CP_UTF8);
#endif
    std::size_t failed = 0;
    const auto& tests = testing::registry();
    for (const auto& test : tests) {
        try {
            test.body();
            std::cout << "[  OK  ] " << test.description << "\n";
        } catch (const testing::Failure& failure) {
            ++failed;
            std::cout << "[ FAIL ] " << test.description << " (" << test.name << ")\n        " << failure.message
                      << "\n";
        } catch (const std::exception& error) {
            ++failed;
            std::cout << "[ FAIL ] " << test.description << " (" << test.name
                      << ")\n        исключение: " << error.what() << "\n";
        }
    }
    std::cout << "\nТестов: " << tests.size() << ", пройдено: " << tests.size() - failed << ", с ошибками: " << failed
              << "\n";
#ifdef _WIN32
    std::cout.flush();
    SetConsoleOutputCP(previous_code_page);
#endif
    return failed == 0 ? 0 : 1;
}
