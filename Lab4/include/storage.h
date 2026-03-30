#ifndef STORAGE_H
#define STORAGE_H

#include "measurement.h"

#include <cstddef>
#include <functional>
#include <vector>

class Storage {
public:
    void add(const PressureMeasurement& measurement);
    bool remove_at(size_t index);
    size_t remove_if(const std::function<bool(const PressureMeasurement&)>& predicate);

    const std::vector<PressureMeasurement>& get_all() const;
    size_t size() const;
    bool is_empty() const;

    void clear();

private:
    std::vector<PressureMeasurement> measurements_;
};

#endif // STORAGE_H
