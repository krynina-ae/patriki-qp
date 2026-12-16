// Тесты декодирования: пример из методички, мягкие переносы, ошибки.

#include <string>

#include "charset.hpp"
#include "decoder.hpp"
#include "rules.hpp"
#include "test_framework.hpp"

using qp::decode;

namespace {

const std::string kText = "name = Сергей ";
const std::string kEncoded = "name =3D =D0=A1=D0=B5=D1=80=D0=B3=D0=B5=D0=B9=20";

}  // namespace

TEST(decode_method_example, "Декодирование: пример из методички (табл. 5.3)") { CHECK_EQ(decode(kEncoded), kText); }

TEST(decode_method_example_with_crlf, "Декодирование: пример из методички с концом строки CR LF") {
    CHECK_EQ(decode(kEncoded + "\r\n"), kText + "\r\n");
}

TEST(decode_every_byte, "Декодирование: каждая последовательность =00..=FF даёт свой байт") {
    for (int byte = 0; byte < 256; ++byte) {
        CHECK_EQ(decode(qp::escape_byte(static_cast<unsigned char>(byte))), std::string(1, static_cast<char>(byte)));
    }
}

TEST(decode_lowercase_hex, "Декодирование: строчные шестнадцатеричные цифры тоже понимаются") {
    CHECK_EQ(decode("=d0=a1"), std::string("С"));
}

TEST(decode_literal_text, "Декодирование: обычный текст копируется как есть") {
    CHECK_EQ(decode("Hello, World!"), std::string("Hello, World!"));
}

TEST(decode_soft_break_crlf, "Мягкий перенос «=» + CR LF удаляется") {
    CHECK_EQ(decode("abc=\r\ndef"), std::string("abcdef"));
}

TEST(decode_soft_break_lf, "Мягкий перенос «=» + LF удаляется") {
    CHECK_EQ(decode("abc=\ndef"), std::string("abcdef"));
}

TEST(decode_soft_break_with_spaces, "Мягкий перенос с пробелами после «=» (добавлены при передаче)") {
    CHECK_EQ(decode("abc= \t\r\ndef"), std::string("abcdef"));
}

TEST(decode_soft_break_at_end, "Мягкий перенос в самом конце текста") { CHECK_EQ(decode("abc="), std::string("abc")); }

TEST(decode_escape_across_soft_break, "Байты одного символа по разные стороны мягкого переноса") {
    CHECK_EQ(decode("=D0=\r\n=AF"), std::string("Я"));
}

TEST(decode_hard_line_breaks, "Настоящие концы строк сохраняются") {
    CHECK_EQ(decode("a\r\nb\nc"), std::string("a\r\nb\nc"));
}

TEST(decode_trailing_whitespace, "Пробелы в конце строки удаляются (RFC 2045)") {
    CHECK_EQ(decode("abc  \r\ndef\t"), std::string("abc\r\ndef"));
}

TEST(decode_encoded_trailing_space, "Закодированный пробел =20 в конце строки сохраняется") {
    CHECK_EQ(decode("abc=20\r\n"), std::string("abc \r\n"));
}

TEST(decode_non_strict_invalid, "Нестрогий режим: некорректные последовательности остаются как есть") {
    CHECK_EQ(decode("100%=G1"), std::string("100%=G1"));
    CHECK_EQ(decode("a=4"), std::string("a=4"));
    CHECK_EQ(decode("a = b"), std::string("a = b"));
}

TEST(decode_strict_invalid_escape, "Строгий режим: «=G1» — ошибка с номером строки и позиции") {
    try {
        decode("ab=G1", true);
        CHECK(false);
    } catch (const qp::DecodeError& error) {
        CHECK_EQ(error.line(), std::size_t{1});
        CHECK_EQ(error.column(), std::size_t{3});
    }
}

TEST(decode_strict_line_number, "Строгий режим: ошибка в третьей строке") {
    try {
        decode("ok\r\nok\r\nbad=4", true);
        CHECK(false);
    } catch (const qp::DecodeError& error) {
        CHECK_EQ(error.line(), std::size_t{3});
        CHECK_EQ(error.column(), std::size_t{4});
    }
}

TEST(decode_strict_non_ascii, "Строгий режим: русские буквы в закодированном тексте — ошибка") {
    CHECK_THROWS_AS(decode("Привет", true), qp::DecodeError);
}

TEST(decode_non_strict_keeps_utf8, "Нестрогий режим: русские буквы сохраняются") {
    CHECK_EQ(decode("Привет =3D мир"), std::string("Привет = мир"));
}

TEST(decode_raw_bytes, "Байты вне ASCII во входных данных сохраняются") {
    CHECK_EQ(decode("\xFF=41"), std::string("\xFF"
                                            "A"));
}

TEST(decode_charsets, "Декодирование «Сергей» из Windows-1251, KOI8-R и CP866") {
    CHECK_EQ(qp::from_charset(decode("=D1=E5=F0=E3=E5=E9"), qp::Charset::Cp1251), std::string("Сергей"));
    CHECK_EQ(qp::from_charset(decode("=F3=C5=D2=C7=C5=CA"), qp::Charset::Koi8r), std::string("Сергей"));
    CHECK_EQ(qp::from_charset(decode("=91=A5=E0=A3=A5=A9"), qp::Charset::Cp866), std::string("Сергей"));
}

TEST(decode_empty, "Декодирование пустой строки") { CHECK_EQ(decode(""), std::string("")); }

TEST(decode_events_kinds, "Шаги декодирования: символ, «=XX», мягкий перенос, конец строки") {
    const auto events = qp::decode_events("a=3D=\r\nb\r\n");
    CHECK_EQ(events.size(), std::size_t{5});
    CHECK(events[0].kind == qp::EventKind::Literal);
    CHECK(events[1].kind == qp::EventKind::Escape);
    CHECK(events[2].kind == qp::EventKind::SoftBreak);
    CHECK(events[3].kind == qp::EventKind::Literal);
    CHECK(events[4].kind == qp::EventKind::LineBreak);
}
