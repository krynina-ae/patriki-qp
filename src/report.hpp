#pragma once

// Тексты отчётов, которые выводят консольные команды и меню.

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "analysis.hpp"
#include "charset.hpp"
#include "encoder.hpp"
#include "trace.hpp"

namespace qp {

// Статистика декодирования.
struct DecodeStats {
    std::size_t qp_length = 0;    // длина закодированного текста
    std::size_t bytes = 0;        // получено байтов
    std::size_t escapes = 0;      // последовательностей «=XX»
    std::size_t soft_breaks = 0;  // мягких переносов
    std::size_t invalid = 0;      // некорректных последовательностей
};

DecodeStats decode_stats(const std::string& qp_text);

std::string encode_report(const Analysis& analysis, Charset charset);
std::string decode_report(const DecodeStats& stats);

// Таблица разбора; если шагов больше max_rows (и max_rows != 0), показываются первые.
std::string trace_report(const std::vector<TraceRow>& rows, bool decoding, std::size_t max_rows);

// Пример из методички: таблицы 5.2 и 5.3 для строки «name = Сергей ».
std::string demo_report(std::size_t max_rows);

// Байты файла как текст в кодировке; пусто, если байты ей не соответствуют.
std::optional<std::string> bytes_as_text(const std::string& bytes, Charset charset);

extern const char* const kMethodExample;  // «name = Сергей »

}  // namespace qp
