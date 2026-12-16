// Тесты кодирования: пример из методички и правила 1–5.

#include <string>
#include <vector>

#include "charset.hpp"
#include "encoder.hpp"
#include "test_framework.hpp"

using qp::encode;
using qp::EncodeOptions;

namespace {

const std::string kText = "name = Сергей ";
const std::string kEncoded = "name =3D =D0=A1=D0=B5=D1=80=D0=B3=D0=B5=D0=B9=20";

EncodeOptions binary_mode() {
    EncodeOptions options;
    options.binary = true;
    return options;
}

EncodeOptions line_length(std::size_t length) {
    EncodeOptions options;
    options.max_line_length = length;
    return options;
}

std::vector<std::string> split(const std::string& text, const std::string& separator) {
    std::vector<std::string> parts;
    std::size_t start = 0;
    while (true) {
        const std::size_t pos = text.find(separator, start);
        if (pos == std::string::npos) {
            parts.push_back(text.substr(start));
            return parts;
        }
        parts.push_back(text.substr(start, pos - start));
        start = pos + separator.size();
    }
}

// Строка результата состоит из допустимых символов и «=XX», в конце может стоять «=».
bool is_valid_line(const std::string& line) {
    for (std::size_t i = 0; i < line.size(); ++i) {
        const auto c = static_cast<unsigned char>(line[i]);
        if (c == '=') {
            if (i + 1 == line.size()) return true;  // мягкий перенос
            if (i + 2 >= line.size()) return false;
            const std::string hex = line.substr(i + 1, 2);
            if (hex.find_first_not_of("0123456789ABCDEF") != std::string::npos) return false;
            i += 2;
        } else if (!(qp::is_safe(c) || c == ' ' || c == '\t')) {
            return false;
        }
    }
    return true;
}

void check_lines(const std::string& encoded, std::size_t limit) {
    for (const std::string& line : split(encoded, "\r\n")) {
        CHECK(line.size() <= limit);
        CHECK(is_valid_line(line));
    }
}

}  // namespace

// ---------------------------------------------------------------- методичка

TEST(encode_method_example, "Кодирование: пример из методички «name = Сергей » (табл. 5.2)") {
    CHECK_EQ(encode(kText), kEncoded);
}

TEST(encode_method_example_with_crlf, "Кодирование: пример из методички с концом строки CR LF") {
    CHECK_EQ(encode(kText + "\r\n"), kEncoded + "\r\n");
}

// ---------------------------------------------------------------- правило 1

TEST(rule1_escape_format, "Правило 1: байт записывается как «=» и две цифры в верхнем регистре") {
    CHECK_EQ(qp::escape_byte(0xD0), std::string("=D0"));
    CHECK_EQ(qp::escape_byte(0x0A), std::string("=0A"));
    CHECK_EQ(qp::escape_byte(0x00), std::string("=00"));
    CHECK_EQ(qp::escape_byte(0xFF), std::string("=FF"));
}

TEST(rule1_equals_sign, "Правило 1: знак «=» всегда кодируется как =3D") {
    CHECK_EQ(encode("="), std::string("=3D"));
    CHECK_EQ(encode("a=b"), std::string("a=3Db"));
}

TEST(rule1_other_bytes, "Правило 1: все байты, кроме разрешённых, кодируются") {
    for (int byte = 0; byte < 256; ++byte) {
        const auto b = static_cast<unsigned char>(byte);
        if (qp::is_safe(b) || b == ' ' || b == '\t') continue;
        CHECK_EQ(encode(std::string(1, static_cast<char>(b)), binary_mode()), qp::escape_byte(b));
    }
}

TEST(rule1_cyrillic, "Правило 1: русская буква в UTF-8 — два закодированных байта") {
    CHECK_EQ(encode("Я"), std::string("=D0=AF"));
}

// ---------------------------------------------------------------- правило 2

TEST(rule2_safe_characters, "Правило 2: символы 33..60 и 62..126 не кодируются") {
    std::string safe;
    for (int c = 33; c <= 126; ++c) {
        if (c != 61) safe += static_cast<char>(c);
    }
    CHECK_EQ(encode(safe, line_length(200)), safe);
}

