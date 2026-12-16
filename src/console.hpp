#pragma once

// Ввод и вывод в консоли с поддержкой кириллицы.
//
// Внутри программы весь текст хранится в UTF-8. В Windows консоль работает
// в UTF-16, поэтому текст передаётся через ReadConsoleW/WriteConsoleW и
// русские буквы отображаются правильно без настройки кодовой страницы.
// Если ввод или вывод перенаправлен в файл, байты передаются без изменений.

#include <string>
#include <vector>

namespace qp {
namespace console {

// Подготовка консоли: вызывается один раз в начале main().
void setup();

// Заголовок окна консоли (только Windows).
void set_title(const std::string& title);

// Аргументы командной строки в UTF-8 (без имени программы).
std::vector<std::string> arguments(int argc, char** argv);

bool stdin_is_terminal();
bool stdout_is_terminal();

// Читает строку без символов конца строки. false — ввод закончился.
bool read_line(std::string& line);

// Читает все байты со стандартного ввода (когда ввод перенаправлен).
std::string read_all_stdin();

// Вывод текста (UTF-8) в стандартный вывод и в поток ошибок.
void out(const std::string& text);
void err(const std::string& text);

}  // namespace console
}  // namespace qp
