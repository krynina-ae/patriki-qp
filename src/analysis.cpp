#include "analysis.hpp"

#include <cmath>

namespace qp {

namespace {

std::size_t count_occurrences(const std::string& text, const std::string& what) {
    if (what.empty()) return 0;
    std::size_t count = 0;
    for (std::size_t pos = text.find(what); pos != std::string::npos; pos = text.find(what, pos + what.size())) ++count;
    return count;
}

}  // namespace

std::size_t base64_length(std::size_t byte_count, std::size_t eol_length, std::size_t line_length) {
    const std::size_t encoded = (byte_count + 2) / 3 * 4;
    if (encoded == 0) return 0;
    const std::size_t lines = (encoded + line_length - 1) / line_length;
    return encoded + (lines - 1) * eol_length;
}

Analysis analyze_text(const std::string& text, Charset charset, const EncodeOptions& options) {
    Analysis result;
    const std::string data = to_charset(text, charset);
    const std::string encoded = encode(data, options);
    for (const Utf8Char& ch : split_utf8(text)) {
        ++result.characters;
        if (ch.code_point > 127) ++result.non_ascii;
    }
    const double ratio =
        result.characters == 0 ? 0.0 : static_cast<double>(result.non_ascii) / static_cast<double>(result.characters);
    result.non_ascii_percent = std::round(ratio * 1000.0) / 10.0;
    result.source_bytes = data.size();
    result.qp_length = encoded.size();
    result.base64_length = base64_length(data.size(), options.eol.size());
    result.qp_lines = encoded.empty() ? 0 : count_occurrences(encoded, options.eol) + 1;
    result.soft_breaks = count_occurrences(encoded, kEquals + options.eol);
    result.recommend_base64 = ratio > kBase64Threshold;
    return result;
}

std::string format_percent(double value) {
    const long tenths = std::lround(value * 10.0);
    std::string text = std::to_string(tenths / 10);
    if (tenths % 10 != 0) text += "," + std::to_string(tenths % 10);
    return text + " %";
}

}  // namespace qp
