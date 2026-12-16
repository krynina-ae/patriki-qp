// Обратимость: decode(encode(x)) == x на случайных данных.

#include <cstdint>
#include <random>
#include <string>

#include "charset.hpp"
#include "decoder.hpp"
#include "encoder.hpp"
#include "test_framework.hpp"

namespace {

// Генератор с фиксированным началом: тесты одинаковы на любом компьютере.
std::uint32_t next(std::mt19937& generator, std::uint32_t limit) {
    return static_cast<std::uint32_t>(generator() % limit);
}

std::string random_bytes(std::mt19937& generator, std::size_t length) {
    std::string data;
    for (std::size_t i = 0; i < length; ++i) data += static_cast<char>(next(generator, 256));
    return data;
}

// Случайный текст из ASCII, кириллицы, пробелов, TAB, «=» и концов строк.
std::string random_text(std::mt19937& generator, std::size_t words, const std::string& eol) {
    static const char* const kPieces[] = {"a", "Z", "0", "9", " ", "  ", "\t", "=", ".", "!",      "~",   "<",
                                          ">", "ж", "Ё", "щ", "Я", "€",  "«",  "»", "—", "привет", "мир", "QP"};
    const std::size_t count = sizeof(kPieces) / sizeof(kPieces[0]);
    std::string text;
    for (std::size_t i = 0; i < words; ++i) {
        text +=
            next(generator, 12) == 0 ? eol : std::string(kPieces[next(generator, static_cast<std::uint32_t>(count))]);
    }
    return text;
}

bool lines_fit(const std::string& encoded, const std::string& eol, std::size_t limit) {
    std::size_t start = 0;
    while (true) {
        const std::size_t pos = encoded.find(eol, start);
        const std::size_t end = pos == std::string::npos ? encoded.size() : pos;
        if (end - start > limit) return false;
        if (pos == std::string::npos) return true;
        start = pos + eol.size();
    }
}

}  // namespace

TEST(roundtrip_random_binary, "Обратимость: 300 случайных наборов байтов (двоичный режим)") {
    std::mt19937 generator(2026);
    qp::EncodeOptions options;
    options.binary = true;
    for (int i = 0; i < 300; ++i) {
        const std::string data = random_bytes(generator, next(generator, 400));
        const std::string encoded = qp::encode(data, options);
        CHECK_EQ(qp::decode(encoded), data);
        CHECK(lines_fit(encoded, "\r\n", 76));
    }
}

TEST(roundtrip_random_text_crlf, "Обратимость: 300 случайных текстов с концами строк CR LF") {
    std::mt19937 generator(5);
    for (int i = 0; i < 300; ++i) {
        const std::string text = random_text(generator, next(generator, 120), "\r\n");
        const std::string encoded = qp::encode(text);
        CHECK_EQ(qp::decode(encoded), text);
        CHECK(lines_fit(encoded, "\r\n", 76));
    }
}

TEST(roundtrip_random_text_lf, "Обратимость: 300 случайных текстов с концами строк LF") {
    std::mt19937 generator(7);
    qp::EncodeOptions options;
    options.eol = "\n";
    for (int i = 0; i < 300; ++i) {
        const std::string text = random_text(generator, next(generator, 120), "\n");
        CHECK_EQ(qp::decode(qp::encode(text, options)), text);
    }
}

TEST(roundtrip_line_lengths, "Обратимость при длине строки 4, 5, 10, 76 и 100") {
    std::mt19937 generator(11);
    for (std::size_t length : {4u, 5u, 10u, 76u, 100u}) {
        qp::EncodeOptions options;
        options.max_line_length = length;
        for (int i = 0; i < 50; ++i) {
            const std::string text = random_text(generator, next(generator, 80), "\r\n");
            const std::string encoded = qp::encode(text, options);
            CHECK_EQ(qp::decode(encoded), text);
            CHECK(lines_fit(encoded, "\r\n", length));
        }
    }
}

TEST(roundtrip_charsets, "Обратимость в кодировках UTF-8, Windows-1251, KOI8-R, CP866") {
    const std::string text = "Съешь же ещё этих мягких французских булок, да выпей чаю.\r\nЁжик = 2 ";
    for (qp::Charset charset : qp::all_charsets()) {
        const std::string bytes = qp::to_charset(text, charset);
        CHECK_EQ(qp::from_charset(qp::decode(qp::encode(bytes)), charset), text);
    }
}
