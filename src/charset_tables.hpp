#pragma once

// Таблицы перекодировки для байтов 0x80..0xFF (см. charset_tables.cpp).

namespace qp {
namespace tables {

extern const char32_t kCp1251[128];
extern const char32_t kKoi8r[128];
extern const char32_t kCp866[128];

}  // namespace tables
}  // namespace qp
