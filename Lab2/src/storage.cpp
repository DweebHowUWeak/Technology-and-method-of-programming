#include "storage.h"
#include <stdexcept>

/**
 * Добавляет новое измерение в конец списка.
 * 
 * @param measurement Измерение для добавления
 */
void Storage::add(const PressureMeasurement& measurement) {
    measurements_.push_back(measurement);
}

/**
 * Удаляет измерение по индексу.
 * 
 * @param index Индекс удаляемого элемента (0-based)
 * @return true при успешном удалении, false если индекс вне диапазона
 */
bool Storage::remove_at(size_t index) {
    // Проверяем корректность индекса
    if (index >= measurements_.size()) {
        return false;
    }
    
    // Удаляем элемент
    measurements_.erase(measurements_.begin() + index);
    return true;
}

/**
 * Возвращает измерение по индексу.
 * 
 * @param index Индекс элемента
 * @return Константная ссылка на измерение
 * @throws std::out_of_range если индекс неверный
 */
const PressureMeasurement& Storage::get_at(size_t index) const {
    // Проверяем корректность индекса
    if (index >= measurements_.size()) {
        throw std::out_of_range("Storage::get_at: index out of range");
    }
    
    return measurements_[index];
}