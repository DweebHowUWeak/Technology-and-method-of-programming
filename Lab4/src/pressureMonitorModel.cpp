#include "pressureMonitorModel.h"

#include "exceptions.h"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace {

std::string trim_copy(const std::string& text) {
    size_t begin = 0;
    while (begin < text.size() && std::isspace(static_cast<unsigned char>(text[begin])) != 0) {
        ++begin;
    }

    size_t end = text.size();
    while (end > begin && std::isspace(static_cast<unsigned char>(text[end - 1])) != 0) {
        --end;
    }

    return text.substr(begin, end - begin);
}

std::string to_upper_copy(const std::string& text) {
    std::string result = text;
    std::transform(result.begin(), result.end(), result.begin(), [](unsigned char ch) {
        return static_cast<char>(std::toupper(ch));
    });
    return result;
}

double parse_double_strict(const std::string& text, const std::string& field_name) {
    size_t consumed = 0;

    try {
        const double value = std::stod(text, &consumed);
        if (consumed != text.size()) {
            throw ParseException(field_name + " must be a valid number");
        }
        return value;
    } catch (const std::invalid_argument&) {
        throw ParseException(field_name + " must be a valid number");
    } catch (const std::out_of_range&) {
        throw ParseException(field_name + " is out of range");
    }
}

int parse_int_strict(const std::string& text, const std::string& field_name) {
    size_t consumed = 0;

    try {
        const int value = std::stoi(text, &consumed);
        if (consumed != text.size()) {
            throw ParseException(field_name + " must be a valid integer");
        }
        return value;
    } catch (const std::invalid_argument&) {
        throw ParseException(field_name + " must be a valid integer");
    } catch (const std::out_of_range&) {
        throw ParseException(field_name + " is out of range");
    }
}

PressureMeasurement parse_add_argument(const std::string& argument) {
    std::vector<std::string> parts;
    size_t start = 0;

    while (start <= argument.size()) {
        const size_t separator = argument.find(',', start);
        if (separator == std::string::npos) {
            parts.push_back(trim_copy(argument.substr(start)));
            break;
        }

        parts.push_back(trim_copy(argument.substr(start, separator - start)));
        start = separator + 1;
    }

    if (parts.size() != 3) {
        throw ParseException("ADD expects CSV object: <date>,<altitude>,<pressure>");
    }

    if (parts[0].empty()) {
        throw ParseException("ADD date field is empty");
    }

    try {
        return PressureMeasurement(parts[0],
                                   parse_double_strict(parts[1], "Altitude"),
                                   parse_int_strict(parts[2], "Pressure"));
    } catch (const ValidationException& exception) {
        throw ParseException(std::string("ADD contains invalid measurement: ") + exception.what());
    }
}

struct RemoveCondition {
    enum class Field {
        Date,
        Altitude,
        Pressure
    };

    enum class Operator {
        Equal,
        NotEqual,
        Less,
        Greater,
        LessOrEqual,
        GreaterOrEqual
    };

    Field field = Field::Date;
    Operator op = Operator::Equal;
    std::string date_value;
    double altitude_value = 0.0;
    int pressure_value = 0;
};

template <typename T>
bool compare_values(const T& left, const T& right, RemoveCondition::Operator op) {
    switch (op) {
        case RemoveCondition::Operator::Equal:
            return left == right;
        case RemoveCondition::Operator::NotEqual:
            return left != right;
        case RemoveCondition::Operator::Less:
            return left < right;
        case RemoveCondition::Operator::Greater:
            return left > right;
        case RemoveCondition::Operator::LessOrEqual:
            return left <= right;
        case RemoveCondition::Operator::GreaterOrEqual:
            return left >= right;
    }

    return false;
}

RemoveCondition::Operator parse_remove_operator(const std::string& token) {
    if (token == "==" || token == "=") {
        return RemoveCondition::Operator::Equal;
    }

    if (token == "!=") {
        return RemoveCondition::Operator::NotEqual;
    }

    if (token == "<") {
        return RemoveCondition::Operator::Less;
    }

    if (token == ">") {
        return RemoveCondition::Operator::Greater;
    }

    if (token == "<=") {
        return RemoveCondition::Operator::LessOrEqual;
    }

    if (token == ">=") {
        return RemoveCondition::Operator::GreaterOrEqual;
    }

    throw ParseException("REM uses unsupported operator");
}

