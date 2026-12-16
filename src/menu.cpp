#include "menu.hpp"

#include <exception>
#include <string>
#include <vector>

#include "analysis.hpp"
#include "charset.hpp"
#include "console.hpp"
#include "decoder.hpp"
#include "encoder.hpp"
#include "file_io.hpp"
#include "report.hpp"
#include "trace.hpp"
#include "version.hpp"

namespace qp {
namespace app {

namespace {

struct Settings {
    Charset charset = Charset::Utf8;
    EncodeOptions encode;
    bool strict = false;
    bool explain = true;
    std::size_t rows = 500;
};

// Ввод закончился (Ctrl+Z / Ctrl+D или конец перенаправленного файла).
struct InputClosed {};

std::string trim(const std::string& text) {
    const std::size_t first = text.find_first_not_of(" \t");
    if (first == std::string::npos) return "";
    const std::size_t last = text.find_last_not_of(" \t");
    return text.substr(first, last - first + 1);
}

std::string ask(const std::string& prompt) {
    console::out(prompt);
    std::string answer;
    if (!console::read_line(answer)) throw InputClosed();
    return answer;
}

// Путь к файлу: убираем кавычки, которые добавляет перетаскивание файла в окно консоли.
std::string ask_path(const std::string& prompt) {
    std::string path = trim(ask(prompt));
    if (path.size() >= 2 && (path.front() == '"' || path.front() == '\'') && path.back() == path.front()) {
        path = path.substr(1, path.size() - 2);
    }
    return path;
}

bool ask_yes(const std::string& prompt) {
    const std::string answer = trim(ask(prompt));
    return answer == "д" || answer == "Д" || answer == "да" || answer == "Да" || answer == "y" || answer == "Y" ||
           answer == "yes";
}

// Несколько строк до пустой строки.
std::vector<std::string> ask_lines(const std::string& prompt) {
    console::out(prompt + "\n");
    std::vector<std::string> lines;
    while (true) {
        const std::string line = ask("> ");
        if (line.empty()) break;
        lines.push_back(line);
    }
    return lines;
}

std::string join(const std::vector<std::string>& lines, const std::string& separator) {
    std::string out;
    for (std::size_t i = 0; i < lines.size(); ++i) {
        if (i > 0) out += separator;
        out += lines[i];
    }
    return out;
}

std::string on_off(bool value, const char* on, const char* off) { return value ? on : off; }

std::string eol_name(const std::string& eol) { return eol == kCRLF ? "CR LF" : "LF"; }

std::string menu_text(const Settings& s) {
    const std::string bar = "══════════════════════════════════════════════════════════════\n";
    return "\n" + bar + "  Quoted-Printable: кодирование и декодирование        v" + kVersion + "\n" +
           "  Лабораторная работа № 5\n" + bar + "  Кодировка: " + charset_name(s.charset) +
           " · длина строки: " + std::to_string(s.encode.max_line_length) +
           " · конец строки: " + eol_name(s.encode.eol) +
           "\n  Пошаговый разбор: " + on_off(s.explain, "включён", "выключен") +
           " · двоичный режим: " + on_off(s.encode.binary, "включён", "выключен") +
           " · строгая проверка: " + on_off(s.strict, "включена", "выключена") +
           "\n\n"
           "  1. Закодировать текст\n"
           "  2. Декодировать текст\n"
           "  3. Закодировать файл\n"
           "  4. Декодировать файл\n"
           "  5. Пример из методички (таблицы 5.2 и 5.3)\n"
           "  6. Настройки\n"
           "  0. Выход\n\n";
}

void encode_text_action(const Settings& s) {
    const auto lines = ask_lines("Введите текст. Чтобы закончить ввод, оставьте строку пустой и нажмите Enter.");
    if (lines.empty()) {
        console::out("Текст не введён.\n");
        return;
    }
    const std::string text = join(lines, "\n");
    const std::string encoded = encode(to_charset(text, s.charset), s.encode);
    if (s.explain) {
        console::out("\nПошаговый разбор (как в таблице 5.2):\n");
        console::out(
            trace_report(trace_encode(text, s.charset, s.encode, s.rows == 0 ? 0 : s.rows + 1), false, s.rows));
    }
    console::out("\nРезультат (Quoted-Printable):\n" + encoded + "\n\n");
    console::out(encode_report(analyze_text(text, s.charset, s.encode), s.charset));
}

void decode_text_action(const Settings& s) {
    const auto lines =
        ask_lines("Вставьте текст в Quoted-Printable. Чтобы закончить ввод, оставьте строку пустой и нажмите Enter.");
    if (lines.empty()) {
        console::out("Текст не введён.\n");
        return;
    }
    const std::string qp_text = join(lines, "\n");
    const std::string data = decode(qp_text, s.strict);
    if (s.explain) {
        console::out("\nПошаговый разбор (как в таблице 5.3):\n");
        console::out(trace_report(trace_decode(qp_text, s.charset, false, s.rows == 0 ? 0 : s.rows + 1), true, s.rows));
    }
    console::out("\nРезультат (" + charset_name(s.charset) + "):\n" + from_charset(data, s.charset) + "\n\n");
    console::out(decode_report(decode_stats(qp_text)));
}

// Спрашивает, куда сохранить результат; пустая строка — путь по умолчанию.
std::string ask_output(const std::string& suggested) {
    std::string path = ask_path("Куда сохранить результат [" + suggested + "]: ");
    if (path.empty()) path = suggested;
    if (file_exists(path) && !ask_yes("Файл «" + path + "» уже существует. Перезаписать? (д/н): ")) return "";
    return path;
}

void encode_file_action(const Settings& s) {
    const std::string source = ask_path("Путь к исходному файлу: ");
    if (source.empty()) return;
    const std::string data = read_file(source);
    const std::string encoded = encode(data, s.encode);
    const std::string target = ask_output(source + ".qp");
    if (target.empty()) {
        console::out("Отменено.\n");
        return;
    }
    write_file(target, encoded);
    console::out("\nГотово: «" + target + "».\n\n");
    if (const auto text = bytes_as_text(data, s.charset)) {
        console::out(encode_report(analyze_text(*text, s.charset, s.encode), s.charset));
    } else {
        console::out("  Исходный файл не похож на текст в кодировке " + charset_name(s.charset) +
                     ": закодирован побайтно, оценка не выводится.\n");
    }
}

void decode_file_action(const Settings& s) {
    const std::string source = ask_path("Путь к файлу Quoted-Printable: ");
    if (source.empty()) return;
    const std::string qp_text = read_file(source);
    const std::string data = decode(qp_text, s.strict);
    const std::string target = ask_output(source + ".txt");
    if (target.empty()) {
        console::out("Отменено.\n");
        return;
    }
    write_file(target, data);
    console::out("\nГотово: «" + target + "».\n\n");
    console::out(decode_report(decode_stats(qp_text)));
}

void settings_action(Settings& s) {
    while (true) {
        console::out(
            "\nНастройки:\n"
            "  1. Кодировка текста: " +
            charset_name(s.charset) + "\n" + "  2. Длина строки: " + std::to_string(s.encode.max_line_length) + "\n" +
            "  3. Конец строки: " + eol_name(s.encode.eol) + "\n" +
            "  4. Двоичный режим (CR и LF кодируются): " + on_off(s.encode.binary, "включён", "выключен") + "\n" +
            "  5. Строгая проверка при декодировании: " + on_off(s.strict, "включена", "выключена") + "\n" +
            "  6. Пошаговый разбор: " + on_off(s.explain, "включён", "выключен") + "\n" +
            "  7. Сколько шагов разбора показывать: " + (s.rows == 0 ? std::string("все") : std::to_string(s.rows)) +
            "\n  0. Назад\n");
        const std::string choice = trim(ask("Выберите пункт: "));
        if (choice == "0" || choice.empty()) return;
        if (choice == "1") {
            const std::string answer = trim(ask("Кодировка: 1 — UTF-8, 2 — Windows-1251, 3 — KOI8-R, 4 — CP866: "));
            const auto charsets = all_charsets();
            if (answer.size() == 1 && answer[0] >= '1' && answer[0] <= '4') {
                s.charset = charsets[static_cast<std::size_t>(answer[0] - '1')];
            } else {
                console::out("Нужно ввести число от 1 до 4.\n");
            }
        } else if (choice == "2" || choice == "7") {
            const std::string answer =
                trim(ask(choice == "2" ? "Длина строки (от 4 до 998): " : "Сколько шагов показывать (0 — все): "));
            if (answer.empty() || answer.size() > 6 || answer.find_first_not_of("0123456789") != std::string::npos) {
                console::out("Нужно ввести целое число.\n");
                continue;
            }
            const std::size_t value = std::stoul(answer);
            if (choice == "7") {
                s.rows = value;
            } else if (value >= kMinLineLength && value <= 998) {
                s.encode.max_line_length = value;
            } else {
                console::out("Длина строки должна быть от 4 до 998.\n");
            }
        } else if (choice == "3") {
            s.encode.eol = s.encode.eol == kCRLF ? "\n" : kCRLF;
        } else if (choice == "4") {
            s.encode.binary = !s.encode.binary;
        } else if (choice == "5") {
            s.strict = !s.strict;
        } else if (choice == "6") {
            s.explain = !s.explain;
        } else {
            console::out("Нет такого пункта.\n");
        }
    }
}

}  // namespace

int run_menu() {
    console::set_title("Quoted-Printable — лабораторная работа № 5");
    Settings settings;
    try {
        while (true) {
            console::out(menu_text(settings));
            const std::string choice = trim(ask("Выберите пункт: "));
            if (choice == "0") return 0;
            try {
                if (choice == "1") {
                    encode_text_action(settings);
                } else if (choice == "2") {
                    decode_text_action(settings);
                } else if (choice == "3") {
                    encode_file_action(settings);
                } else if (choice == "4") {
                    decode_file_action(settings);
                } else if (choice == "5") {
                    console::out(demo_report(settings.rows));
                } else if (choice == "6") {
                    settings_action(settings);
                    continue;
                } else {
                    console::out("Нет такого пункта. Введите число от 0 до 6.\n");
                    continue;
                }
            } catch (const DecodeError& error) {
                console::out(std::string("\nОшибка декодирования: ") + error.what() + "\n");
            } catch (const InputClosed&) {
                throw;
            } catch (const std::exception& error) {
                console::out(std::string("\nОшибка: ") + error.what() + "\n");
            }
            ask("\nНажмите Enter, чтобы вернуться в меню...");
        }
    } catch (const InputClosed&) {
        console::out("\n");
        return 0;
    }
}

}  // namespace app
}  // namespace qp
