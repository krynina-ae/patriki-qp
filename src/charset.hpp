#pragma once

// Кодировки текста: UTF-8, Windows-1251, KOI8-R, CP866.
//
// Quoted-Printable работает с байтами, поэтому текст сначала переводится
// в байты выбранной кодировки. Внутри программы текст хранится в UTF-8.

#include <cstddef>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

namespace qp {

enum class Charset { Utf8, Cp1251, Koi8r, Cp866 };

// Символ нельзя записать в выбранной кодировке.
class CharsetError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

// Имена: utf-8, utf8, cp1251, windows-1251, 1251, koi8-r, koi8r, cp866, ibm866, 866 (регистр не важен).
std::optional<Charset> parse_charset(const std::string& name);
std::string charset_name(Charset charset);  // «UTF-8», «Windows-1251», «KOI8-R», «CP866»
std::vector<Charset> all_charsets();

// ----- UTF-8 -----

// Один символ строки UTF-8. Некорректный байт даёт valid == false и U+FFFD.
struct Utf8Char {
    char32_t code_point;
    std::string bytes;
    bool valid;
};

// Длина корректной последовательности UTF-8 в позиции pos (0, если её нет).
std::size_t utf8_sequence_at(const std::string& text, std::size_t pos, char32_t& code_point);

std::vector<Utf8Char> split_utf8(const std::string& text);
std::string code_point_to_utf8(char32_t code_point);
std::size_t utf8_length(const std::string& text);    // число символов
std::string format_code_point(char32_t code_point);  // «U+041E»

// ----- перекодирование -----

// Байты одного символа в кодировке; CharsetError, если символа в ней нет.
std::string encode_char(char32_t code_point, Charset charset);

// Текст (UTF-8) -> байты в кодировке. Для UTF-8 байты не меняются.
std::string to_charset(const std::string& utf8, Charset charset);

// Байты в кодировке -> текст (UTF-8). Недопустимые байты заменяются на «�».
std::string from_charset(const std::string& bytes, Charset charset);

// Постепенное декодирование байтов в символы: символ появляется,
// когда получены все его байты (так заполняется столбец «Результат» в табл. 5.3).
class CharDecoder {
public:
    explicit CharDecoder(Charset charset);
    std::string feed(unsigned char byte);  // готовые символы (UTF-8) или ""
    std::string finish();                  // «�», если последовательность оборвана

private:
    Charset charset_;
    std::string pending_;
    std::size_t expected_ = 0;
};

}  // namespace qp
