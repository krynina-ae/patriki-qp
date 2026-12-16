#pragma once

// Правила механизма конвертации Quoted-Printable.
//
// Константы соответствуют правилам из методических указаний к лабораторной
// работе № 5 (п. 5.3.2) и спецификации MIME — RFC 2045, раздел 6.7
// (RFC 1521, на который ссылается методичка, заменён RFC 2045).
//
// 1) Любой байт можно записать как «=» и две шестнадцатеричные цифры.
// 2) Символы с кодами 33..60 («!»..«<») и 62..126 («>»..«~») не кодируются.
// 3) TAB (9) и пробел (32) не кодируются, если только они не стоят в конце строки.
// 4) Конец строки передаётся парой символов CR (13) LF (10).
// 5) Длина закодированной строки не превышает 76 символов; более длинные
//    строки разбиваются «мягким» переносом: «=» + CR LF.

#include <cstddef>
#include <string>

namespace qp {

constexpr std::size_t kMaxLineLength = 76;  // правило 5
constexpr std::size_t kMinLineLength = 4;   // «=XX» и «=» мягкого переноса
constexpr char kEquals = '=';
constexpr unsigned char kTab = 9;
constexpr unsigned char kSpace = 32;
constexpr unsigned char kCR = 13;
constexpr unsigned char kLF = 10;
constexpr const char* kCRLF = "\r\n";  // правило 4

// Доля символов вне ASCII, выше которой методичка советует Base64.
constexpr double kBase64Threshold = 0.30;

// Правило 2: байт передаётся без изменений (33..60 и 62..126).
bool is_safe(unsigned char byte);

// Правило 3: пробельный символ (TAB или пробел).
bool is_whitespace(unsigned char byte);

// Значение шестнадцатеричной цифры (0-9, A-F, a-f) или -1.
int hex_value(char c);
bool is_hex_digit(char c);

// Правило 1: байт -> «=» и две шестнадцатеричные цифры (0xD0 -> «=D0»).
std::string escape_byte(unsigned char byte);

// Две шестнадцатеричные цифры байта: 0xD0 -> «D0».
std::string hex_byte(unsigned char byte);

}  // namespace qp
