#ifndef PRESSURE_MONITOR_MODEL_H
#define PRESSURE_MONITOR_MODEL_H

#include "fileReader.h"
#include "logger.h"
#include "parser.h"
#include "storage.h"

#include <cstddef>
#include <string>
#include <vector>

class PressureMonitorModel {
public:
    struct LoadResult {
        size_t loaded_count = 0;
        size_t skipped_count = 0;
    };

    struct CommandBatchResult {
        size_t total_commands = 0;
        size_t applied_commands = 0;
        size_t failed_commands = 0;
        size_t added_count = 0;
        size_t removed_count = 0;
        size_t save_count = 0;
    };

    explicit PressureMonitorModel(std::string log_file_path = "invalid_lines.log");

    LoadResult load_from_file(const std::string& filename);
    bool load_from_first_available(const std::vector<std::string>& candidates,
                                   std::string& loaded_path,
                                   LoadResult& result);

    void save_to_file(const std::string& filename) const;
    CommandBatchResult apply_commands_from_file(const std::string& filename);

    void add_measurement(const std::string& date_str, double altitude, int value);
    bool remove_measurement(size_t index);
    void clear();

    const std::vector<PressureMeasurement>& measurements() const;
    size_t size() const;
    bool is_empty() const;

    const std::string& log_file_path() const;

private:
    Storage storage_;
    FileReader file_reader_;
    Parser parser_;
    Logger logger_;
};

#endif // PRESSURE_MONITOR_MODEL_H
