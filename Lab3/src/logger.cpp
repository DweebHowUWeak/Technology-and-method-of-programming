#include "logger.h"

#include <chrono>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>

Logger::Logger(std::string log_file_path)
    : log_file_path_(std::move(log_file_path)) {}

void Logger::log_warning(const std::string& message) const {
    std::ofstream output(log_file_path_, std::ios::app);
    if (!output.is_open()) {
        std::cerr << "Warning: failed to write log file '" << log_file_path_ << "'\n";
        std::cerr << message << "\n";
        return;
    }

    const auto now = std::chrono::system_clock::now();
    const std::time_t timestamp = std::chrono::system_clock::to_time_t(now);

    std::tm local_time {};
#if defined(_WIN32)
    localtime_s(&local_time, &timestamp);
#else
    localtime_r(&timestamp, &local_time);
#endif

    output << "["
           << std::put_time(&local_time, "%Y-%m-%d %H:%M:%S")
           << "] "
           << message
           << "\n";
}

const std::string& Logger::log_file_path() const {
    return log_file_path_;
}
