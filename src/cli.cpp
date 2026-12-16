#include "cli.hpp"

#include <exception>
#include <initializer_list>

#include "analysis.hpp"
#include "console.hpp"
#include "decoder.hpp"
#include "file_io.hpp"
#include "report.hpp"
#include "trace.hpp"
#include "version.hpp"

namespace qp {
namespace app {

namespace {

std::size_t parse_number(const std::string& option, const std::string& value) {
    if (value.empty() || value.find_first_not_of("0123456789") != std::string::npos || value.size() > 9) {
        throw UsageError("параметр " + option + " ожидает целое число, получено «" + value + "»");
    }
    return static_cast<std::size_t>(std::stoul(value));
}

bool is_one_of(const std::string& value, std::initializer_list<const char*> names) {
    for (const char* name : names) {
        if (value == name) return true;
    }
    return false;
}

void require_command(const CliOptions& options, const std::string& option,
                     std::initializer_list<const char*> commands) {
    if (!is_one_of(options.command, commands)) {
        throw UsageError("параметр " + option + " не используется с командой " + options.command);
    }
}

}  // namespace

CliOptions parse_arguments(const std::vector<std::string>& args) {
    CliOptions options;
    if (args.empty()) throw UsageError("не указана команда");
    const std::string& first = args[0];
    if (is_one_of(first, {"-h", "--help", "help", "/?"})) {
        options.command = "help";
        return options;
    }
    if (is_one_of(first, {"-v", "--version", "version"})) {
        options.command = "version";
        return options;
    }
    if (!is_one_of(first, {"encode", "decode", "analyze", "demo"})) {
        throw UsageError("неизвестная команда «" + first + "»");
    }
    options.command = first;

    bool only_positional = false;
    for (std::size_t i = 1; i < args.size(); ++i) {
        std::string arg = args[i];
        if (!only_positional && arg == "--") {
            only_positional = true;
            continue;
        }
        if (only_positional || arg.empty() || arg[0] != '-' || arg == "-") {
            if (options.command == "demo") throw UsageError("команда demo не принимает текст");
            if (options.text) throw UsageError("лишний аргумент «" + arg + "»; текст с пробелами возьмите в кавычки");
            options.text = arg;
            continue;
        }
        std::string value;
        bool has_value = false;
        const std::size_t equals = arg.find('=');
        if (arg.compare(0, 2, "--") == 0 && equals != std::string::npos) {
            value = arg.substr(equals + 1);
            arg = arg.substr(0, equals);
            has_value = true;
        }
        if (has_value && is_one_of(arg, {"--help", "--explain", "--binary", "--strict"})) {
            throw UsageError("параметр " + arg + " не принимает значение");
        }
        const auto take_value = [&]() -> std::string {
            if (has_value) return value;
            if (i + 1 >= args.size()) throw UsageError("после " + arg + " нужно указать значение");
            return args[++i];
        };

        if (arg == "-h" || arg == "--help") {
            options.command = "help";
            return options;
        } else if (arg == "-i" || arg == "--input") {
            require_command(options, arg, {"encode", "decode", "analyze"});
            options.input = take_value();
        } else if (arg == "-o" || arg == "--output") {
            require_command(options, arg, {"encode", "decode"});
            options.output = take_value();
        } else if (arg == "-c" || arg == "--charset") {
            const std::string name = take_value();
            const auto charset = parse_charset(name);
            if (!charset) throw UsageError("неизвестная кодировка «" + name + "» (есть: utf-8, cp1251, koi8-r, cp866)");
            options.charset = *charset;
        } else if (arg == "-e" || arg == "--explain") {
            require_command(options, arg, {"encode", "decode"});
            options.explain = true;
        } else if (arg == "--rows") {
            options.rows = parse_number(arg, take_value());
        } else if (arg == "-l" || arg == "--line-length") {
            require_command(options, arg, {"encode", "analyze"});
            const std::size_t length = parse_number(arg, take_value());
            if (length < kMinLineLength || length > 998) throw UsageError("длина строки должна быть от 4 до 998");
            options.encode.max_line_length = length;
        } else if (arg == "--eol") {
            require_command(options, arg, {"encode", "analyze"});
            const std::string eol = take_value();
            if (eol == "crlf") {
                options.encode.eol = kCRLF;
            } else if (eol == "lf") {
                options.encode.eol = "\n";
            } else {
                throw UsageError("--eol принимает значения crlf или lf");
            }
        } else if (arg == "--binary") {
            require_command(options, arg, {"encode", "analyze"});
            options.encode.binary = true;
        } else if (arg == "--strict") {
            require_command(options, arg, {"decode"});
            options.strict = true;
        } else {
            throw UsageError("неизвестный параметр «" + arg + "»");
        }
    }
    if (options.text && !options.input.empty()) {
        throw UsageError("укажите либо текст, либо файл (-i), но не оба сразу");
    }
    return options;
}

std::string version_text() { return std::string("qp ") + kVersion + " — Quoted-Printable (лабораторная работа № 5)"; }

std::string help_text() {
    return "Quoted-Printable — кодирование и декодирование (лабораторная работа № 5)\n"
           "\n"
           "Использование:\n"
           "  qp                              интерактивное меню\n"
           "  qp encode  [ТЕКСТ] [параметры]  закодировать текст в Quoted-Printable\n"
           "  qp decode  [ТЕКСТ] [параметры]  декодировать Quoted-Printable\n"
           "  qp analyze [ТЕКСТ] [параметры]  что выгоднее: Quoted-Printable или Base64\n"
           "  qp demo                         пример из методички (таблицы 5.2 и 5.3)\n"
           "\n"
           "Если ТЕКСТ не указан, данные читаются из файла (-i) или со стандартного ввода.\n"
           "\n"
           "Параметры:\n"
           "  -i, --input ФАЙЛ       прочитать данные из файла\n"
           "  -o, --output ФАЙЛ      записать результат в файл\n"
           "  -c, --charset ИМЯ      кодировка текста: utf-8 (по умолчанию), cp1251, koi8-r, cp866\n"
           "  -e, --explain          пошаговый разбор, как в таблицах 5.2 и 5.3\n"
           "      --rows N           сколько шагов разбора показывать (по умолчанию 500, 0 — все)\n"
           "  -l, --line-length N    максимальная длина строки (по умолчанию 76)\n"
           "      --eol crlf|lf      конец строки в результате (по умолчанию crlf, как в RFC)\n"
           "      --binary           двоичный режим: CR и LF кодируются как =0D и =0A\n"
           "      --strict           decode: считать ошибкой некорректные последовательности\n"
           "  -h, --help             эта справка\n"
           "  -v, --version          версия программы\n"
           "\n"
           "Примеры:\n"
           "  qp encode \"name = Сергей \"\n"
           "  qp decode \"name =3D =D0=A1=D0=B5=D1=80=D0=B3=D0=B5=D0=B9=20\"\n"
           "  qp encode -e \"name = Сергей \"\n"
           "  qp encode -i письмо.txt -o письмо.qp\n"
           "  qp decode -i письмо.qp -o письмо.txt\n"
           "  qp encode -c cp1251 \"Привет\"\n";
}

namespace {

struct Input {
    std::string bytes;                // данные для кодирования или декодирования
    std::optional<std::string> text;  // тот же текст в UTF-8, если он известен
};

// Ввод с клавиатуры до Ctrl+Z (Windows) или Ctrl+D (Linux, macOS).
std::string read_typed_lines(const std::string& prompt) {
    console::err(prompt + "\n");
    std::string all;
    std::string line;
    while (console::read_line(line)) all += line + "\n";
    return all;
}

Input read_input(const CliOptions& options, bool decoding) {
    Input input;
    if (options.text) {
        input.text = *options.text;
        input.bytes = decoding ? *options.text : to_charset(*options.text, options.charset);
    } else if (!options.input.empty()) {
        input.bytes = read_file(options.input);
    } else if (console::stdin_is_terminal()) {
        const std::string typed = read_typed_lines(
            decoding ? "Вставьте текст в Quoted-Printable. Конец ввода: Ctrl+Z и Enter (Windows) или Ctrl+D."
                     : "Введите текст. Конец ввода: Ctrl+Z и Enter (Windows) или Ctrl+D.");
        input.text = typed;
        input.bytes = decoding ? typed : to_charset(typed, options.charset);
    } else {
        input.bytes = console::read_all_stdin();
    }
    return input;
}

std::string text_for_trace(const Input& input, Charset charset) {
    if (input.text) return *input.text;
    const auto text = bytes_as_text(input.bytes, charset);
    if (!text) {
        throw std::runtime_error("данные не соответствуют кодировке " + charset_name(charset) +
                                 "; укажите другую кодировку параметром -c");
    }
    return *text;
}

void print_result(const std::string& text) {
    const bool newline = console::stdout_is_terminal() && (text.empty() || text.back() != '\n');
    console::out(newline ? text + "\n" : text);
}

std::size_t trace_limit(const CliOptions& options) {
    return options.rows == 0 ? 0 : options.rows + 1;  // на один шаг больше — чтобы знать, что есть ещё
}

int command_encode(const CliOptions& options) {
    const Input input = read_input(options, false);
    const std::string result = encode(input.bytes, options.encode);
    if (options.explain) {
        const auto rows =
            trace_encode(text_for_trace(input, options.charset), options.charset, options.encode, trace_limit(options));
        console::out(trace_report(rows, false, options.rows) + "Результат:\n");
    }
    if (!options.output.empty()) {
        write_file(options.output, result);
        console::err("Результат записан в файл «" + options.output + "» (длина: " + std::to_string(result.size()) +
                     ")\n");
    } else {
        print_result(result);
    }
    return 0;
}

int command_decode(const CliOptions& options) {
    const Input input = read_input(options, true);
    const std::string data = decode(input.bytes, options.strict);
    if (options.explain) {
        const auto rows = trace_decode(input.bytes, options.charset, false, trace_limit(options));
        console::out(trace_report(rows, true, options.rows) + "Результат:\n");
    }
    if (!options.output.empty()) {
        write_file(options.output, data);
        console::err("Результат записан в файл «" + options.output + "» (байт: " + std::to_string(data.size()) + ")\n");
    } else {
        print_result(from_charset(data, options.charset));
    }
    return 0;
}

int command_analyze(const CliOptions& options) {
    const Input input = read_input(options, false);
    const std::string text = text_for_trace(input, options.charset);
    console::out(encode_report(analyze_text(text, options.charset, options.encode), options.charset));
    return 0;
}

}  // namespace

int run_cli(const std::vector<std::string>& args) {
    try {
        const CliOptions options = parse_arguments(args);
        if (options.command == "help") {
            console::out(help_text());
            return 0;
        }
        if (options.command == "version") {
            console::out(version_text() + "\n");
            return 0;
        }
        if (options.command == "encode") return command_encode(options);
        if (options.command == "decode") return command_decode(options);
        if (options.command == "analyze") return command_analyze(options);
        console::out(demo_report(options.rows));
        return 0;
    } catch (const UsageError& error) {
        console::err(std::string("Ошибка: ") + error.what() + "\nСправка: qp --help\n");
        return 2;
    } catch (const DecodeError& error) {
        console::err(std::string("Ошибка декодирования: ") + error.what() + "\n");
        return 1;
    } catch (const std::exception& error) {
        console::err(std::string("Ошибка: ") + error.what() + "\n");
        return 1;
    }
}

}  // namespace app
}  // namespace qp
