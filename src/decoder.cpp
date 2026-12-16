#include "decoder.hpp"

#include "charset.hpp"
#include "rules.hpp"

namespace qp {

DecodeError::DecodeError(std::size_t line, std::size_t column, const std::string& reason)
    : std::runtime_error("строка " + std::to_string(line) + ", позиция " + std::to_string(column) + ": " + reason),
      line_(line),
      column_(column),
      reason_(reason) {}

std::vector<TextLine> split_text_lines(const std::string& text) {
    std::vector<TextLine> lines;
    std::size_t start = 0;
    while (true) {
        const std::size_t lf = text.find('\n', start);
        if (lf == std::string::npos) {
            lines.push_back({text.substr(start), ""});
            return lines;
        }
        if (lf > start && text[lf - 1] == '\r') {
            lines.push_back({text.substr(start, lf - 1 - start), "\r\n"});
        } else {
            lines.push_back({text.substr(start, lf - start), "\n"});
        }
        start = lf + 1;
    }
}

namespace {

std::string describe_bad_char(const std::string& body, std::size_t i, std::size_t length, char32_t code_point) {
    if (length > 1) {
        return "недопустимый символ «" + body.substr(i, length) + "» (" + format_code_point(code_point) +
               ") в закодированном тексте";
    }
    const auto byte = static_cast<unsigned char>(body[i]);
    if (byte < 32 || byte == 127) return "недопустимый управляющий символ 0x" + hex_byte(byte);
    return "недопустимый байт 0x" + hex_byte(byte) + " в закодированном тексте";
}

// Разбор одной строки без конца строки и без мягкого переноса.
bool line_events(const std::string& body, bool strict, std::size_t line_no, const EventSink& sink) {
    std::size_t i = 0;
    while (i < body.size()) {
        const char c = body[i];
        if (c == kEquals) {
            if (i + 2 < body.size() && is_hex_digit(body[i + 1]) && is_hex_digit(body[i + 2])) {
                const int value = hex_value(body[i + 1]) * 16 + hex_value(body[i + 2]);
                if (!sink({EventKind::Escape, body.substr(i, 3), std::string(1, static_cast<char>(value))}))
                    return false;
                i += 3;
                continue;
            }
            if (strict) {
                const std::string found = body.substr(i + 1, 2);
                throw DecodeError(line_no, i + 1,
                                  "после «=» ожидались две шестнадцатеричные цифры, найдено: " +
                                      (found.empty() ? std::string("конец строки") : "«" + found + "»"));
            }
            if (!sink({EventKind::Invalid, "=", "="})) return false;
            ++i;
            continue;
        }
        const auto byte = static_cast<unsigned char>(c);
        if ((byte >= 32 && byte <= 126) || byte == kTab) {
            if (!sink({EventKind::Literal, std::string(1, c), std::string(1, c)})) return false;
            ++i;
            continue;
        }
        char32_t code_point = 0;
        std::size_t length = utf8_sequence_at(body, i, code_point);
        if (length == 0) length = 1;
        if (strict) throw DecodeError(line_no, i + 1, describe_bad_char(body, i, length, code_point));
        const std::string chunk = body.substr(i, length);
        if (!sink({EventKind::Other, chunk, chunk})) return false;
        i += length;
    }
    return true;
}

}  // namespace

void for_each_event(const std::string& text, bool strict, const EventSink& sink) {
    std::size_t line_no = 0;
    for (const TextLine& line : split_text_lines(text)) {
        ++line_no;
        // RFC 2045: пробелы в конце закодированной строки добавлены при передаче
        // и должны удаляться.
        const std::size_t last = line.content.find_last_not_of(" \t");
        std::string body = last == std::string::npos ? std::string() : line.content.substr(0, last + 1);
        const std::string trailing = line.content.substr(body.size());
        const bool soft = !body.empty() && body.back() == kEquals;
        if (soft) body.pop_back();
        if (!line_events(body, strict, line_no, sink)) return;
        if (soft) {
            // «=» в конце строки — мягкий перенос: удаляем его вместе с концом строки.
            if (!sink({EventKind::SoftBreak, kEquals + trailing + line.ending, ""})) return;
        } else {
            if (!trailing.empty() && !sink({EventKind::TrailingSpace, trailing, ""})) return;
            if (!line.ending.empty() && !sink({EventKind::LineBreak, line.ending, line.ending})) return;
        }
    }
}

std::vector<DecodeEvent> decode_events(const std::string& text, bool strict) {
    std::vector<DecodeEvent> events;
    for_each_event(text, strict, [&events](const DecodeEvent& event) {
        events.push_back(event);
        return true;
    });
    return events;
}

std::string decode(const std::string& text, bool strict) {
    std::string out;
    out.reserve(text.size());
    for_each_event(text, strict, [&out](const DecodeEvent& event) {
        out += event.data;
        return true;
    });
    return out;
}

}  // namespace qp
