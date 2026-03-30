#include "measurement.h"
#include <sstream>

/**
 * Конструктор со строкой даты.
 * Date создается автоматически из строки.
 */
PressureMeasurement::PressureMeasurement(const std::string& date_str, double altitude, int value)
    : date_(date_str)      // Вызов конструктора Date(date_str)
    , altitude_(altitude)
    , value_(value) {
    // Тело конструктора пустое - вся инициализация в списке инициализации
}

/**
 * Конструктор с готовым объектом Date.
 * Используется, когда Date уже создан (например, после парсинга).
 */
PressureMeasurement::PressureMeasurement(const Date& date, double altitude, int value)
    : date_(date)          // Копирование существующего объекта Date
    , altitude_(altitude)
    , value_(value) {
}

/**
 * Форматирование для отображения пользователю.
 * Пример: "Дата: 2025.03.15, Высота: 120.5, Давление: 755"
 */
std::string PressureMeasurement::to_string() const {
    std::ostringstream oss;
    oss << "Дата: " << date_.to_string()
        << ", Высота: " << altitude_
        << ", Давление: " << value_;
    return oss.str();
}

/**
 * Форматирование для сохранения в файл.
 * Пример: "2025.03.15 120.5 755"
 */
std::string PressureMeasurement::to_file_string() const {
    std::ostringstream oss;
    oss << date_.to_string() << " "
        << altitude_ << " "
        << value_;
    return oss.str();
}