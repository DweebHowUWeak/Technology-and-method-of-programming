#ifndef EXCEPTIONS_H
#define EXCEPTIONS_H

#include <stdexcept>
#include <string>

class PressureMonitorException : public std::runtime_error {
public:
    explicit PressureMonitorException(const std::string& message)
        : std::runtime_error(message) {}
};

class ValidationException : public PressureMonitorException {
public:
    explicit ValidationException(const std::string& message)
        : PressureMonitorException(message) {}
};

class ParseException : public PressureMonitorException {
public:
    explicit ParseException(const std::string& message)
        : PressureMonitorException(message) {}
};

class FileReadException : public PressureMonitorException {
public:
    explicit FileReadException(const std::string& message)
        : PressureMonitorException(message) {}
};

class FileWriteException : public PressureMonitorException {
public:
    explicit FileWriteException(const std::string& message)
        : PressureMonitorException(message) {}
};

#endif // EXCEPTIONS_H
