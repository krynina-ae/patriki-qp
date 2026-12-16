#include "report.hpp"

#include "decoder.hpp"
#include "table.hpp"

namespace qp {

const char* const kMethodExample = "name = Сергей ";

namespace {

std::string line(const std::string& label, const std::string& value) {
    // Подписи выравниваются по ширине самой длинной из них.
    const std::size_t width = 34;
    const std::size_t length = utf8_length(label);
    return "  " + label + std::string(length < width ? width - length : 1, ' ') + value + "\n";
}

std::string number(std::size_t value) { return std::to_string(value); }

}  // namespace

DecodeStats decode_stats(const std::string& qp_text) {
    DecodeStats stats;
    stats.qp_length = qp_text.size();
    for_each_event(qp_text, false, [&stats](const DecodeEvent& event) {
        stats.bytes += event.data.size();
        if (event.kind == EventKind::Escape) ++stats.escapes;
        if (event.kind == EventKind::SoftBreak) ++stats.soft_breaks;
        if (event.kind == EventKind::Invalid || event.kind == EventKind::Other) ++stats.invalid;
        return true;
    });
    return stats;
}

std::string encode_report(const Analysis& a, Charset charset) {
    std::string out;
    out += line("Символов в тексте:", number(a.characters));
    out += line("Из них вне ASCII:", number(a.non_ascii) + " (" + format_percent(a.non_ascii_percent) + ")");
    out += line("Байт в кодировке " + charset_name(charset) + ":", number(a.source_bytes));
    out += line("Длина в Quoted-Printable:", number(a.qp_length));
    out += line("Длина в Base64 (для сравнения):", number(a.base64_length));
    out += line("Строк / мягких переносов:", number(a.qp_lines) + " / " + number(a.soft_breaks));
    if (a.characters == 0) return out;
    if (a.recommend_base64) {
        out +=
            "  Вывод: символов вне ASCII больше 30 % — по методичке для такого текста\n"
            "  выгоднее Base64 (" +
            number(a.base64_length) + " против " + number(a.qp_length) + ").\n";
    } else {
        out +=
            "  Вывод: символов вне ASCII не больше 30 % — Quoted-Printable подходит,\n"
            "  текст остаётся читаемым.\n";
    }
    return out;
}

std::string decode_report(const DecodeStats& s) {
    std::string out;
    out += line("Длина Quoted-Printable:", number(s.qp_length));
    out += line("Получено байт:", number(s.bytes));
    out += line("Закодированных байтов (=XX):", number(s.escapes));
    out += line("Мягких переносов:", number(s.soft_breaks));
    out += line("Некорректных последовательностей:", number(s.invalid));
    return out;
}

std::string trace_report(const std::vector<TraceRow>& rows, bool decoding, std::size_t max_rows) {
    if (max_rows == 0 || rows.size() <= max_rows) {
        return decoding ? format_decode_trace(rows) : format_encode_trace(rows);
    }
    const std::vector<TraceRow> first(rows.begin(), rows.begin() + static_cast<std::ptrdiff_t>(max_rows));
    return (decoding ? format_decode_trace(first) : format_encode_trace(first)) + "  Показаны первые " +
           number(max_rows) + " шагов разбора.\n";
}

std::string demo_report(std::size_t max_rows) {
    const std::string text = std::string(kMethodExample) + "\r\n";
    const std::string encoded = encode(text);
    std::string out;
    out += "\nПример из методических указаний (п. 5.3.3): строка «" + std::string(kMethodExample) +
           "» и конец строки CR LF.\n\n";
    out += "Кодирование (как в таблице 5.2):\n";
    out += trace_report(trace_encode(text), false, max_rows);
    out += "Результат: " + encoded.substr(0, encoded.size() - 2) + "\n\n";
    out += "Декодирование (как в таблице 5.3):\n";
    out += trace_report(trace_decode(encoded), true, max_rows);
    out += "Результат: «" + decode(encoded).substr(0, text.size() - 2) + "»\n\n";
    out += "Оценка для строки «" + std::string(kMethodExample) + "»:\n";
    out += encode_report(analyze_text(kMethodExample), Charset::Utf8);
    return out;
}

std::optional<std::string> bytes_as_text(const std::string& bytes, Charset charset) {
    const std::string text = from_charset(bytes, charset);
    try {
        if (to_charset(text, charset) == bytes) return text;
    } catch (const CharsetError&) {
    }
    return std::nullopt;
}

}  // namespace qp
