#pragma once

// Кодирование Quoted-Printable (методичка, п. 5.3.3.1).
//
// Строка анализируется побайтно: байты, разрешённые правилами 2 и 3,
// переносятся как есть, остальные записываются как «=XX» (правило 1).
// Затем строка делится на части не длиннее 76 символов (правило 5).

#include <cstddef>
#include <string>
#include <vector>

#include "rules.hpp"

namespace qp {

enum class TokenRule {
    Safe,      // правило 2: переносится как есть
    Space,     // правило 3: пробел или TAB внутри строки
    SpaceEnd,  // правило 3: пробел или TAB в конце строки — кодируется
    Escape     // правило 1: «=XX»
};

// Один байт исходной строки и то, во что он превратился.
struct Token {
    unsigned char byte;
    std::string text;
    TokenRule rule;
};

// Строка исходных данных: содержимое и байты конца строки ("\r\n", "\n" или "").
struct Line {
    std::string content;
    std::string line_break;
};

struct EncodeOptions {
    std::size_t max_line_length = kMaxLineLength;  // правило 5
    std::string eol = kCRLF;                       // чем заменять концы строк (правило 4)
    bool binary = false;  // двоичный режим: CR и LF кодируются как =0D и =0A
};

// Делит данные на строки. В текстовом режиме концом строки считаются CR LF и LF;
// одиночный CR остаётся внутри строки и будет закодирован как «=0D».
std::vector<Line> split_lines(const std::string& data, bool binary = false);

// Кодирует одну строку (без символов конца строки) побайтно.
std::vector<Token> tokenize_line(const std::string& line);

// Правило 5: делит строку на части для мягких переносов. Каждая часть вместе
// с завершающим «=» не длиннее max_line_length; «=XX» никогда не разрывается.
std::vector<std::vector<Token>> wrap_tokens(const std::vector<Token>& tokens,
                                            std::size_t max_line_length = kMaxLineLength);

// Кодирует байты в Quoted-Printable. Результат состоит только из символов ASCII.
//   encode("name = Сергей ") == "name =3D =D0=A1=D0=B5=D1=80=D0=B3=D0=B5=D0=B9=20"
std::string encode(const std::string& data, const EncodeOptions& options = EncodeOptions());

}  // namespace qp
