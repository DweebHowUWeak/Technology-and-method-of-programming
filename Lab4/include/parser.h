#ifndef PARSER_H
#define PARSER_H

#include "measurement.h"

#include <string>

class Parser {
public:
    PressureMeasurement parse_line(const std::string& line) const;
};

#endif // PARSER_H
