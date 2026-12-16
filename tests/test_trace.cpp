// Тесты пошагового разбора: таблицы 5.2 и 5.3 из методички.

#include <string>
#include <vector>

#include "decoder.hpp"
#include "test_framework.hpp"
#include "trace.hpp"

namespace {

struct Expected {
    const char* symbol;
    const char* bits;
    const char* result;
};

// Таблица 5.2: символ, код символа (bin), результат.
const std::vector<Expected> kTable52 = {
    {"n", "01101110", "n"},           {"a", "01100001", "a"},           {"m", "01101101", "m"},
    {"e", "01100101", "e"},           {"пробел", "00100000", "пробел"}, {"=", "00111101", "=3D"},
    {"пробел", "00100000", "пробел"}, {"С", "11010000", "=D0"},         {"", "10100001", "=A1"},
    {"е", "11010000", "=D0"},         {"", "10110101", "=B5"},          {"р", "11010001", "=D1"},
    {"", "10000000", "=80"},          {"г", "11010000", "=D0"},         {"", "10110011", "=B3"},
    {"е", "11010000", "=D0"},         {"", "10110101", "=B5"},          {"й", "11010000", "=D0"},
    {"", "10111001", "=B9"},          {"пробел", "00100000", "=20"},    {"CR", "00001101", "CR"},
    {"LF", "00001010", "LF"},
};

// Таблица 5.3: символ или группа символов, код символа (bin), результат.
const std::vector<Expected> kTable53 = {
    {"n", "01101110", "n"},           {"a", "01100001", "a"},           {"m", "01101101", "m"},
    {"e", "01100101", "e"},           {"пробел", "00100000", "пробел"}, {"=3D", "00111101", "="},
    {"пробел", "00100000", "пробел"}, {"=D0", "11010000", ""},          {"=A1", "10100001", "С"},
    {"=D0", "11010000", ""},          {"=B5", "10110101", "е"},         {"=D1", "11010001", ""},
    {"=80", "10000000", "р"},         {"=D0", "11010000", ""},          {"=B3", "10110011", "г"},
    {"=D0", "11010000", ""},          {"=B5", "10110101", "е"},         {"=D0", "11010000", ""},
    {"=B9", "10111001", "й"},         {"=20", "00100000", "пробел"},    {"CR", "00001101", "CR"},
    {"LF", "00001010", "LF"},
};

void check_table(const std::vector<qp::TraceRow>& rows, const std::vector<Expected>& expected) {
    CHECK_EQ(rows.size(), expected.size());
    for (std::size_t i = 0; i < rows.size(); ++i) {
        CHECK_EQ(rows[i].symbol, std::string(expected[i].symbol));
        CHECK_EQ(rows[i].bits, std::string(expected[i].bits));
        CHECK_EQ(rows[i].result, std::string(expected[i].result));
    }
}

std::string joined(const std::vector<qp::TraceRow>& rows) {
    std::string out;
    for (const auto& row : rows) out += row.produced;
    return out;
}

std::vector<std::string> kinds(const std::vector<qp::TraceRow>& rows) {
    std::vector<std::string> names;
    for (const auto& row : rows) names.push_back(qp::step_name(row.kind));
    return names;
}

const std::string kText = "name = Сергей \r\n";

}  // namespace

TEST(trace_table_5_2, "Разбор кодирования совпадает с таблицей 5.2") { check_table(qp::trace_encode(kText), kTable52); }

TEST(trace_table_5_3, "Разбор декодирования совпадает с таблицей 5.3") {
    check_table(qp::trace_decode(qp::encode(kText)), kTable53);
}

TEST(trace_encode_matches_encode, "Разбор кодирования даёт тот же результат, что encode()") {
    const std::vector<std::string> texts = {kText, std::string(100, 'a') + " \r\nЁж\tи =\n", "", "  \t", "Я\r"};
    for (const auto& text : texts) {
        for (std::size_t length : {4u, 10u, 76u}) {
            for (bool binary : {false, true}) {
                qp::EncodeOptions options;
                options.max_line_length = length;
                options.binary = binary;
                CHECK_EQ(joined(qp::trace_encode(text, qp::Charset::Utf8, options)), qp::encode(text, options));
            }
        }
    }
    qp::EncodeOptions lf;
    lf.eol = "\n";
    CHECK_EQ(joined(qp::trace_encode("a\r\nb\nc", qp::Charset::Cp1251, lf)), qp::encode("a\r\nb\nc", lf));
}

