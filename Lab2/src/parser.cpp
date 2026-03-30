#include "parser.h"
#include <sstream>

/**
 * Разбирает одну строку формата "дата высота значение".
 * 
 * @param line Входная строка
 * @return Объект PressureMeasurement
 */
PressureMeasurement Parser::parse_line(const std::string& line) const {
    // Создаем поток для чтения из строки
    std::istringstream iss(line);
    
    // Переменные для хранения распарсенных данных
    std::string date_str;
    double altitude;
    int value;
    
    // Читаем три значения, разделенных пробелами
    iss >> date_str >> altitude >> value;
    
    // Создаем и возвращаем объект измерения
    return PressureMeasurement(date_str, altitude, value);
}

/**
 * Разбирает вектор строк, применяя parse_line к каждой.
 * 
 * @param lines Вектор строк
 * @return Вектор объектов PressureMeasurement
 */
std::vector<PressureMeasurement> Parser::parse_lines(const std::vector<std::string>& lines) const {
    std::vector<PressureMeasurement> result;
    
    // Резервируем память для эффективности
    result.reserve(lines.size());
    
    // Проходим по всем строкам и парсим каждую
    for (const auto& line : lines) {
        result.push_back(parse_line(line));
    }
    
    return result;
}