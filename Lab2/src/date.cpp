#include "date.h"
#include <sstream>
#include <iomanip>

/**
 * Конструктор Date из строки.
 * Разбирает строку формата "ГГГГ.ММ.ДД" на год, месяц, день.
 * 
 * @param date_str Строка с датой (например, "2025.03.15")
 */
Date::Date(const std::string& date_str) {
    // Создаем строковый поток для чтения
    std::istringstream iss(date_str);
    
    // Переменные для точек-разделителей
    char dot1, dot2;
    
    // Читаем: год, точка, месяц, точка, день
    // iss >> автоматически преобразует строку в числа
    iss >> year_ >> dot1 >> month_ >> dot2 >> day_;
    
    // Примечание: по условию задачи файл всегда корректен,
    // поэтому проверки ошибок не делаем
}

/**
 * Преобразует дату в строку с ведущими нулями.
 * 
 * @return строка вида "2025.03.15"
 */
std::string Date::to_string() const {
    std::ostringstream oss;
    
    // std::setw(2) - ширина поля 2 символа
    // std::setfill('0') - заполнять нулями слева
    oss << year_ << "."
        << std::setw(2) << std::setfill('0') << month_ << "."
        << std::setw(2) << std::setfill('0') << day_;
    
    return oss.str();
}