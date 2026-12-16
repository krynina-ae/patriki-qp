// Тесты оценки «Quoted-Printable или Base64» (порог 30 % из методички).

#include <string>

#include "analysis.hpp"
#include "test_framework.hpp"

TEST(analysis_method_example, "Оценка: пример из методички — 42,9 % вне ASCII, выгоднее Base64") {
    const qp::Analysis a = qp::analyze_text("name = Сергей ");
    CHECK_EQ(a.characters, std::size_t{14});
    CHECK_EQ(a.non_ascii, std::size_t{6});
    CHECK_EQ(qp::format_percent(a.non_ascii_percent), std::string("42,9 %"));
    CHECK_EQ(a.source_bytes, std::size_t{20});
    CHECK_EQ(a.qp_length, std::size_t{48});
    CHECK_EQ(a.base64_length, std::size_t{28});
    CHECK(a.recommend_base64);
}

TEST(analysis_ascii_text, "Оценка: текст на латинице — Quoted-Printable подходит") {
    const qp::Analysis a = qp::analyze_text("Hello, World! 2 + 2 = 4");
    CHECK_EQ(a.non_ascii, std::size_t{0});
    CHECK(!a.recommend_base64);
}

TEST(analysis_threshold, "Оценка: ровно 30 % — ещё Quoted-Printable, 40 % — уже Base64") {
    CHECK(!qp::analyze_text("ЯЯЯaaaaaaa").recommend_base64);
    CHECK(qp::analyze_text("ЯЯЯЯaaaaaa").recommend_base64);
}

TEST(analysis_empty, "Оценка пустого текста") {
    const qp::Analysis a = qp::analyze_text("");
    CHECK_EQ(a.characters, std::size_t{0});
    CHECK_EQ(a.qp_length, std::size_t{0});
    CHECK_EQ(a.base64_length, std::size_t{0});
    CHECK_EQ(a.qp_lines, std::size_t{0});
    CHECK(!a.recommend_base64);
}

TEST(analysis_lines, "Оценка: число строк и мягких переносов") {
    const qp::Analysis a = qp::analyze_text(std::string(200, 'a') + "\nb");
    CHECK_EQ(a.qp_lines, std::size_t{4});
    CHECK_EQ(a.soft_breaks, std::size_t{2});
}

TEST(analysis_base64_length, "Длина Base64 со строками по 76 символов") {
    CHECK_EQ(qp::base64_length(0), std::size_t{0});
    CHECK_EQ(qp::base64_length(1), std::size_t{4});
    CHECK_EQ(qp::base64_length(57), std::size_t{76});
    CHECK_EQ(qp::base64_length(58), std::size_t{82});
}

TEST(analysis_charset, "Оценка в Windows-1251: один байт на букву") {
    const qp::Analysis a = qp::analyze_text("Сергей", qp::Charset::Cp1251);
    CHECK_EQ(a.source_bytes, std::size_t{6});
    CHECK_EQ(a.qp_length, std::size_t{18});
}

TEST(analysis_percent_format, "Проценты записываются с запятой") {
    CHECK_EQ(qp::format_percent(42.857), std::string("42,9 %"));
    CHECK_EQ(qp::format_percent(65.0), std::string("65 %"));
    CHECK_EQ(qp::format_percent(0.0), std::string("0 %"));
}
