#include "storage.h"

void Storage::add(const PressureMeasurement& measurement) {
    measurements_.push_back(measurement);
}

bool Storage::remove_at(size_t index) {
    if (index >= measurements_.size()) {
        return false;
    }

    measurements_.erase(measurements_.begin() + static_cast<std::ptrdiff_t>(index));
    return true;
}
const std::vector<PressureMeasurement>& Storage::get_all() const {
    return measurements_;
}

size_t Storage::size() const {
    return measurements_.size();
}

bool Storage::is_empty() const {
    return measurements_.empty();
}

void Storage::clear() {
    measurements_.clear();
}
