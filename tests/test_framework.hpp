#pragma once

// Минимальный фреймворк для модульных тестов (без внешних зависимостей).
//
//   TEST(encode_example, "Пример из методички") {
//       CHECK_EQ(qp::encode("a="), "a=3D");
//   }

#include <cstddef>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>

namespace testing {

struct TestCase {
    const char* name;
    const char* description;
    void (*body)();
};

inline std::vector<TestCase>& registry() {
    static std::vector<TestCase> tests;
    return tests;
}

struct Registrar {
    Registrar(const char* name, const char* description, void (*body)()) {
        registry().push_back({name, description, body});
    }
};

// Проверка не прошла: тест останавливается, сообщение попадает в отчёт.
struct Failure {
    std::string message;
};

inline std::string escape(const std::string& text) {
    std::string out = "\"";
    for (char c : text) {
        const auto byte = static_cast<unsigned char>(c);
        if (c == '\r') {
            out += "\\r";
        } else if (c == '\n') {
            out += "\\n";
        } else if (c == '\t') {
            out += "\\t";
        } else if (c == '"' || c == '\\') {
            out += '\\';
            out += c;
        } else if (byte < 32 || byte == 127) {
            static const char kDigits[] = "0123456789ABCDEF";
            out += "\\x";
            out += kDigits[byte >> 4];
            out += kDigits[byte & 0x0F];
        } else {
            out += c;
        }
    }
    return out + "\"";
}

inline std::string describe(const std::string& value) { return escape(value); }
inline std::string describe(const char* value) { return escape(value); }
inline std::string describe(bool value) { return value ? "true" : "false"; }
inline std::string describe(char value) { return escape(std::string(1, value)); }

template <typename T>
std::string describe(const T& value);

template <typename T>
std::string describe(const std::vector<T>& values) {
    std::string out = "{";
    for (std::size_t i = 0; i < values.size(); ++i) {
        if (i > 0) out += ", ";
        out += describe(values[i]);
    }
    return out + "}";
}

template <typename T>
std::string describe(const T& value) {
    if constexpr (std::is_enum<T>::value) {
        return std::to_string(static_cast<long long>(value));
    } else {
        std::ostringstream stream;
        stream << value;
        return stream.str();
    }
}

inline std::string where(const char* file, int line) {
    std::string path = file;
    const std::size_t slash = path.find_last_of("/\\");
    if (slash != std::string::npos) path = path.substr(slash + 1);
    return path + ":" + std::to_string(line) + ": ";
}

}  // namespace testing

#define TEST(name, description)                                                           \
    static void test_##name();                                                            \
    static const ::testing::Registrar registrar_##name(#name, description, &test_##name); \
    static void test_##name()

#define CHECK(condition)                                                                                            \
    do {                                                                                                            \
        if (!(condition)) throw ::testing::Failure{::testing::where(__FILE__, __LINE__) + "CHECK(" #condition ")"}; \
    } while (0)

#define CHECK_EQ(actual, expected)                                                                   \
    do {                                                                                             \
        const auto& actual_value = (actual);                                                         \
        const auto& expected_value = (expected);                                                     \
        if (!(actual_value == expected_value)) {                                                     \
            throw ::testing::Failure{::testing::where(__FILE__, __LINE__) +                          \
                                     "CHECK_EQ(" #actual ", " #expected                              \
                                     ")"                                                             \
                                     "\n        получено:  " +                                       \
                                     ::testing::describe(actual_value) +                             \
                                     "\n        ожидалось: " + ::testing::describe(expected_value)}; \
        }                                                                                            \
    } while (0)

#define CHECK_THROWS_AS(expression, exception_type)                                                                 \
    do {                                                                                                            \
        bool thrown = false;                                                                                        \
        try {                                                                                                       \
            (void)(expression);                                                                                     \
        } catch (const exception_type&) {                                                                           \
            thrown = true;                                                                                          \
        } catch (...) {                                                                                             \
        }                                                                                                           \
        if (!thrown) {                                                                                              \
            throw ::testing::Failure{::testing::where(__FILE__, __LINE__) + "ожидалось исключение " #exception_type \
                                                                            " из " #expression};                    \
        }                                                                                                           \
    } while (0)
