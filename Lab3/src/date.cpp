#include "date.h"

#include "exceptions.h"

#include <algorithm>
#include <cctype>
#include <iomanip>
#include <sstream>

namespace {

bool is_leap_year(int year) {
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

int days_in_month(int year, int month) {
    static const int month_lengths[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

    if (month == 2 && is_leap_year(year)) {
        return 29;
    }

    return month_lengths[month - 1];
}

bool is_all_digits(const std::string& text) {
    return std::all_of(text.begin(), text.end(), [](unsigned char ch) {
        return std::isdigit(ch) != 0;
    });
}

} // namespace

Date::Date(const std::string& date_str) {
    if (date_str.size() != 10 || date_str[4] != '.' || date_str[7] != '.') {
        throw ValidationException("Date must match YYYY.MM.DD format");
    }

    const std::string year_part = date_str.substr(0, 4);
    const std::string month_part = date_str.substr(5, 2);
    const std::string day_part = date_str.substr(8, 2);

    if (!is_all_digits(year_part) || !is_all_digits(month_part) || !is_all_digits(day_part)) {
        throw ValidationException("Date must contain only digits and separators");
    }

    year_ = std::stoi(year_part);
    month_ = std::stoi(month_part);
    day_ = std::stoi(day_part);

    if (month_ < 1 || month_ > 12) {
        throw ValidationException("Month must be in range [1, 12]");
    }

    const int max_day = days_in_month(year_, month_);
    if (day_ < 1 || day_ > max_day) {
        throw ValidationException("Day is out of range for selected month");
    }
}

int Date::get_year() const {
    return year_;
}

int Date::get_month() const {
    return month_;
}

int Date::get_day() const {
    return day_;
}

std::string Date::to_string() const {
    std::ostringstream output;
    output << std::setw(4) << std::setfill('0') << year_ << "."
           << std::setw(2) << std::setfill('0') << month_ << "."
           << std::setw(2) << std::setfill('0') << day_;
    return output.str();
}