TEST(rule2_boundaries, "Правило 2: границы диапазонов (31, 33, 60, 61, 62, 126, 127)") {
    CHECK_EQ(encode("\x1F", binary_mode()), std::string("=1F"));
    CHECK_EQ(encode("!"), std::string("!"));
    CHECK_EQ(encode("<"), std::string("<"));
    CHECK_EQ(encode("="), std::string("=3D"));
    CHECK_EQ(encode(">"), std::string(">"));
    CHECK_EQ(encode("~"), std::string("~"));
    CHECK_EQ(encode("\x7F"), std::string("=7F"));
}

// ---------------------------------------------------------------- правило 3

TEST(rule3_inside_line, "Правило 3: пробел и TAB внутри строки не кодируются") {
    CHECK_EQ(encode("a b\tc"), std::string("a b\tc"));
}

TEST(rule3_end_of_line, "Правило 3: пробел и TAB в конце строки кодируются") {
    CHECK_EQ(encode("a "), std::string("a=20"));
    CHECK_EQ(encode("a\t"), std::string("a=09"));
    CHECK_EQ(encode("a \r\nb\t\nc"), std::string("a=20\r\nb=09\r\nc"));
}

TEST(rule3_several_spaces, "Правило 3: из нескольких пробелов в конце кодируется последний") {
    CHECK_EQ(encode("a   "), std::string("a  =20"));
    CHECK_EQ(encode("  "), std::string(" =20"));
}

TEST(rule3_space_before_soft_break, "Правило 3: пробел перед мягким переносом допустим") {
    const auto lines = split(encode(std::string(74, 'a') + " bc"), "\r\n");
    CHECK_EQ(lines.size(), std::size_t{2});
    CHECK_EQ(lines[0], std::string(74, 'a') + " =");
    CHECK_EQ(lines[1], std::string("bc"));
}

// ---------------------------------------------------------------- правило 4

TEST(rule4_crlf_kept, "Правило 4: CR LF переносится как есть") { CHECK_EQ(encode("a\r\nb"), std::string("a\r\nb")); }

TEST(rule4_lf_to_crlf, "Правило 4: LF заменяется на CR LF") {
    CHECK_EQ(encode("a\nb"), std::string("a\r\nb"));
    CHECK_EQ(encode("a\n"), std::string("a\r\n"));
    CHECK_EQ(encode("\n\n"), std::string("\r\n\r\n"));
}

TEST(rule4_custom_eol, "Правило 4: конец строки LF по выбору пользователя") {
    EncodeOptions options;
    options.eol = "\n";
    CHECK_EQ(encode("a\r\nb\nc", options), std::string("a\nb\nc"));
}

TEST(rule4_lone_cr, "Правило 4: одиночный CR — не конец строки, кодируется как =0D") {
    CHECK_EQ(encode("a\rb"), std::string("a=0Db"));
    CHECK_EQ(encode("a\r"), std::string("a=0D"));
}

TEST(rule4_binary_mode, "Двоичный режим: CR и LF кодируются как =0D =0A") {
    CHECK_EQ(encode("a\r\nb", binary_mode()), std::string("a=0D=0Ab"));
}

TEST(rule4_split_lines, "Деление на строки: CR LF, LF и последняя строка") {
    const auto lines = qp::split_lines("a\r\nb\nc");
    CHECK_EQ(lines.size(), std::size_t{3});
    CHECK_EQ(lines[0].content, std::string("a"));
    CHECK_EQ(lines[0].line_break, std::string("\r\n"));
    CHECK_EQ(lines[1].content, std::string("b"));
    CHECK_EQ(lines[1].line_break, std::string("\n"));
    CHECK_EQ(lines[2].content, std::string("c"));
    CHECK_EQ(lines[2].line_break, std::string(""));
}

// ---------------------------------------------------------------- правило 5

TEST(rule5_76_not_wrapped, "Правило 5: строка из 76 символов не переносится") {
    CHECK_EQ(encode(std::string(76, 'a')), std::string(76, 'a'));
}

