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
# Пока в ней только правила кодирования; остальные файлы добавит программист.
add_library(qp_core STATIC
    src/rules.cpp
)
target_include_directories(qp_core PUBLIC src)

# Тесты: ctest (их добавит тестировщик).
enable_testing()
