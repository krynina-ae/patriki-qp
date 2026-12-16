#include "table.hpp"

#include <algorithm>
#include <cstddef>

#include "charset.hpp"

namespace qp {

namespace {

std::string repeat(const std::string& piece, std::size_t count) {
    std::string out;
    for (std::size_t i = 0; i < count; ++i) out += piece;
    return out;
}

std::string pad(const std::string& text, std::size_t width) {
    const std::size_t length = utf8_length(text);
    return length >= width ? text : text + std::string(width - length, ' ');
}

std::string border(const std::vector<std::size_t>& widths, const char* left, const char* middle, const char* right) {
    std::string line = left;
    for (std::size_t i = 0; i < widths.size(); ++i) {
        if (i > 0) line += middle;
        line += repeat("─", widths[i] + 2);
    }
    return line + right + "\n";
}

std::string row_line(const std::vector<std::string>& cells, const std::vector<std::size_t>& widths) {
    std::string line = "│";
    for (std::size_t i = 0; i < widths.size(); ++i) {
        line += " " + pad(i < cells.size() ? cells[i] : "", widths[i]) + " │";
    }
    return line + "\n";
}

}  // namespace

std::string format_table(const std::vector<std::string>& headers, const std::vector<std::vector<std::string>>& rows) {
    std::vector<std::size_t> widths;
    for (const auto& header : headers) widths.push_back(utf8_length(header));
    for (const auto& row : rows) {
        for (std::size_t i = 0; i < row.size() && i < widths.size(); ++i) {
            widths[i] = std::max(widths[i], utf8_length(row[i]));
        }
    }
    std::string out = border(widths, "┌", "┬", "┐");
    out += row_line(headers, widths);
    out += border(widths, "├", "┼", "┤");
    for (const auto& row : rows) out += row_line(row, widths);
    out += border(widths, "└", "┴", "┘");
    return out;
}

std::string format_encode_trace(const std::vector<TraceRow>& rows) {
    std::vector<std::vector<std::string>> cells;
    for (std::size_t i = 0; i < rows.size(); ++i) {
        const TraceRow& row = rows[i];
        cells.push_back({std::to_string(i + 1), row.symbol, row.bits, row.action, row.result});
    }
    return format_table({"№", "Символ", "Код символа (bin)", "Преобразование", "Результат"}, cells);
}

std::string format_decode_trace(const std::vector<TraceRow>& rows) {
    std::vector<std::vector<std::string>> cells;
    for (std::size_t i = 0; i < rows.size(); ++i) {
        const TraceRow& row = rows[i];
        cells.push_back({std::to_string(i + 1), row.symbol, row.action, row.bits, row.result});
    }
    return format_table({"№", "Символ или группа символов", "Преобразование", "Код символа (bin)", "Результат"}, cells);
}

}  // namespace qp
