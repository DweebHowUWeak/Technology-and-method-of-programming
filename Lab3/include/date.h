#ifndef DATE_H
#define DATE_H

#include <string>

class Date {
public:
    explicit Date(const std::string& date_str);

    int get_year() const;
    int get_month() const;
    int get_day() const;

    std::string to_string() const;

private:
    int year_ = 0;
    int month_ = 0;
    int day_ = 0;
};

#endif // DATE_H
