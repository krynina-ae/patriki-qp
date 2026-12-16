#include "charset.hpp"

#include <algorithm>
#include <cctype>
#include <unordered_map>

#include "charset_tables.hpp"

namespace qp {

namespace {

const char32_t kReplacement = 0xFFFD;

const char32_t* table_for(Charset charset) {
    switch (charset) {
        case Charset::Cp1251:
            return tables::kCp1251;
        case Charset::Koi8r:
            return tables::kKoi8r;
        case Charset::Cp866:
            return tables::kCp866;
        case Charset::Utf8:
            break;
    }
    return nullptr;
}

// Обратная таблица: символ Unicode -> байт 0x80..0xFF.
const std::unordered_map<char32_t, unsigned char>& reverse_table(Charset charset) {
    static std::unordered_map<char32_t, unsigned char> maps[4];
    auto& map = maps[static_cast<int>(charset)];
    if (map.empty()) {
        const char32_t* table = table_for(charset);
        for (int i = 0; i < 128; ++i) {
            if (table[i] != kReplacement) map.emplace(table[i], static_cast<unsigned char>(0x80 + i));
        }
    }
    return map;
}

// Ожидаемая длина последовательности UTF-8 по первому байту (0 — не первый байт).
std::size_t utf8_lead_length(unsigned char lead) {
    if (lead < 0x80) return 1;
    if (lead >= 0xC2 && lead <= 0xDF) return 2;
    if (lead >= 0xE0 && lead <= 0xEF) return 3;
    if (lead >= 0xF0 && lead <= 0xF4) return 4;
    return 0;
}

// Допустимый диапазон второго байта (исключает «длинные» формы и суррогаты).
void second_byte_range(unsigned char lead, unsigned char& low, unsigned char& high) {
    low = 0x80;
    high = 0xBF;
    if (lead == 0xE0) low = 0xA0;
    if (lead == 0xED) high = 0x9F;
    if (lead == 0xF0) low = 0x90;
    if (lead == 0xF4) high = 0x8F;
}

}  // namespace

std::optional<Charset> parse_charset(const std::string& name) {
    std::string key;
    for (char c : name) {
        if (c != '-' && c != '_' && c != ' ') key += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    if (key == "utf8") return Charset::Utf8;
    if (key == "cp1251" || key == "windows1251" || key == "win1251" || key == "1251") return Charset::Cp1251;
    if (key == "koi8r" || key == "koi8") return Charset::Koi8r;
    if (key == "cp866" || key == "ibm866" || key == "866" || key == "dos") return Charset::Cp866;
    return std::nullopt;
}

std::string charset_name(Charset charset) {
    switch (charset) {
        case Charset::Utf8:
            return "UTF-8";
        case Charset::Cp1251:
            return "Windows-1251";
        case Charset::Koi8r:
            return "KOI8-R";
        case Charset::Cp866:
            return "CP866";
    }
    return "?";
}

std::vector<Charset> all_charsets() { return {Charset::Utf8, Charset::Cp1251, Charset::Koi8r, Charset::Cp866}; }

std::size_t utf8_sequence_at(const std::string& text, std::size_t pos, char32_t& code_point) {
    const auto lead = static_cast<unsigned char>(text[pos]);
    const std::size_t length = utf8_lead_length(lead);
    if (length == 0 || pos + length > text.size()) return 0;
    if (length == 1) {
        code_point = lead;
        return 1;
    }
    unsigned char low = 0, high = 0;
    second_byte_range(lead, low, high);
    char32_t value = lead & (0x7F >> length);
    for (std::size_t k = 1; k < length; ++k) {
        const auto byte = static_cast<unsigned char>(text[pos + k]);
        if (byte < (k == 1 ? low : 0x80) || byte > (k == 1 ? high : 0xBF)) return 0;
        value = (value << 6) | (byte & 0x3F);
    }
    code_point = value;
    return length;
}

std::vector<Utf8Char> split_utf8(const std::string& text) {
    std::vector<Utf8Char> chars;
    chars.reserve(text.size());
    std::size_t pos = 0;
    while (pos < text.size()) {
        char32_t code_point = 0;
        const std::size_t length = utf8_sequence_at(text, pos, code_point);
        if (length == 0) {
            chars.push_back({kReplacement, text.substr(pos, 1), false});
            ++pos;
        } else {
            chars.push_back({code_point, text.substr(pos, length), true});
            pos += length;
        }
    }
    return chars;
}

std::string code_point_to_utf8(char32_t cp) {
    std::string out;
    if (cp < 0x80) {
        out += static_cast<char>(cp);
    } else if (cp < 0x800) {
        out += static_cast<char>(0xC0 | (cp >> 6));
        out += static_cast<char>(0x80 | (cp & 0x3F));
    } else if (cp < 0x10000) {
        out += static_cast<char>(0xE0 | (cp >> 12));
        out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
        out += static_cast<char>(0x80 | (cp & 0x3F));
    } else {
        out += static_cast<char>(0xF0 | (cp >> 18));
        out += static_cast<char>(0x80 | ((cp >> 12) & 0x3F));
        out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
        out += static_cast<char>(0x80 | (cp & 0x3F));
    }
    return out;
}

std::size_t utf8_length(const std::string& text) {
    std::size_t count = 0;
    std::size_t pos = 0;
    while (pos < text.size()) {
        char32_t code_point = 0;
        const std::size_t length = utf8_sequence_at(text, pos, code_point);
        pos += length == 0 ? 1 : length;
        ++count;
    }
    return count;
}

std::string format_code_point(char32_t code_point) {
    static const char kDigits[] = "0123456789ABCDEF";
    std::string hex;
    do {
        hex.insert(hex.begin(), kDigits[code_point & 0x0F]);
        code_point >>= 4;
    } while (code_point != 0);
    while (hex.size() < 4) hex.insert(hex.begin(), '0');
    return "U+" + hex;
}

std::string encode_char(char32_t code_point, Charset charset) {
    if (charset == Charset::Utf8) return code_point_to_utf8(code_point);
    if (code_point < 0x80) return std::string(1, static_cast<char>(code_point));
    const auto& map = reverse_table(charset);
    const auto found = map.find(code_point);
    if (found == map.end()) {
        throw CharsetError("символ «" + code_point_to_utf8(code_point) + "» (" + format_code_point(code_point) +
                           ") нельзя записать в кодировке " + charset_name(charset));
    }
    return std::string(1, static_cast<char>(found->second));
}

std::string to_charset(const std::string& utf8, Charset charset) {
    if (charset == Charset::Utf8) return utf8;
    std::string out;
    out.reserve(utf8.size());
    for (const Utf8Char& ch : split_utf8(utf8)) {
        if (!ch.valid) throw CharsetError("текст содержит некорректную последовательность UTF-8");
        out += encode_char(ch.code_point, charset);
    }
    return out;
}

std::string from_charset(const std::string& bytes, Charset charset) {
    std::string out;
    out.reserve(bytes.size() * 2);
    if (charset == Charset::Utf8) {
        for (const Utf8Char& ch : split_utf8(bytes)) out += ch.valid ? ch.bytes : code_point_to_utf8(kReplacement);
        return out;
    }
    const char32_t* table = table_for(charset);
    for (char c : bytes) {
        const auto byte = static_cast<unsigned char>(c);
        out += byte < 0x80 ? std::string(1, c) : code_point_to_utf8(table[byte - 0x80]);
    }
    return out;
}

CharDecoder::CharDecoder(Charset charset) : charset_(charset) {}

std::string CharDecoder::feed(unsigned char byte) {
    if (charset_ != Charset::Utf8) return from_charset(std::string(1, static_cast<char>(byte)), charset_);
    if (pending_.empty()) {
        const std::size_t length = utf8_lead_length(byte);
        if (length == 1) return std::string(1, static_cast<char>(byte));
        if (length == 0) return code_point_to_utf8(kReplacement);
        pending_ = std::string(1, static_cast<char>(byte));
        expected_ = length;
        return "";
    }
    unsigned char low = 0, high = 0;
    second_byte_range(static_cast<unsigned char>(pending_[0]), low, high);
    if (pending_.size() > 1) {
        low = 0x80;
        high = 0xBF;
    }
    if (byte < low || byte > high) {
        // Последовательность оборвалась: заменяем её и начинаем заново с этого байта.
        pending_.clear();
        return code_point_to_utf8(kReplacement) + feed(byte);
    }
    pending_ += static_cast<char>(byte);
    if (pending_.size() < expected_) return "";
    std::string ready;
    ready.swap(pending_);
    return ready;
}

std::string CharDecoder::finish() {
    if (pending_.empty()) return "";
    pending_.clear();
    return code_point_to_utf8(kReplacement);
}

}  // namespace qp
