#ifndef LOGGER_H
#define LOGGER_H

#include <string>

class Logger {
public:
    explicit Logger(std::string log_file_path = "invalid_lines.log");

    void log_warning(const std::string& message) const;
    const std::string& log_file_path() const;

private:
    std::string log_file_path_;
};

#endif // LOGGER_H
