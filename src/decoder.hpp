#pragma once

// Декодирование Quoted-Printable (методичка, п. 5.3.3.2).
//
// Текст анализируется посимвольно: всё, кроме «=», копируется как есть.
// После «=» ожидаются две шестнадцатеричные цифры (из них собирается байт)
// или конец строки — тогда это мягкий перенос, и он просто удаляется.

#include <cstddef>
#include <functional>
#include <stdexcept>
#include <string>
#include <vector>

namespace qp {

// Некорректные данные Quoted-Printable (только в строгом режиме).
class DecodeError : public std::runtime_error {
public:
    DecodeError(std::size_t line, std::size_t column, const std::string& reason);
    std::size_t line() const noexcept { return line_; }
    std::size_t column() const noexcept { return column_; }
    const std::string& reason() const noexcept { return reason_; }

private:
    std::size_t line_;
    std::size_t column_;
    std::string reason_;
};

enum class EventKind {
    Literal,    // обычный символ, переносится как есть
    Escape,     // «=XX» -> байт
    SoftBreak,  // «=» в конце строки — мягкий перенос, удаляется
    LineBreak,  // настоящий конец строки (CR LF или LF), переносится
    TrailingSpace,  // пробелы в конце строки, добавленные при передаче, удаляются
    Invalid,  // «=» без двух шестнадцатеричных цифр (нестрогий режим)
    Other  // недопустимый символ (нестрогий режим), переносится как есть
};

// Один шаг декодирования: что прочитано и какие байты получились.
struct DecodeEvent {
    EventKind kind;
    std::string source;
    std::string data;
};

// Обработчик шагов; вернуть false, чтобы остановить разбор.
using EventSink = std::function<bool(const DecodeEvent&)>;

// Строка закодированного текста: содержимое и конец строки ("\r\n", "\n" или "").
struct TextLine {
    std::string content;
    std::string ending;
};

std::vector<TextLine> split_text_lines(const std::string& text);

// Пошаговое декодирование. В строгом режиме ошибки вызывают DecodeError;
// иначе некорректные последовательности переносятся как есть (рекомендация RFC 2045).
void for_each_event(const std::string& text, bool strict, const EventSink& sink);
std::vector<DecodeEvent> decode_events(const std::string& text, bool strict = false);

// Декодирует Quoted-Printable и возвращает исходные байты.
//   decode("name =3D =D0=A1=D0=B5=D1=80=D0=B3=D0=B5=D0=B9=20") == "name = Сергей "
std::string decode(const std::string& text, bool strict = false);

}  // namespace qp
