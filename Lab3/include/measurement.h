#ifndef MEASUREMENT_H
#define MEASUREMENT_H

#include "date.h"

#include <string>

class PressureMeasurement {
public:
    PressureMeasurement(const std::string& date_str, double altitude, int value);
    PressureMeasurement(const Date& date, double altitude, int value);

    const Date& get_date() const;
    double get_altitude() const;
    int get_value() const;

    std::string to_file_string() const;

private:
    Date date_;
    double altitude_ = 0.0;
    int value_ = 0;
};

#endif // MEASUREMENT_H
