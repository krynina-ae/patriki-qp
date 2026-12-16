# Проверки консольной программы qp. Запускаются из CTest:
#   cmake -DQP=<путь к qp> -DWORK=<рабочая папка> -DVERSION=<версия> -P cli_tests.cmake

cmake_minimum_required(VERSION 3.14)

if(NOT QP OR NOT WORK)
    message(FATAL_ERROR "Нужно указать -DQP=... и -DWORK=...")
endif()

file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")

set(CHECKS 0)

# Запуск qp: результат в OUT, ошибки в ERR, код завершения в CODE.
# INPUT — файл для стандартного ввода. OUTPUT — записать стандартный вывод
# в файл байт в байт (в OUT CMake заменяет CR LF на LF).
function(run_qp)
    cmake_parse_arguments(RUN "" "INPUT;OUTPUT" "ARGS" ${ARGN})
    set(redirect)
    if(RUN_INPUT)
        list(APPEND redirect INPUT_FILE "${RUN_INPUT}")
    endif()
    if(RUN_OUTPUT)
        list(APPEND redirect OUTPUT_FILE "${RUN_OUTPUT}")
    else()
        list(APPEND redirect OUTPUT_VARIABLE out)
    endif()
    execute_process(COMMAND "${QP}" ${RUN_ARGS} ${redirect}
        ERROR_VARIABLE err RESULT_VARIABLE code ENCODING UTF8)
    set(OUT "${out}" PARENT_SCOPE)
    set(ERR "${err}" PARENT_SCOPE)
    set(CODE "${code}" PARENT_SCOPE)
endfunction()

function(expect_equal actual expected what)
    if(NOT "${actual}" STREQUAL "${expected}")
        message(FATAL_ERROR "${what}\n  ожидалось: [${expected}]\n  получено:  [${actual}]")
    endif()
    math(EXPR count "${CHECKS} + 1")
    set(CHECKS ${count} PARENT_SCOPE)
    message(STATUS "OK: ${what}")
endfunction()

function(expect_contains text fragment what)
    string(FIND "${text}" "${fragment}" position)
    if(position EQUAL -1)
        message(FATAL_ERROR "${what}\n  не найдено: [${fragment}]\n  в тексте:   [${text}]")
    endif()
    math(EXPR count "${CHECKS} + 1")
    set(CHECKS ${count} PARENT_SCOPE)
    message(STATUS "OK: ${what}")
endfunction()

function(expect_same_files first second what)
    execute_process(COMMAND "${CMAKE_COMMAND}" -E compare_files "${first}" "${second}" RESULT_VARIABLE different)
    if(different)
        message(FATAL_ERROR "${what}: файлы ${first} и ${second} различаются")
    endif()
    math(EXPR count "${CHECKS} + 1")
    set(CHECKS ${count} PARENT_SCOPE)
    message(STATUS "OK: ${what}")
endfunction()

# 1. Кодирование строки из командной строки.
run_qp(ARGS encode "a=b c ")
expect_equal("${CODE}" "0" "encode: код завершения 0")
expect_equal("${OUT}" "a=3Db c=20" "encode: «=» -> =3D, пробел в конце -> =20")

# 2. Декодирование строки из командной строки.
run_qp(ARGS decode "a=3Db c=20")
expect_equal("${OUT}" "a=b c " "decode: обратное преобразование")

# 3. Пример из методички через файлы (с концом строки CR LF).
file(WRITE "${WORK}/method.txt" "name = Сергей \r\n")
file(WRITE "${WORK}/method_expected.qp" "name =3D =D0=A1=D0=B5=D1=80=D0=B3=D0=B5=D0=B9=20\r\n")
run_qp(ARGS encode -i "${WORK}/method.txt" -o "${WORK}/method.qp")
expect_equal("${CODE}" "0" "encode -i -o: код завершения 0")
expect_same_files("${WORK}/method.qp" "${WORK}/method_expected.qp" "encode -i -o: пример из методички")
run_qp(ARGS decode -i "${WORK}/method.qp" -o "${WORK}/method_back.txt")
expect_same_files("${WORK}/method_back.txt" "${WORK}/method.txt" "decode -i -o: исходный файл восстановлен")

# 4. Чтение со стандартного ввода, результат в стандартный вывод.
run_qp(ARGS encode INPUT "${WORK}/method.txt" OUTPUT "${WORK}/method_stdout.qp")
expect_same_files("${WORK}/method_stdout.qp" "${WORK}/method_expected.qp" "encode: стандартный ввод и вывод")

# 5. Мягкие переносы и длина строки.
set(long "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx")
run_qp(ARGS encode --line-length 20 --eol lf "${long}")
string(REPLACE "\n" ";" lines "${OUT}")
foreach(line IN LISTS lines)
    string(LENGTH "${line}" length)
    if(length GREATER 20)
        message(FATAL_ERROR "строка длиннее 20 символов: ${line}")
    endif()
endforeach()
expect_contains("${OUT}" "=\n" "encode --line-length 20: есть мягкие переносы")

# 6. Строгий режим: ошибка и код завершения 1.
run_qp(ARGS decode --strict "=G1")
expect_equal("${CODE}" "1" "decode --strict: код завершения 1")
expect_contains("${ERR}" "Ошибка" "decode --strict: сообщение об ошибке")

# 7. Неизвестный параметр: код завершения 2.
run_qp(ARGS encode --no-such-option)
expect_equal("${CODE}" "2" "неизвестный параметр: код завершения 2")

# 8. Пошаговый разбор и пример из методички.
run_qp(ARGS encode --explain "a=")
expect_contains("${OUT}" "Код символа (bin)" "encode --explain: таблица разбора")
expect_contains("${OUT}" "00111101(2) = 3D(16)" "encode --explain: преобразование «=»")
run_qp(ARGS demo)
expect_equal("${CODE}" "0" "demo: код завершения 0")
expect_contains("${OUT}" "=D0=A1=D0=B5=D1=80=D0=B3=D0=B5=D0=B9=20" "demo: результат из методички")
expect_contains("${OUT}" "Base64" "demo: сравнение с Base64")

# 9. Кодировка Windows-1251.
run_qp(ARGS decode -c cp1251 "=CF=F0=E8=E2=E5=F2")
expect_equal("${OUT}" "Привет" "decode -c cp1251")

# 10. Версия и справка.
run_qp(ARGS --version)
expect_contains("${OUT}" "${VERSION}" "--version: версия ${VERSION}")
run_qp(ARGS --help)
expect_contains("${OUT}" "Использование" "--help: справка")

# 11. Интерактивное меню: пункт 5 (пример из методички), затем выход.
file(WRITE "${WORK}/menu_input.txt" "5\n\n0\n")
run_qp(INPUT "${WORK}/menu_input.txt")
expect_equal("${CODE}" "0" "меню: код завершения 0")
expect_contains("${OUT}" "Пример из методички" "меню: пункт 5")
expect_contains("${OUT}" "=D0=A1" "меню: таблица 5.2")

message(STATUS "Все проверки консольной программы пройдены: ${CHECKS}")
