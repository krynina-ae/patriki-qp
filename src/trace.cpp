#include "trace.hpp"

#include <utility>

#include "decoder.hpp"

namespace qp {

std::string to_bits(unsigned char byte) {
    std::string bits(8, '0');
    for (int i = 0; i < 8; ++i) {
        if (byte & (0x80 >> i)) bits[static_cast<std::size_t>(i)] = '1';
    }
    return bits;
}

std::string show_char(char32_t code_point) {
    switch (code_point) {
        case U' ':
            return "пробел";
        case U'\t':
            return "TAB";
        case U'\r':
            return "CR";
        case U'\n':
            return "LF";
        default:
            break;
    }
    if (code_point < 32 || code_point == 127) return "\\x" + hex_byte(static_cast<unsigned char>(code_point));
    return code_point_to_utf8(code_point);
}

std::string show_text(const std::string& utf8) {
    const auto chars = split_utf8(utf8);
    bool special = false;
    for (const Utf8Char& ch : chars) {
        if (ch.code_point < 33 || ch.code_point == 127) special = true;
    }
    if (!special) return utf8;
    std::string out;
    for (const Utf8Char& ch : chars) {
        if (!out.empty()) out += ' ';
        out += show_char(ch.code_point);
    }
    return out;
}

const char* step_name(StepKind kind) {
    switch (kind) {
        case StepKind::Safe:
            return "safe";
        case StepKind::Space:
            return "space";
        case StepKind::SpaceEnd:
            return "space_end";
        case StepKind::Escape:
            return "escape";
        case StepKind::SoftBreak:
            return "soft";
        case StepKind::LineBreak:
            return "eol";
        case StepKind::Literal:
            return "literal";
        case StepKind::TrailingSpace:
            return "trailing_ws";
        case StepKind::Invalid:
            return "invalid";
        case StepKind::Other:
            return "other";
        case StepKind::Tail:
            return "tail";
    }
    return "?";
}

namespace {

std::string symbol_of(const Utf8Char& ch) {
    if (!ch.valid) return "\\x" + hex_byte(static_cast<unsigned char>(ch.bytes[0]));
    return show_char(ch.code_point);
}

// «11010000(2) = D0(16)»
std::string to_hex_note(unsigned char byte) { return to_bits(byte) + "(2) = " + hex_byte(byte) + "(16)"; }

TraceRow encode_row(const Token& token, const Utf8Char* owner) {
    TraceRow row;
    row.symbol = owner != nullptr ? symbol_of(*owner) : "";
    row.bits = to_bits(token.byte);
    row.produced = token.text;
    row.result = token.text;
    const std::string name = token.byte == kSpace ? "Пробел" : "Табуляция";
    switch (token.rule) {
        case TokenRule::Safe:
            row.kind = StepKind::Safe;
            row.action = "Принадлежит ASCII, переносим";
            break;
        case TokenRule::Space:
            row.kind = StepKind::Space;
            row.action = name + " внутри строки, переносим";
            row.result = show_text(token.text);
            break;
        case TokenRule::SpaceEnd:
            row.kind = StepKind::SpaceEnd;
            row.action = name + " в конце строки: " + to_hex_note(token.byte);
            break;
        case TokenRule::Escape:
            row.kind = StepKind::Escape;
            row.action = to_hex_note(token.byte);
            break;
    }
    return row;
}

void add_line_break_rows(const std::string& line_break, const std::string& eol, std::vector<TraceRow>& rows) {
    const bool unchanged = line_break == eol;
    for (std::size_t i = 0; i < line_break.size(); ++i) {
        const auto byte = static_cast<unsigned char>(line_break[i]);
        TraceRow row;
        row.kind = StepKind::LineBreak;
        row.symbol = show_char(byte);
        row.bits = to_bits(byte);
        if (unchanged) {
            row.produced = std::string(1, line_break[i]);
            row.action = "Конец строки, переносим";
        } else {
            row.produced = i + 1 == line_break.size() ? eol : "";
            row.action = "Конец строки, заменяем на " + show_text(eol);
        }
        row.result = row.produced.empty() ? "—" : show_text(row.produced);
        rows.push_back(std::move(row));
    }
}

}  // namespace

std::vector<TraceRow> trace_encode(const std::string& text, Charset charset, const EncodeOptions& options,
                                   std::size_t max_rows) {
    // Для каждого байта запоминаем, какому символу он принадлежит и первый ли он в символе.
    const std::vector<Utf8Char> chars = split_utf8(text);
    std::vector<std::pair<std::size_t, bool>> owners;
    std::string data;
    for (std::size_t c = 0; c < chars.size(); ++c) {
        const std::string bytes = charset == Charset::Utf8 ? chars[c].bytes : to_charset(chars[c].bytes, charset);
        for (std::size_t k = 0; k < bytes.size(); ++k) owners.emplace_back(c, k == 0);
        data += bytes;
    }

    std::vector<TraceRow> rows;
    const auto full = [&]() { return max_rows != 0 && rows.size() >= max_rows; };
    std::size_t position = 0;
    for (const Line& line : split_lines(data, options.binary)) {
        const auto parts = wrap_tokens(tokenize_line(line.content), options.max_line_length);
        for (std::size_t p = 0; p < parts.size(); ++p) {
            if (p > 0) {
                const std::string soft = kEquals + options.eol;
                rows.push_back(
                    {StepKind::SoftBreak, "", "", "Мягкий перенос строки (правило 5)", show_text(soft), soft});
            }
            for (const Token& token : parts[p]) {
                const auto& owner = owners[position++];
                rows.push_back(encode_row(token, owner.second ? &chars[owner.first] : nullptr));
            }
            if (full()) break;
        }
        add_line_break_rows(line.line_break, options.eol, rows);
        position += line.line_break.size();
        if (full()) break;
    }
    if (max_rows != 0 && rows.size() > max_rows) rows.resize(max_rows);
    return rows;
}

std::vector<TraceRow> trace_decode(const std::string& qp_text, Charset charset, bool strict, std::size_t max_rows) {
    std::vector<TraceRow> rows;
    CharDecoder decoder(charset);
    const auto result_of = [&decoder](const std::string& data) {
        std::string ready;
        for (char c : data) ready += decoder.feed(static_cast<unsigned char>(c));
        return show_text(ready);
    };
    const auto full = [&]() { return max_rows != 0 && rows.size() >= max_rows; };

    for_each_event(qp_text, strict, [&](const DecodeEvent& event) {
        const std::string& data = event.data;
        switch (event.kind) {
            case EventKind::Literal:
                rows.push_back({StepKind::Literal, show_text(event.source),
                                to_bits(static_cast<unsigned char>(data[0])), "Переносим", result_of(data), data});
                break;
            case EventKind::Escape: {
                const auto byte = static_cast<unsigned char>(data[0]);
                rows.push_back({StepKind::Escape, event.source, to_bits(byte),
                                hex_byte(byte) + "(16) = " + to_bits(byte) + "(2)", result_of(data), data});
                break;
            }
            case EventKind::SoftBreak:
                rows.push_back(
                    {StepKind::SoftBreak, show_text(event.source), "", "Мягкий перенос строки, удаляем", "", ""});
                break;
            case EventKind::LineBreak:
                for (char c : event.source) {
                    const std::string byte(1, c);
                    rows.push_back({StepKind::LineBreak, show_char(static_cast<unsigned char>(c)),
                                    to_bits(static_cast<unsigned char>(c)), "Конец строки, переносим", result_of(byte),
                                    byte});
                }
                break;
            case EventKind::TrailingSpace:
                rows.push_back(
                    {StepKind::TrailingSpace, show_text(event.source), "", "Пробелы в конце строки, удаляем", "", ""});
                break;
            case EventKind::Invalid:
                rows.push_back({StepKind::Invalid, "=", to_bits(static_cast<unsigned char>('=')),
                                "После «=» нет кода, переносим как есть", result_of(data), data});
                break;
            case EventKind::Other: {
                std::string bits;
                for (char c : data) {
                    if (!bits.empty()) bits += ' ';
                    bits += to_bits(static_cast<unsigned char>(c));
                }
                const auto chars = split_utf8(event.source);
                const std::string symbol = chars.size() == 1 ? symbol_of(chars[0]) : show_text(event.source);
                rows.push_back(
                    {StepKind::Other, symbol, bits, "Недопустимый символ, переносим как есть", result_of(data), data});
                break;
            }
        }
        return !full();
    });
    if (!full()) {
        const std::string tail = decoder.finish();
        if (!tail.empty()) {
            rows.push_back({StepKind::Tail, "", "", "Последовательность байтов оборвана", show_text(tail), ""});
        }
    }
    if (max_rows != 0 && rows.size() > max_rows) rows.resize(max_rows);
    return rows;
}

}  // namespace qp
