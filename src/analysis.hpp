#pragma once

// Оценка, подходит ли Quoted-Printable для текста (методичка, п. 5.3.2).
//
// Quoted-Printable выгоден, если символов вне ASCII не больше 30 %.
// Иначе объём растёт неоправданно, и лучше использовать Base64.

#include <cstddef>
#include <string>

#include "charset.hpp"
#include "encoder.hpp"

namespace qp {

struct Analysis {
    std::size_t characters = 0;      // символов в тексте
    std::size_t non_ascii = 0;       // из них вне ASCII (код больше 127)
    double non_ascii_percent = 0.0;  // доля символов вне ASCII, % (с точностью до 0,1)
    std::size_t source_bytes = 0;    // размер текста в выбранной кодировке, байт
    std::size_t qp_length = 0;       // размер в Quoted-Printable, символов
    std::size_t base64_length = 0;   // размер в Base64 (строки по 76 символов), символов
    std::size_t qp_lines = 0;        // строк в результате
    std::size_t soft_breaks = 0;     // мягких переносов
    bool recommend_base64 = false;   // символов вне ASCII больше 30 %
};

Analysis analyze_text(const std::string& text, Charset charset = Charset::Utf8,
                      const EncodeOptions& options = EncodeOptions());

// Длина данных в Base64 с переносом строк через каждые 76 символов (RFC 2045).
std::size_t base64_length(std::size_t byte_count, std::size_t eol_length = 2, std::size_t line_length = kMaxLineLength);

// 42.857 -> «42,9 %»
std::string format_percent(double value);

}  // namespace qp
