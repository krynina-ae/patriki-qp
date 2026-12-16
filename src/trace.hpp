#pragma once

// Пошаговый разбор кодирования и декодирования.
//
// Строит такие же таблицы, как 5.2 («Пример кодирования строки») и 5.3
// («Пример декодирования строки») из методички: для каждого байта видно
// его двоичный код, преобразование и результат.

#include <cstddef>
#include <string>
#include <vector>

#include "charset.hpp"
#include "encoder.hpp"

namespace qp {

enum class StepKind {
    // кодирование
    Safe,       // символ ASCII, переносится
    Space,      // пробел или TAB внутри строки, переносится
    SpaceEnd,   // пробел или TAB в конце строки, кодируется
    Escape,     // байт -> «=XX» (при декодировании: «=XX» -> байт)
    SoftBreak,  // мягкий перенос строки
    LineBreak,  // конец строки CR LF
    // декодирование
    Literal,        // символ переносится как есть
    TrailingSpace,  // пробелы в конце строки удаляются
    Invalid,        // «=» без двух шестнадцатеричных цифр
    Other,          // недопустимый символ
    Tail            // оборванная последовательность байтов в конце
};

struct TraceRow {
    StepKind kind;
    std::string symbol;    // символ или группа символов
    std::string bits;      // двоичный код байта
    std::string action;    // преобразование
    std::string result;    // результат (для показа в таблице)
    std::string produced;  // что на самом деле добавлено к результату
};

// Пошаговое кодирование текста (UTF-8) в выбранной кодировке — как в таблице 5.2.
// Склеенный столбец produced совпадает с encode(). max_rows = 0 — без ограничения.
std::vector<TraceRow> trace_encode(const std::string& text, Charset charset = Charset::Utf8,
                                   const EncodeOptions& options = EncodeOptions(), std::size_t max_rows = 0);

// Пошаговое декодирование — как в таблице 5.3. Склеенный столбец produced
// совпадает с decode(); символ в столбце «Результат» появляется, когда собраны все его байты.
std::vector<TraceRow> trace_decode(const std::string& qp_text, Charset charset = Charset::Utf8, bool strict = false,
                                   std::size_t max_rows = 0);

// Название символа для таблицы: пробел, TAB, CR, LF пишутся словами.
std::string show_char(char32_t code_point);
// Последовательность символов: «=\r\n» -> «= CR LF».
std::string show_text(const std::string& utf8);
// Двоичная запись байта: 0xD0 -> «11010000».
std::string to_bits(unsigned char byte);
// Короткое имя шага (для тестов и отладки): safe, escape, soft, ...
const char* step_name(StepKind kind);

}  // namespace qp
