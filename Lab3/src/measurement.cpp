#include "measurement.h"

#include "exceptions.h"

#include <cmath>
#include <sstream>

namespace {

void validate_measurement_values(double altitude, int value) {
    if (!std::isfinite(altitude)) {
        throw ValidationException("Altitude must be a finite number");
    }

    if (value <= 0) {
        throw ValidationException("Pressure must be positive");
    }
}

} // namespace

PressureMeasurement::PressureMeasurement(const std::string& date_str, double altitude, int value)
    : date_(date_str)
    , altitude_(altitude)
    , value_(value) {
    validate_measurement_values(altitude_, value_);
}

PressureMeasurement::PressureMeasurement(const Date& date, double altitude, int value)
    : date_(date)
    , altitude_(altitude)
    , value_(value) {
    validate_measurement_values(altitude_, value_);
}

const Date& PressureMeasurement::get_date() const {
    return date_;
}

double PressureMeasurement::get_altitude() const {
    return altitude_;
}

int PressureMeasurement::get_value() const {
    return value_;
}

std::string PressureMeasurement::to_file_string() const {
    std::ostringstream output;
    output << date_.to_string() << " " << altitude_ << " " << value_;
    return output.str();
}
