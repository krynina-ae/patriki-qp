// Тесты кодировок и UTF-8.

#include <string>

#include "charset.hpp"
#include "test_framework.hpp"

using qp::Charset;

TEST(charset_parse_names, "Кодировки: распознавание названий") {
    CHECK(qp::parse_charset("utf-8") == Charset::Utf8);
    CHECK(qp::parse_charset("UTF8") == Charset::Utf8);
    CHECK(qp::parse_charset("cp1251") == Charset::Cp1251);
    CHECK(qp::parse_charset("Windows-1251") == Charset::Cp1251);
    CHECK(qp::parse_charset("koi8-r") == Charset::Koi8r);
    CHECK(qp::parse_charset("cp866") == Charset::Cp866);
    CHECK(qp::parse_charset("ibm866") == Charset::Cp866);
    CHECK(!qp::parse_charset("latin-9"));
}

TEST(charset_known_bytes, "Кодировки: буква «Ё» в Windows-1251, KOI8-R и CP866") {
    CHECK_EQ(qp::to_charset("Ё", Charset::Cp1251), std::string("\xA8"));
    CHECK_EQ(qp::to_charset("Ё", Charset::Koi8r), std::string("\xB3"));
    CHECK_EQ(qp::to_charset("Ё", Charset::Cp866), std::string("\xF0"));
}

TEST(charset_roundtrip_alphabet, "Кодировки: весь русский алфавит переводится туда и обратно") {
    const std::string alphabet = "АБВГДЕЁЖЗИЙКЛМНОПРСТУФХЦЧШЩЪЫЬЭЮЯабвгдеёжзийклмнопрстуфхцчшщъыьэюя";
    for (Charset charset : qp::all_charsets()) {
        const std::string bytes = qp::to_charset(alphabet, charset);
        if (charset != Charset::Utf8) CHECK_EQ(bytes.size(), std::size_t{66});
        CHECK_EQ(qp::from_charset(bytes, charset), alphabet);
    }
}

TEST(charset_ascii_unchanged, "Кодировки: символы ASCII не меняются") {
    const std::string ascii = "Hello, World! 0123456789 =<>~";
    for (Charset charset : qp::all_charsets()) CHECK_EQ(qp::to_charset(ascii, charset), ascii);
}

TEST(charset_unrepresentable, "Кодировки: символ, которого нет в кодировке, — ошибка") {
    CHECK_THROWS_AS(qp::to_charset("€", Charset::Koi8r), qp::CharsetError);
    CHECK_THROWS_AS(qp::to_charset("😀", Charset::Cp1251), qp::CharsetError);
    CHECK_EQ(qp::to_charset("€", Charset::Cp1251), std::string("\x88"));
}

TEST(charset_undefined_byte, "Кодировки: неопределённый байт 0x98 в Windows-1251 заменяется на «�»") {
    CHECK_EQ(qp::from_charset("\x98", Charset::Cp1251), std::string("\xEF\xBF\xBD"));
}

TEST(utf8_split, "UTF-8: деление строки на символы") {
    const auto chars = qp::split_utf8("aЯ€😀");
    CHECK_EQ(chars.size(), std::size_t{4});
    CHECK(chars[0].code_point == U'a');
    CHECK(chars[1].code_point == U'Я');
    CHECK(chars[2].code_point == U'€');
    CHECK(chars[3].code_point == U'\U0001F600');
    CHECK_EQ(chars[3].bytes.size(), std::size_t{4});
}

TEST(utf8_invalid, "UTF-8: некорректные байты заменяются на «�»") {
    const auto chars = qp::split_utf8("a\xFF\xD0");
    CHECK_EQ(chars.size(), std::size_t{3});
    CHECK(!chars[1].valid);
    CHECK(!chars[2].valid);
    CHECK_EQ(qp::from_charset("a\xFF", Charset::Utf8), std::string("a\xEF\xBF\xBD"));
    CHECK_EQ(qp::split_utf8("\xC0\xAF").size(), std::size_t{2});  // «длинная» форма запрещена
}

TEST(utf8_length_and_code_points, "UTF-8: длина строки в символах и запись U+XXXX") {
    CHECK_EQ(qp::utf8_length("Сергей"), std::size_t{6});
    CHECK_EQ(qp::utf8_length(""), std::size_t{0});
    CHECK_EQ(qp::format_code_point(U'Я'), std::string("U+042F"));
    CHECK_EQ(qp::format_code_point(U'\U0001F600'), std::string("U+1F600"));
    CHECK_EQ(qp::code_point_to_utf8(U'Я'), std::string("Я"));
}

TEST(char_decoder_utf8, "Постепенное декодирование: символ появляется после всех своих байтов") {
    qp::CharDecoder decoder(Charset::Utf8);
    CHECK_EQ(decoder.feed(0xD0), std::string(""));
    CHECK_EQ(decoder.feed(0xA1), std::string("С"));
    CHECK_EQ(decoder.feed('a'), std::string("a"));
    CHECK_EQ(decoder.feed(0xD0), std::string(""));
    CHECK_EQ(decoder.finish(), std::string("\xEF\xBF\xBD"));
}

TEST(char_decoder_single_byte, "Постепенное декодирование в однобайтовой кодировке") {
    qp::CharDecoder decoder(Charset::Cp1251);
    CHECK_EQ(decoder.feed(0xD1), std::string("С"));
    CHECK_EQ(decoder.finish(), std::string(""));
}
