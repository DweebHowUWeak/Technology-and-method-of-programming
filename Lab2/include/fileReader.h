#ifndef FILE_READER_H
#define FILE_READER_H

#include <string>
#include <vector>

/**
 * @file file_reader.h
 * @brief Класс для чтения данных из файла
 * 
 * SRP: Класс отвечает только за чтение строк из файла.
 * Не занимается интерпретацией содержимого.
 */

/**
 * @class FileReader
 * @brief Читает текстовый файл построчно
 * 
 * Возвращает вектор строк, которые затем могут быть
 * обработаны парсером.
 */
class FileReader {
public:
    /**
     * @brief Прочитать все строки из файла
     * @param filename Путь к файлу
     * @return Вектор строк (пустые строки пропускаются)
     */
    std::vector<std::string> read_lines(const std::string& filename) const;
};

#endif // FILE_READER_H