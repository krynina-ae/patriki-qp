#include "console.hpp"

#include <algorithm>
#include <cstdio>
#include <iostream>
#include <iterator>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
// clang-format off
#include <windows.h>   // должен идти раньше shellapi.h
#include <shellapi.h>
// clang-format on
#include <fcntl.h>
#include <io.h>

#include <cwchar>
#else
#include <unistd.h>
#endif

namespace qp {
namespace console {

#ifdef _WIN32

namespace {

std::wstring widen(const std::string& text) {
    if (text.empty()) return std::wstring();
    const int length = MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), nullptr, 0);
    std::wstring wide(static_cast<std::size_t>(length), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), &wide[0], length);
    return wide;
}

std::string narrow(const wchar_t* text, std::size_t size) {
    if (size == 0) return std::string();
    const int length = WideCharToMultiByte(CP_UTF8, 0, text, static_cast<int>(size), nullptr, 0, nullptr, nullptr);
    std::string utf8(static_cast<std::size_t>(length), '\0');
    WideCharToMultiByte(CP_UTF8, 0, text, static_cast<int>(size), &utf8[0], length, nullptr, nullptr);
    return utf8;
}

bool is_console(HANDLE handle) {
    DWORD mode = 0;
    return handle != nullptr && handle != INVALID_HANDLE_VALUE && GetConsoleMode(handle, &mode) != 0;
}

void write_to(DWORD which, std::FILE* stream, const std::string& text) {
    const HANDLE handle = GetStdHandle(which);
    if (!is_console(handle)) {
        std::fwrite(text.data(), 1, text.size(), stream);
        std::fflush(stream);
        return;
    }
    const std::wstring wide = widen(text);
    std::size_t done = 0;
    while (done < wide.size()) {
        const DWORD chunk = static_cast<DWORD>(std::min<std::size_t>(wide.size() - done, 16384));
        DWORD written = 0;
        if (!WriteConsoleW(handle, wide.data() + done, chunk, &written, nullptr) || written == 0) break;
        done += written;
    }
}

}  // namespace

void setup() {
    // Двоичный режим: байты Quoted-Printable и файлов не искажаются заменой \n на \r\n.
    _setmode(_fileno(stdin), _O_BINARY);
    _setmode(_fileno(stdout), _O_BINARY);
    _setmode(_fileno(stderr), _O_BINARY);
}

void set_title(const std::string& title) { SetConsoleTitleW(widen(title).c_str()); }

std::vector<std::string> arguments(int argc, char** argv) {
    int count = 0;
    LPWSTR* wide = CommandLineToArgvW(GetCommandLineW(), &count);
    if (wide == nullptr) return std::vector<std::string>(argv + (argc > 0 ? 1 : 0), argv + argc);
    std::vector<std::string> args;
    for (int i = 1; i < count; ++i) args.push_back(narrow(wide[i], wcslen(wide[i])));
    LocalFree(wide);
    return args;
}

bool stdin_is_terminal() { return is_console(GetStdHandle(STD_INPUT_HANDLE)); }

bool stdout_is_terminal() { return is_console(GetStdHandle(STD_OUTPUT_HANDLE)); }

bool read_line(std::string& line) {
    const HANDLE handle = GetStdHandle(STD_INPUT_HANDLE);
    if (!is_console(handle)) {
        if (!std::getline(std::cin, line)) return false;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        return true;
    }
    std::wstring buffer;
    wchar_t chunk[512];
    while (buffer.empty() || buffer.back() != L'\n') {
        DWORD count = 0;
        if (!ReadConsoleW(handle, chunk, 512, &count, nullptr) || count == 0) {
            if (buffer.empty()) return false;
            break;
        }
        buffer.append(chunk, count);
    }
    while (!buffer.empty() && (buffer.back() == L'\n' || buffer.back() == L'\r')) buffer.pop_back();
    const std::size_t ctrl_z = buffer.find(L'\x1A');  // Ctrl+Z — конец ввода
    if (ctrl_z == 0) return false;
    if (ctrl_z != std::wstring::npos) buffer.resize(ctrl_z);
    line = narrow(buffer.data(), buffer.size());
    return true;
}

void out(const std::string& text) { write_to(STD_OUTPUT_HANDLE, stdout, text); }

void err(const std::string& text) {
    std::fflush(stdout);
    write_to(STD_ERROR_HANDLE, stderr, text);
}

#else  // Linux, macOS: терминал работает в UTF-8

void setup() {}

void set_title(const std::string&) {}

std::vector<std::string> arguments(int argc, char** argv) {
    return std::vector<std::string>(argv + (argc > 0 ? 1 : 0), argv + argc);
}

bool stdin_is_terminal() { return isatty(STDIN_FILENO) != 0; }

bool stdout_is_terminal() { return isatty(STDOUT_FILENO) != 0; }

bool read_line(std::string& line) {
    if (!std::getline(std::cin, line)) return false;
    if (!line.empty() && line.back() == '\r') line.pop_back();
    return true;
}

void out(const std::string& text) {
    std::fwrite(text.data(), 1, text.size(), stdout);
    std::fflush(stdout);
}

void err(const std::string& text) {
    std::fflush(stdout);
    std::fwrite(text.data(), 1, text.size(), stderr);
    std::fflush(stderr);
}

#endif

std::string read_all_stdin() {
    return std::string(std::istreambuf_iterator<char>(std::cin), std::istreambuf_iterator<char>());
}

}  // namespace console
}  // namespace qp
