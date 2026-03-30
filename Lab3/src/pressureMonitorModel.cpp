#include "pressureMonitorModel.h"

#include "exceptions.h"

#include <fstream>
#include <sstream>
#include <utility>

PressureMonitorModel::PressureMonitorModel(std::string log_file_path)
    : logger_(std::move(log_file_path)) {}

PressureMonitorModel::LoadResult PressureMonitorModel::load_from_file(const std::string& filename) {
    const std::vector<FileLine> lines = file_reader_.read_lines(filename);

    storage_.clear();

    LoadResult result {};
    for (const auto& line : lines) {
        try {
            storage_.add(parser_.parse_line(line.text));
            ++result.loaded_count;
        } catch (const ParseException& exception) {
            ++result.skipped_count;

            std::ostringstream message;
            message << filename << ':' << line.number << ": "
                    << exception.what() << " | line='" << line.text << "'";
            logger_.log_warning(message.str());
        }
    }

    return result;
}

bool PressureMonitorModel::load_from_first_available(const std::vector<std::string>& candidates,
                                                     std::string& loaded_path,
                                                     LoadResult& result) {
    for (const auto& candidate : candidates) {
        try {
            result = load_from_file(candidate);
            loaded_path = candidate;
            return true;
        } catch (const FileReadException&) {
            continue;
        }
    }

    return false;
}

void PressureMonitorModel::save_to_file(const std::string& filename) const {
    std::ofstream output(filename);
    if (!output.is_open()) {
        throw FileWriteException("Failed to open file for writing: " + filename);
    }

    for (const auto& measurement : storage_.get_all()) {
        output << measurement.to_file_string() << '\n';
    }

    if (!output.good()) {
        throw FileWriteException("Write failure while saving file: " + filename);
    }
}

void PressureMonitorModel::add_measurement(const std::string& date_str, double altitude, int value) {
    storage_.add(PressureMeasurement(date_str, altitude, value));
}

bool PressureMonitorModel::remove_measurement(size_t index) {
    return storage_.remove_at(index);
}

void PressureMonitorModel::clear() {
    storage_.clear();
}

const std::vector<PressureMeasurement>& PressureMonitorModel::measurements() const {
    return storage_.get_all();
}

size_t PressureMonitorModel::size() const {
    return storage_.size();
}

bool PressureMonitorModel::is_empty() const {
    return storage_.is_empty();
}

const std::string& PressureMonitorModel::log_file_path() const {
    return logger_.log_file_path();
}
