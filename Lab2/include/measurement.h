#ifndef MEASUREMENT_H
#define MEASUREMENT_H

#include "date.h"
#include <string>

/**
 * @file measurement.h
 * @brief Класс для хранения одного измерения давления
 * 
 * SRP: Класс отвечает только за хранение данных одного измерения.
 * Содержит дату, высоту и значение давления.
 */

/**
 * @class PressureMeasurement
 * @brief Представляет одно измерение давления на определенной высоте
 * 
 * Является основным доменным объектом программы.
 * Все остальные классы работают с этим типом.
 */
class PressureMeasurement {
private:
    Date date_;      ///< Дата измерения
    double altitude_; ///< Высота над уровнем моря (в метрах)
    int value_;      ///< Значение давления (в мм рт. ст.)

public:
    /**
     * @brief Конструктор со строкой даты
     * @param date_str Дата в строковом формате "ГГГГ.ММ.ДД"
     * @param altitude Высота
     * @param value Значение давления
     */
    PressureMeasurement(const std::string& date_str, double altitude, int value);
    
    /**
     * @brief Конструктор с готовым объектом Date
     * @param date Объект даты
     * @param altitude Высота
     * @param value Значение давления
     */
    PressureMeasurement(const Date& date, double altitude, int value);
    
    // Геттеры для доступа к полям
    
    /**
     * @brief Получить дату измерения
     * @return const ссылка на объект Date
     */
    const Date& get_date() const { return date_; }
    
    /**
     * @brief Получить высоту
     * @return высота
     */
    double get_altitude() const { return altitude_; }
    
    /**
     * @brief Получить значение давления
     * @return давление
     */
    int get_value() const { return value_; }
    
    /**
     * @brief Строковое представление для вывода пользователю
     * @return Отформатированная строка
     */
    std::string to_string() const;
    
    /**
     * @brief Строковое представление для сохранения в файл
     * @return Строка в формате "дата высота значение"
     */
    std::string to_file_string() const;
};

#endif // MEASUREMENT_H