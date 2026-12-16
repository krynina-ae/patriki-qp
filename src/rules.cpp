#include "rules.hpp"

namespace qp {

bool is_safe(unsigned char byte) { return (byte >= 33 && byte <= 60) || (byte >= 62 && byte <= 126); }

bool is_whitespace(unsigned char byte) { return byte == kTab || byte == kSpace; }

int hex_value(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;  // RFC 2045 советует понимать и строчные
    return -1;
}

bool is_hex_digit(char c) { return hex_value(c) >= 0; }

std::string hex_byte(unsigned char byte) {
    static const char kDigits[] = "0123456789ABCDEF";
    return std::string{kDigits[byte >> 4], kDigits[byte & 0x0F]};
}

std::string escape_byte(unsigned char byte) { return kEquals + hex_byte(byte); }

}  // namespace qp