TEST(rule5_77_wrapped, "Правило 5: строка из 77 символов получает мягкий перенос") {
    CHECK_EQ(encode(std::string(77, 'a')), std::string(75, 'a') + "=\r\n" + "aa");
}

TEST(rule5_long_line, "Правило 5: длинная строка делится на части по 75 символов и «=»") {
    const auto lines = split(encode(std::string(200, 'a')), "\r\n");
    CHECK_EQ(lines.size(), std::size_t{3});
    CHECK_EQ(lines[0], std::string(75, 'a') + "=");
    CHECK_EQ(lines[1], std::string(75, 'a') + "=");
    CHECK_EQ(lines[2], std::string(50, 'a'));
}

TEST(rule5_methodichka_73, "Правило 5: перенос после 73 символов, как в методичке (длина строки 74)") {
    CHECK_EQ(encode(std::string(100, 'a'), line_length(74)), std::string(73, 'a') + "=\r\n" + std::string(27, 'a'));
}

TEST(rule5_escape_not_split, "Правило 5: последовательность «=XX» не разрывается переносом") {
    CHECK_EQ(encode(std::string(74, 'a') + "Я"), std::string(74, 'a') + "=\r\n=D0=AF");
}

TEST(rule5_long_cyrillic, "Правило 5: длинный русский текст — все строки не длиннее 76") {
    std::string text;
    for (int i = 0; i < 10; ++i) text += "Съешь же ещё этих мягких французских булок, да выпей чаю. ";
    const std::string encoded = encode(text);
    check_lines(encoded, 76);
    CHECK(split(encoded, "=\r\n").size() > 5);
}

TEST(rule5_custom_length, "Правило 5: своя длина строки (20)") {
    std::string text;
    for (int i = 0; i < 5; ++i) text += "Привет, мир! ";
    check_lines(encode(text, line_length(20)), 20);
}

TEST(rule5_too_small_length, "Правило 5: длина строки меньше 4 — ошибка") {
    CHECK_THROWS_AS(encode("abc", line_length(3)), std::invalid_argument);
}

TEST(rule5_only_long_lines_wrapped, "Правило 5: переносятся только длинные строки") {
    const auto lines = split(encode("short\r\n" + std::string(100, 'x') + "\r\nend"), "\r\n");
    CHECK_EQ(lines.size(), std::size_t{4});
    CHECK_EQ(lines[0], std::string("short"));
    CHECK_EQ(lines[1], std::string(75, 'x') + "=");
    CHECK_EQ(lines[2], std::string(25, 'x'));
    CHECK_EQ(lines[3], std::string("end"));
}

TEST(rule5_wrap_keeps_tokens, "Правило 5: при переносе не теряется ни один байт") {
    std::string line;
    for (int i = 0; i < 30; ++i) line += "Ёлка ";
    const auto tokens = qp::tokenize_line(line);
    std::size_t count = 0;
    for (const auto& row : qp::wrap_tokens(tokens)) count += row.size();
    CHECK_EQ(count, tokens.size());
}

// ---------------------------------------------------------------- прочее

TEST(encode_empty, "Кодирование пустой строки") { CHECK_EQ(encode(""), std::string("")); }

TEST(encode_charsets, "Кодирование «Сергей» в Windows-1251, KOI8-R и CP866") {
    CHECK_EQ(encode(qp::to_charset("Сергей", qp::Charset::Cp1251)), std::string("=D1=E5=F0=E3=E5=E9"));
    CHECK_EQ(encode(qp::to_charset("Сергей", qp::Charset::Koi8r)), std::string("=F3=C5=D2=C7=C5=CA"));
    CHECK_EQ(encode(qp::to_charset("Сергей", qp::Charset::Cp866)), std::string("=91=A5=E0=A3=A5=A9"));
}

TEST(encode_result_is_ascii, "Результат кодирования состоит только из символов ASCII") {
    std::string all;
    for (int i = 0; i < 3 * 256; ++i) all += static_cast<char>(i % 256);
    for (char c : encode(all, binary_mode())) {
        const auto b = static_cast<unsigned char>(c);
        CHECK(b < 128);
    }
}
