#pragma once

// Вывод таблиц в консоль (рамки из символов псевдографики).

#include <string>
#include <vector>

#include "trace.hpp"

namespace qp {

// Таблица с заголовками; ширина столбцов считается в символах, а не в байтах.
std::string format_table(const std::vector<std::string>& headers, const std::vector<std::vector<std::string>>& rows);

// Таблица пошагового разбора: столбцы как в таблице 5.2 (кодирование)
// или в таблице 5.3 (декодирование).
std::string format_encode_trace(const std::vector<TraceRow>& rows);
std::string format_decode_trace(const std::vector<TraceRow>& rows);

}  // namespace qp
