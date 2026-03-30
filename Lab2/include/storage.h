#ifndef STORAGE_H
#define STORAGE_H

#include "measurement.h"
#include <vector>

/**
 * @file storage.h
 * @brief Класс для хранения коллекции измерений
 * 
 * SRP: Класс отвечает только за управление списком объектов.
 * Предоставляет методы для добавления, удаления и доступа.
 */

/**
 * @class Storage
 * @brief Хранит и управляет списком измерений давления
 * 
 * Является контейнером для объектов PressureMeasurement.
 * В дальнейшем может быть связан с таблицей в GUI.
 */
class Storage {
private:
    std::vector<PressureMeasurement> measurements_;  ///< Вектор для хранения

public:
    /**
     * @brief Добавить измерение
     * @param measurement Измерение для добавления
     */
    void add(const PressureMeasurement& measurement);
    
    /**
     * @brief Удалить измерение по индексу
     * @param index Индекс (начиная с 0)
     * @return true если удаление успешно, false если индекс неверный
     */
    bool remove_at(size_t index);
    
    /**
     * @brief Получить измерение по индексу
     * @param index Индекс
     * @return Константная ссылка на измерение
     */
    const PressureMeasurement& get_at(size_t index) const;
    
    /**
     * @brief Получить все измерения
     * @return Константная ссылка на вектор
     */
    const std::vector<PressureMeasurement>& get_all() const { return measurements_; }
    
    /**
     * @brief Получить количество измерений
     * @return Размер хранилища
     */
    size_t size() const { return measurements_.size(); }
    
    /**
     * @brief Проверить, пусто ли хранилище
     * @return true если нет измерений
     */
    bool is_empty() const { return measurements_.empty(); }
    
    /**
     * @brief Очистить хранилище
     */
    void clear() { measurements_.clear(); }
};

#endif // STORAGE_H