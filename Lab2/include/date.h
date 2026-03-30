#ifndef DATE_H
#define DATE_H

#include <string>

/**
 * @file date.h
 * @brief Класс для представления даты измерения
 * 
 * SRP: Класс отвечает только за хранение и форматирование даты.
 * Не занимается парсингом - это задача Parser.
 */

/**
 * @class Date
 * @brief Представляет дату в формате ГГГГ.ММ.ДД
 * 
 * Хранит год, месяц, день как целые числа.
 * Обеспечивает строковое представление для вывода.
 */
class Date {
private:
    int year_;   ///< Год (например, 2025)
    int month_;  ///< Месяц (1-12)
    int day_;    ///< День (1-31)

public:
    /**
     * @brief Конструктор из строки
     * @param date_str Строка в формате "ГГГГ.ММ.ДД"
     * 
     * Пример: Date("2025.03.15") создаст дату 15 марта 2025 года
     */
    Date(const std::string& date_str);
    
    /**
     * @brief Получить год
     * @return год
     */
    int get_year() const { return year_; }
    
    /**
     * @brief Получить месяц
     * @return месяц
     */
    int get_month() const { return month_; }
    
    /**
     * @brief Получить день
     * @return день
     */
    int get_day() const { return day_; }
    
    /**
     * @brief Преобразовать дату в строку
     * @return Строка в формате "ГГГГ.ММ.ДД"
     * 
     * Пример: для 15 марта 2025 вернет "2025.03.15"
     */
    std::string to_string() const;
};

#endif // DATE_H