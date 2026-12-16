// Тесты файлов из папки examples: примеры должны соответствовать программе.

#include <string>

#include "charset.hpp"
#include "decoder.hpp"
#include "encoder.hpp"
#include "file_io.hpp"
#include "test_framework.hpp"

#ifndef QP_EXAMPLES_DIR
#define QP_EXAMPLES_DIR "examples"
#endif

namespace {

std::string example(const std::string& name) { return qp::read_file(std::string(QP_EXAMPLES_DIR) + "/" + name); }

}  // namespace

TEST(examples_method, "Примеры: methodichka.txt и methodichka.qp соответствуют друг другу") {
    const std::string text = example("methodichka.txt");
    const std::string encoded = example("methodichka.qp");
    CHECK_EQ(qp::encode(text), encoded);
    CHECK_EQ(qp::decode(encoded), text);
}

TEST(examples_letter, "Примеры: letter.txt и letter.qp (длинные строки, мягкие переносы)") {
    const std::string text = example("letter.txt");
    const std::string encoded = example("letter.qp");
    CHECK_EQ(qp::encode(text), encoded);
    CHECK_EQ(qp::decode(encoded), text);
    CHECK(encoded.find("=\r\n") != std::string::npos);
}

TEST(examples_cp1251, "Примеры: письмо в кодировке Windows-1251") {
    const std::string bytes = example("letter_cp1251.txt");
    const std::string encoded = example("letter_cp1251.qp");
    CHECK_EQ(qp::encode(bytes), encoded);
    CHECK_EQ(qp::from_charset(qp::decode(encoded), qp::Charset::Cp1251), qp::from_charset(bytes, qp::Charset::Cp1251));
    CHECK(qp::from_charset(bytes, qp::Charset::Cp1251).find("Здравствуйте") != std::string::npos);
}

TEST(examples_eml, "Примеры: letter.eml — письмо MIME с телом в Quoted-Printable") {
    const std::string message = example("letter.eml");
    CHECK(message.find("Content-Transfer-Encoding: quoted-printable\r\n") != std::string::npos);
    const std::size_t body = message.find("\r\n\r\n");
    CHECK(body != std::string::npos);
    CHECK_EQ(qp::decode(message.substr(body + 4)), example("letter.txt"));
}
