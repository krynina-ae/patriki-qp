// Quoted-Printable: кодирование и декодирование (лабораторная работа № 5).
//
// Без параметров программа открывает интерактивное меню,
// с параметрами работает как консольная команда (см. qp --help).

#include "cli.hpp"
#include "console.hpp"
#include "menu.hpp"

int main(int argc, char** argv) {
    qp::console::setup();
    const auto args = qp::console::arguments(argc, argv);
    if (args.empty()) return qp::app::run_menu();
    return qp::app::run_cli(args);
}
