#include "fileReader.h"

#include "exceptions.h"

#include <fstream>

std::vector<FileLine> FileReader::read_lines(const std::string& filename) const {
    std::ifstream input(filename);
    if (!input.is_open()) {
        throw FileReadException("Failed to open file: " + filename);
    }

    std::vector<FileLine> lines;
    std::string line;
    size_t line_number = 0;

    while (std::getline(input, line)) {
        ++line_number;
        lines.push_back(FileLine{line_number, line});
    }

    if (input.bad()) {
        throw FileReadException("Read failure while processing file: " + filename);
    }

    return lines;
}
