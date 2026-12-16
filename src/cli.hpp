#pragma once

// Консольные команды: qp encode, qp decode, qp analyze, qp demo.

#include <cstddef>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include "charset.hpp"
#include "encoder.hpp"

namespace qp {
namespace app {

// Ошибка в параметрах командной строки.
class UsageError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

struct CliOptions {
    std::string command;              // encode, decode, analyze, demo, help, version
    std::optional<std::string> text;  // текст из командной строки
    std::string input;                // -i: файл с исходными данными
    std::string output;               // -o: файл для результата
    Charset charset = Charset::Utf8;  // -c
    EncodeOptions encode;             // -l, --eol, --binary
    bool strict = false;              // --strict
    bool explain = false;             // -e
    std::size_t rows = 500;  // --rows: сколько шагов разбора показывать (0 — все)
};

CliOptions parse_arguments(const std::vector<std::string>& args);

std::string help_text();
std::string version_text();

// Выполняет команду; возвращает код завершения: 0 — успех, 1 — ошибка, 2 — неверные параметры.
int run_cli(const std::vector<std::string>& args);

}  // namespace app
}  // namespace qp
