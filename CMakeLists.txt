cmake_minimum_required(VERSION 3.14)

project(QuotedPrintable
    VERSION 1.0.0
    DESCRIPTION "Кодирование и декодирование Quoted-Printable (лабораторная работа № 5)"
    LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release)
endif()

if(MSVC)
    # Исходники в UTF-8: без /utf-8 Visual Studio испортит русские строки.
    add_compile_options(/utf-8 /W4 /permissive-)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# Библиотека с алгоритмами: её используют и программа, и тесты.
add_library(qp_core STATIC
    src/rules.cpp
    src/encoder.cpp
    src/charset.cpp
    src/charset_tables.cpp
    src/decoder.cpp
    src/trace.cpp
    src/analysis.cpp
    src/table.cpp
    src/file_io.cpp
    src/report.cpp
)
target_include_directories(qp_core PUBLIC src)

# Консольная программа qp (qp.exe в Windows).
add_executable(qp
    src/main.cpp
    src/console.cpp
    src/cli.cpp
    src/menu.cpp
)
target_link_libraries(qp PRIVATE qp_core)
if(WIN32)
    target_link_libraries(qp PRIVATE shell32)
endif()

# Тесты: ctest (или запуск qp_tests).
enable_testing()

add_executable(qp_tests
    tests/test_main.cpp
    tests/test_encoder.cpp
    tests/test_decoder.cpp
    tests/test_roundtrip.cpp
    tests/test_charset.cpp
    tests/test_trace.cpp
    tests/test_analysis.cpp
    tests/test_examples.cpp
)
target_link_libraries(qp_tests PRIVATE qp_core)
target_compile_definitions(qp_tests PRIVATE QP_EXAMPLES_DIR="${CMAKE_CURRENT_SOURCE_DIR}/examples")

add_test(NAME unit_tests COMMAND qp_tests)
add_test(NAME cli_tests
    COMMAND ${CMAKE_COMMAND}
        -DQP=$<TARGET_FILE:qp>
        -DWORK=${CMAKE_CURRENT_BINARY_DIR}/cli_tests
        -DVERSION=${PROJECT_VERSION}
        -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/cli_tests.cmake)
