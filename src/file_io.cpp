#ifdef _WIN32
#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS  // _wfopen и strerror — стандартные функции CRT
#endif
#endif

#include "file_io.hpp"

#include <cerrno>
#include <cstdio>
#include <cstring>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace qp {

namespace {

std::FILE* open_file(const std::string& path, const char* mode) {
#ifdef _WIN32
    // В Windows открываем файл по имени в UTF-16, иначе не откроются русские имена.
    const int length = MultiByteToWideChar(CP_UTF8, 0, path.c_str(), -1, nullptr, 0);
    if (length <= 0) return nullptr;
    std::wstring wide(static_cast<std::size_t>(length), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, path.c_str(), -1, &wide[0], length);
    const std::wstring wide_mode(mode, mode + std::strlen(mode));
    return _wfopen(wide.c_str(), wide_mode.c_str());
#else
    return std::fopen(path.c_str(), mode);
#endif
}

std::string reason() {
    switch (errno) {
        case ENOENT:
            return "файл или папка не найдены";
        case EACCES:
            return "нет доступа";
        case EISDIR:
            return "это папка, а не файл";
        default:
            return std::strerror(errno);
    }
}

}  // namespace

std::string read_file(const std::string& path) {
    std::FILE* file = open_file(path, "rb");
    if (file == nullptr) throw FileError("не удалось открыть файл «" + path + "»: " + reason());
    std::string data;
    char buffer[65536];
    std::size_t count = 0;
    while ((count = std::fread(buffer, 1, sizeof(buffer), file)) > 0) data.append(buffer, count);
    const bool failed = std::ferror(file) != 0;
    std::fclose(file);
    if (failed) throw FileError("ошибка чтения файла «" + path + "»");
    return data;
}

void write_file(const std::string& path, const std::string& data) {
    std::FILE* file = open_file(path, "wb");
    if (file == nullptr) throw FileError("не удалось создать файл «" + path + "»: " + reason());
    const std::size_t written = std::fwrite(data.data(), 1, data.size(), file);
    const bool failed = std::fclose(file) != 0 || written != data.size();
    if (failed) throw FileError("ошибка записи в файл «" + path + "»");
}

bool file_exists(const std::string& path) {
    std::FILE* file = open_file(path, "rb");
    if (file == nullptr) return false;
    std::fclose(file);
    return true;
}

}  // namespace qp
