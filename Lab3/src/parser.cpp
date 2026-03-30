#include "parser.h"

#include "exceptions.h"

#include <algorithm>
#include <cctype>
#include <sstream>

namespace {

bool is_blank_line(const std::string& line) {
    return std::all_of(line.begin(), line.end(), [](unsigned char ch) {
        return std::isspace(ch) != 0;
    });
}

} // namespace

PressureMeasurement Parser::parse_line(const std::string& line) const {
    if (line.empty() || is_blank_line(line)) {
        throw ParseException("Line is empty");
    }

    std::istringstream input(line);

    std::string date_str;
    double altitude = 0.0;
    int value = 0;

    if (!(input >> date_str >> altitude >> value)) {
        throw ParseException("Line must match: YYYY.MM.DD <altitude> <pressure>");
    }

    std::string extra_token;
    if (input >> extra_token) {
        throw ParseException("Line contains extra data");
    }

    try {
        return PressureMeasurement(date_str, altitude, value);
    } catch (const ValidationException& exception) {
        throw ParseException(std::string("Invalid measurement values: ") + exception.what());
    }
}
