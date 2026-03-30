#ifndef FILE_READER_H
#define FILE_READER_H

#include <cstddef>
#include <string>
#include <vector>

struct FileLine {
    size_t number = 0;
    std::string text;
};

class FileReader {
public:
    std::vector<FileLine> read_lines(const std::string& filename) const;
};

#endif // FILE_READER_H