TEST(trace_decode_matches_decode, "Разбор декодирования даёт тот же результат, что decode()") {
    const std::vector<std::string> inputs = {qp::encode(kText), "ab=\r\ncd", "x=G1=4 \t\r\n=", "Привет=D0", ""};
    for (const auto& input : inputs) CHECK_EQ(joined(qp::trace_decode(input)), qp::decode(input));
}

TEST(trace_soft_break, "Разбор: мягкий перенос показан отдельной строкой") {
    const auto rows = qp::trace_encode(std::string(100, 'a'));
    std::size_t soft = 0;
    for (const auto& row : rows) {
        if (row.kind == qp::StepKind::SoftBreak) ++soft;
    }
    CHECK_EQ(soft, std::size_t{1});
    CHECK_EQ(rows.size(), std::size_t{101});
}

TEST(trace_space_at_end, "Разбор: пробел в конце строки кодируется как =20") {
    const auto rows = qp::trace_encode("a ");
    CHECK_EQ(rows.size(), std::size_t{2});
    CHECK(rows[1].kind == qp::StepKind::SpaceEnd);
    CHECK_EQ(rows[1].result, std::string("=20"));
}

TEST(trace_line_break_replaced, "Разбор: LF заменяется на CR LF") {
    const auto rows = qp::trace_encode("a\nb");
    CHECK_EQ(rows[1].symbol, std::string("LF"));
    CHECK_EQ(rows[1].result, std::string("CR LF"));
}

TEST(trace_decode_kinds, "Разбор декодирования: виды шагов") {
    CHECK_EQ(kinds(qp::trace_decode("ab=\r\ncd")),
             (std::vector<std::string>{"literal", "literal", "soft", "literal", "literal"}));
    CHECK_EQ(kinds(qp::trace_decode("a=G")), (std::vector<std::string>{"literal", "invalid", "literal"}));
    CHECK_EQ(kinds(qp::trace_decode("=D0")), (std::vector<std::string>{"escape", "tail"}));
    CHECK_EQ(kinds(qp::trace_decode("a  ")), (std::vector<std::string>{"literal", "trailing_ws"}));
}

TEST(trace_strict, "Разбор в строгом режиме сообщает об ошибке") {
    CHECK_THROWS_AS(qp::trace_decode("=G1", qp::Charset::Utf8, true), qp::DecodeError);
}

TEST(trace_row_limit, "Разбор: ограничение числа шагов") {
    CHECK_EQ(qp::trace_encode(std::string(5000, 'a'), qp::Charset::Utf8, qp::EncodeOptions(), 100).size(),
             std::size_t{100});
    CHECK_EQ(qp::trace_decode(std::string(5000, 'a'), qp::Charset::Utf8, false, 100).size(), std::size_t{100});
}

TEST(trace_show_names, "Названия символов: пробел, TAB, CR, LF") {
    CHECK_EQ(qp::show_char(U' '), std::string("пробел"));
    CHECK_EQ(qp::show_char(U'\t'), std::string("TAB"));
    CHECK_EQ(qp::show_char(U'\r'), std::string("CR"));
    CHECK_EQ(qp::show_char(U'\n'), std::string("LF"));
    CHECK_EQ(qp::show_char(U'\0'), std::string("\\x00"));
    CHECK_EQ(qp::show_char(U'Я'), std::string("Я"));
    CHECK_EQ(qp::show_text("=\r\n"), std::string("= CR LF"));
    CHECK_EQ(qp::show_text("abc"), std::string("abc"));
    CHECK_EQ(qp::to_bits(0xD0), std::string("11010000"));
}

TEST(trace_other_charset, "Разбор в Windows-1251: один байт на букву") {
    const auto rows = qp::trace_encode("Сергей", qp::Charset::Cp1251);
    CHECK_EQ(rows.size(), std::size_t{6});
    CHECK_EQ(rows[0].symbol, std::string("С"));
    CHECK_EQ(rows[0].result, std::string("=D1"));
    const auto back = qp::trace_decode("=D1=E5", qp::Charset::Cp1251);
    CHECK_EQ(back[0].result, std::string("С"));
    CHECK_EQ(back[1].result, std::string("е"));
}
