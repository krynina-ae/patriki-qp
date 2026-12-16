#include "encoder.hpp"

#include <stdexcept>

namespace qp {

std::vector<Line> split_lines(const std::string& data, bool binary) {
    std::vector<Line> lines;
    if (binary) {
        lines.push_back({data, ""});
        return lines;
    }
    std::size_t start = 0;
    while (true) {
        const std::size_t lf = data.find('\n', start);
        if (lf == std::string::npos) {
            lines.push_back({data.substr(start), ""});
            return lines;
        }
        if (lf > start && data[lf - 1] == '\r') {
            lines.push_back({data.substr(start, lf - 1 - start), "\r\n"});
        } else {
            lines.push_back({data.substr(start, lf - start), "\n"});
        }
        start = lf + 1;
    }
}

std::vector<Token> tokenize_line(const std::string& line) {
    std::vector<Token> tokens;
    tokens.reserve(line.size());
    for (std::size_t i = 0; i < line.size(); ++i) {
        const auto byte = static_cast<unsigned char>(line[i]);
        const bool last = i + 1 == line.size();
        if (is_safe(byte)) {
            // Правило 2: 33..60 и 62..126 переносятся без изменений.
            tokens.push_back({byte, std::string(1, line[i]), TokenRule::Safe});
        } else if (is_whitespace(byte)) {
            // Правило 3: TAB и пробел кодируются, только если стоят в конце строки.
            if (last) {
                tokens.push_back({byte, escape_byte(byte), TokenRule::SpaceEnd});
            } else {
                tokens.push_back({byte, std::string(1, line[i]), TokenRule::Space});
            }
        } else {
            // Правило 1: все остальные байты (в том числе «=») -> «=XX».
            tokens.push_back({byte, escape_byte(byte), TokenRule::Escape});
        }
    }
    return tokens;
}

std::vector<std::vector<Token>> wrap_tokens(const std::vector<Token>& tokens, std::size_t max_line_length) {
    if (max_line_length < kMinLineLength) {
        throw std::invalid_argument("длина строки должна быть не меньше " + std::to_string(kMinLineLength) +
                                    ", получено " + std::to_string(max_line_length));
    }
    std::vector<std::vector<Token>> rows(1);
    std::size_t length = 0;
    for (std::size_t i = 0; i < tokens.size(); ++i) {
        const Token& token = tokens[i];
        const bool last = i + 1 == tokens.size();
        // После непоследнего символа может понадобиться «=» мягкого переноса,
        // поэтому для него оставляем в строке одну свободную позицию.
        const std::size_t limit = last ? max_line_length : max_line_length - 1;
        if (!rows.back().empty() && length + token.text.size() > limit) {
            rows.emplace_back();
            length = 0;
        }
        rows.back().push_back(token);
        length += token.text.size();
    }
    return rows;
}

std::string encode(const std::string& data, const EncodeOptions& options) {
    const std::string soft_break = kEquals + options.eol;
    std::string out;
    out.reserve(data.size() + data.size() / 2 + 16);
    for (const Line& line : split_lines(data, options.binary)) {
        const auto rows = wrap_tokens(tokenize_line(line.content), options.max_line_length);
        for (std::size_t r = 0; r < rows.size(); ++r) {
            if (r > 0) out += soft_break;
            for (const Token& token : rows[r]) out += token.text;
        }
        if (!line.line_break.empty()) out += options.eol;
    }
    return out;
}

}  // namespace qp
