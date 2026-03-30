#ifndef PARSER_H
#define PARSER_H

#include "measurement.h"
#include <string>
#include <vector>

/**
 * @file parser.h
 * @brief Класс для разбора строк с данными
 * 
 * SRP: Класс отвечает только за преобразование строк
 * в объекты PressureMeasurement.
 */

/**
 * @class Parser
 * @brief Преобразует текстовые строки в объекты измерений
 * 
 * Не хранит состояние, все методы могут быть статическими,
 * но оставлены обычными для единообразия.
 */
class Parser {
public:
    /**
     * @brief Разобрать одну строку
     * @param line Строка вида "2025.03.15 120.5 755"
     * @return Объект PressureMeasurement
     */
    PressureMeasurement parse_line(const std::string& line) const;
    
    /**
     * @brief Разобрать несколько строк
     * @param lines Вектор строк
     * @return Вектор объектов PressureMeasurement
     */
    std::vector<PressureMeasurement> parse_lines(const std::vector<std::string>& lines) const;
};

#endif // PARSER_H