RemoveCondition parse_remove_condition(const std::string& argument) {
    static const std::vector<std::string> operators = {"<=", ">=", "==", "!=", "=", "<", ">"};

    const std::string condition = trim_copy(argument);
    size_t operator_pos = std::string::npos;
    std::string operator_token;

    for (const auto& candidate : operators) {
        const size_t pos = condition.find(candidate);
        if (pos == std::string::npos) {
            continue;
        }

        if (operator_pos == std::string::npos || pos < operator_pos) {
            operator_pos = pos;
            operator_token = candidate;
        }
    }

    if (operator_pos == std::string::npos) {
        throw ParseException("REM expects condition: <field><op><value>");
    }

    const std::string field_name = trim_copy(condition.substr(0, operator_pos));
    const std::string value_text = trim_copy(condition.substr(operator_pos + operator_token.size()));

    if (field_name.empty() || value_text.empty()) {
        throw ParseException("REM condition must contain both field and value");
    }

    RemoveCondition condition_result {};
    condition_result.op = parse_remove_operator(operator_token);

    const std::string normalized_field = to_upper_copy(field_name);
    if (normalized_field == "DATE") {
        condition_result.field = RemoveCondition::Field::Date;
        try {
            condition_result.date_value = Date(value_text).to_string();
        } catch (const ValidationException& exception) {
            throw ParseException(std::string("REM date condition is invalid: ") + exception.what());
        }
        return condition_result;
    }

    if (normalized_field == "ALTITUDE") {
        condition_result.field = RemoveCondition::Field::Altitude;
        condition_result.altitude_value = parse_double_strict(value_text, "REM altitude value");
        return condition_result;
    }

    if (normalized_field == "PRESSURE" || normalized_field == "VALUE") {
        condition_result.field = RemoveCondition::Field::Pressure;
        condition_result.pressure_value = parse_int_strict(value_text, "REM pressure value");
        return condition_result;
    }

    throw ParseException("REM supports only fields: date, altitude, pressure");
}

bool matches_remove_condition(const PressureMeasurement& measurement, const RemoveCondition& condition) {
    switch (condition.field) {
        case RemoveCondition::Field::Date:
            return compare_values(measurement.get_date().to_string(), condition.date_value, condition.op);
        case RemoveCondition::Field::Altitude:
            return compare_values(measurement.get_altitude(), condition.altitude_value, condition.op);
        case RemoveCondition::Field::Pressure:
            return compare_values(measurement.get_value(), condition.pressure_value, condition.op);
    }

    return false;
}

} // namespace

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

PressureMonitorModel::CommandBatchResult
PressureMonitorModel::apply_commands_from_file(const std::string& filename) {
    const std::vector<FileLine> lines = file_reader_.read_lines(filename);

    CommandBatchResult result {};
    for (const auto& line : lines) {
        const std::string trimmed_line = trim_copy(line.text);
        if (trimmed_line.empty() || (!trimmed_line.empty() && trimmed_line[0] == '#')) {
            continue;
        }

        ++result.total_commands;

        try {
            std::istringstream line_stream(trimmed_line);
            std::string command;
            line_stream >> command;

            std::string argument;
            std::getline(line_stream, argument);
            argument = trim_copy(argument);

            if (argument.empty()) {
                throw ParseException("Command argument is missing");
            }

            const std::string normalized_command = to_upper_copy(command);
            if (normalized_command == "ADD") {
                storage_.add(parse_add_argument(argument));
                ++result.added_count;
            } else if (normalized_command == "REM") {
                const RemoveCondition condition = parse_remove_condition(argument);
                result.removed_count += storage_.remove_if([&condition](const PressureMeasurement& measurement) {
                    return matches_remove_condition(measurement, condition);
                });
            } else if (normalized_command == "SAVE") {
                save_to_file(argument);
                ++result.save_count;
            } else {
                throw ParseException("Unknown command: " + command);
            }

            ++result.applied_commands;
        } catch (const std::exception& exception) {
            ++result.failed_commands;

            std::ostringstream message;
            message << filename << ':' << line.number << ": "
                    << exception.what() << " | line='" << line.text << "'";
            logger_.log_warning(message.str());
        }
    }

    return result;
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
