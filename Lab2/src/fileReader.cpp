#include "fileReader.h"
#include <fstream>
#include <iostream>

/**
 * Читает файл построчно.
 * 
 * @param filename Имя файла для чтения
 * @return Вектор непустых строк из файла
 */
std::vector<std::string> FileReader::read_lines(const std::string& filename) const {
    std::vector<std::string> lines;
    
    // Открываем файл для чтения
    std::ifstream file(filename);
    
    // По условию файл всегда корректен, но на всякий случай проверяем
    if (!file.is_open()) {
        // В реальном проекте здесь было бы исключение,
        // но по заданию обработку ошибок можно не делать
        std::cerr << "Предупреждение: не удалось открыть файл " << filename << std::endl;
        return lines;  // Возвращаем пустой вектор
    }
    
    // Читаем файл построчно
    std::string line;
    while (std::getline(file, line)) {
        // Пропускаем пустые строки
        if (!line.empty()) {
            lines.push_back(line);
        }
    }
    
    return lines;
}