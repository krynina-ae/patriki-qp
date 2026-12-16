#pragma once

// Чтение и запись файлов целиком (байты без изменений).
// Пути передаются в UTF-8, поэтому работают и русские имена файлов в Windows.

#include <stdexcept>
#include <string>

namespace qp {

class FileError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

std::string read_file(const std::string& path);
void write_file(const std::string& path, const std::string& data);
bool file_exists(const std::string& path);

}  // namespace qp
