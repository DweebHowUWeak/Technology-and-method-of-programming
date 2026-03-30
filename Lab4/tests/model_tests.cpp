#include "exceptions.h"
#include "pressureMonitorModel.h"

#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

void expect_true(bool condition, const std::string& message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

template <typename ExceptionType, typename Callable>
void expect_throw(Callable&& callable, const std::string& message) {
    bool thrown = false;

    try {
        callable();
    } catch (const ExceptionType&) {
        thrown = true;
    }

    if (!thrown) {
        throw std::runtime_error(message);
    }
}

std::filesystem::path tests_temp_dir() {
    const auto path = std::filesystem::temp_directory_path() / "pressure_monitor_lab4_tests";
    std::filesystem::create_directories(path);
    return path;
}

void write_text_file(const std::filesystem::path& path, const std::string& content) {
    std::ofstream output(path);
    if (!output.is_open()) {
        throw std::runtime_error("Cannot create file: " + path.string());
    }

    output << content;
}

std::string read_text_file(const std::filesystem::path& path) {
    std::ifstream input(path);
    if (!input.is_open()) {
        throw std::runtime_error("Cannot read file: " + path.string());
    }

    return std::string(
        std::istreambuf_iterator<char>(input),
        std::istreambuf_iterator<char>()
    );
}

void test_load_skips_invalid_lines_and_logs() {
    const auto data_file = tests_temp_dir() / "mixed_input.txt";
    const auto log_file = tests_temp_dir() / "mixed_input.log";

    std::filesystem::remove(log_file);

    write_text_file(data_file,
                    "2025.03.15 120.5 755\n"
                    "invalid line\n"
                    "2025.13.15 100 700\n"
                    "\n"
                    "2024.02.29 50 730\n"
                    "2024.02.30 50 730\n");

    PressureMonitorModel model(log_file.string());
    const auto result = model.load_from_file(data_file.string());

    expect_true(result.loaded_count == 2, "Expected 2 valid records");
    expect_true(result.skipped_count == 4, "Expected 4 skipped records");
    expect_true(model.size() == 2, "Model must contain exactly valid records only");

    const auto& items = model.measurements();
    expect_true(items[0].get_date().to_string() == "2025.03.15", "First valid record mismatch");
    expect_true(items[1].get_date().to_string() == "2024.02.29", "Second valid record mismatch");

    const std::string log_content = read_text_file(log_file);
    expect_true(log_content.find(":2:") != std::string::npos, "Log must contain line 2 details");
    expect_true(log_content.find(":3:") != std::string::npos, "Log must contain line 3 details");
    expect_true(log_content.find(":4:") != std::string::npos, "Log must contain line 4 details");
    expect_true(log_content.find(":6:") != std::string::npos, "Log must contain line 6 details");
}

void test_validation_when_adding_measurements() {
    const auto log_file = tests_temp_dir() / "validation.log";
    PressureMonitorModel model(log_file.string());

    model.add_measurement("2025.01.01", 120.5, 760);
    expect_true(model.size() == 1, "Valid record must be added");

    expect_throw<ValidationException>(
        [&model]() {
            model.add_measurement("2025.13.01", 100.0, 700);
        },
        "Invalid month must throw ValidationException"
    );

    expect_throw<ValidationException>(
        [&model]() {
            model.add_measurement("2024.02.30", 100.0, 700);
        },
        "Invalid day must throw ValidationException"
    );

    expect_throw<ValidationException>(
        [&model]() {
            model.add_measurement("2025.01.01", 100.0, 0);
        },
        "Non-positive pressure must throw ValidationException"
    );
}

void test_save_and_reload_roundtrip() {
    const auto output_file = tests_temp_dir() / "roundtrip.txt";
    const auto first_log = tests_temp_dir() / "roundtrip_first.log";
    const auto second_log = tests_temp_dir() / "roundtrip_second.log";

    PressureMonitorModel first_model(first_log.string());
    first_model.add_measurement("2025.03.15", 120.5, 755);
    first_model.add_measurement("2025.03.16", 850.3, 741);
    first_model.save_to_file(output_file.string());

    PressureMonitorModel second_model(second_log.string());
    const auto load_result = second_model.load_from_file(output_file.string());

    expect_true(load_result.loaded_count == 2, "Roundtrip must load 2 records");
    expect_true(load_result.skipped_count == 0, "Roundtrip must not skip valid lines");
    expect_true(second_model.size() == 2, "Roundtrip model size mismatch");

    const auto& items = second_model.measurements();
    expect_true(items[0].get_value() == 755, "First pressure mismatch after roundtrip");
    expect_true(items[1].get_altitude() == 850.3, "Second altitude mismatch after roundtrip");
}

void test_missing_file_throws() {
    const auto missing_file = tests_temp_dir() / "definitely_missing.txt";
    const auto log_file = tests_temp_dir() / "missing.log";

    std::filesystem::remove(missing_file);

    PressureMonitorModel model(log_file.string());
    expect_throw<FileReadException>(
        [&model, &missing_file]() {
            model.load_from_file(missing_file.string());
        },
        "Missing file must throw FileReadException"
    );
}

void test_load_from_first_available_uses_fallback() {
    const auto first_missing = tests_temp_dir() / "first_missing.txt";
    const auto second_available = tests_temp_dir() / "second_available.txt";
    const auto log_file = tests_temp_dir() / "fallback.log";

    std::filesystem::remove(first_missing);
    write_text_file(second_available, "2025.03.10 100 750\n");

    PressureMonitorModel model(log_file.string());

    std::string loaded_path;
    PressureMonitorModel::LoadResult result {};
    const bool loaded = model.load_from_first_available(
        {first_missing.string(), second_available.string()},
        loaded_path,
        result
    );

    expect_true(loaded, "Expected fallback loading to succeed");
    expect_true(loaded_path == second_available.string(), "Loaded path must match the second candidate");
    expect_true(result.loaded_count == 1, "Fallback loading must read one record");
    expect_true(result.skipped_count == 0, "Fallback loading must not skip valid rows");
    expect_true(model.size() == 1, "Model size after fallback loading must be 1");
}

void test_apply_commands_add_rem_save() {
    const auto commands_file = tests_temp_dir() / "commands_basic.txt";
    const auto saved_file = tests_temp_dir() / "saved_after_commands.txt";
    const auto log_file = tests_temp_dir() / "commands_basic.log";

    std::filesystem::remove(log_file);
    std::filesystem::remove(saved_file);

    write_text_file(commands_file,
                    "# apply changes\n"
                    "ADD 2025.03.12,30.0,750\n"
                    "REM pressure < 745\n"
                    "SAVE " + saved_file.string() + "\n");

    PressureMonitorModel model(log_file.string());
    model.add_measurement("2025.03.10", 10.0, 740);
    model.add_measurement("2025.03.11", 20.0, 760);

    const auto result = model.apply_commands_from_file(commands_file.string());

    expect_true(result.total_commands == 3, "Expected three processed commands");
    expect_true(result.applied_commands == 3, "All commands must be applied");
    expect_true(result.failed_commands == 0, "No command should fail");
    expect_true(result.added_count == 1, "Expected one ADD command");
    expect_true(result.removed_count == 1, "Expected one record removed by REM");
    expect_true(result.save_count == 1, "Expected one SAVE command");
    expect_true(model.size() == 2, "Two records must remain after REM");

    const auto& items = model.measurements();
    expect_true(items[0].get_date().to_string() == "2025.03.11", "First remaining record mismatch");
    expect_true(items[1].get_date().to_string() == "2025.03.12", "Second remaining record mismatch");

    const std::string saved_content = read_text_file(saved_file);
    expect_true(saved_content.find("2025.03.11 20") != std::string::npos, "Saved file must contain second source row");
    expect_true(saved_content.find("2025.03.12 30") != std::string::npos, "Saved file must contain added row");
}

void test_apply_commands_rem_with_date_and_value_fields() {
    const auto commands_file = tests_temp_dir() / "commands_date_value.txt";
    const auto log_file = tests_temp_dir() / "commands_date_value.log";

    std::filesystem::remove(log_file);

    write_text_file(commands_file,
                    "REM date>=2025.01.02\n"
                    "REM value=700\n");

    PressureMonitorModel model(log_file.string());
    model.add_measurement("2025.01.01", 10.0, 700);
    model.add_measurement("2025.01.02", 20.0, 710);
    model.add_measurement("2025.01.03", 30.0, 720);

    const auto result = model.apply_commands_from_file(commands_file.string());

    expect_true(result.total_commands == 2, "Expected two commands");
    expect_true(result.applied_commands == 2, "Date/value REM commands must succeed");
    expect_true(result.failed_commands == 0, "No errors are expected");
    expect_true(result.removed_count == 3, "All records must be removed");
    expect_true(model.is_empty(), "Model must become empty");
}

void test_apply_commands_logs_errors_and_continues() {
    const auto commands_file = tests_temp_dir() / "commands_with_errors.txt";
    const auto missing_save_file = tests_temp_dir() / "missing_dir" / "out.txt";
    const auto log_file = tests_temp_dir() / "commands_errors.log";

    std::filesystem::remove(log_file);
    std::filesystem::remove_all(missing_save_file.parent_path());

    write_text_file(commands_file,
                    "ADD 2025.03.01,100.0,750\n"
                    "ADD 2025.99.01,10,700\n"
                    "REM unknown=1\n"
                    "SAVE " + missing_save_file.string() + "\n"
                    "REM altitude>=100\n"
                    "ADD 2025.03.02,50,730\n");

    PressureMonitorModel model(log_file.string());
    const auto result = model.apply_commands_from_file(commands_file.string());

    expect_true(result.total_commands == 6, "Expected six commands");
    expect_true(result.applied_commands == 3, "Only three commands should succeed");
    expect_true(result.failed_commands == 3, "Three commands should fail");
    expect_true(result.added_count == 2, "Two ADD commands should succeed");
    expect_true(result.removed_count == 1, "One measurement should be removed");
    expect_true(result.save_count == 0, "SAVE must fail for missing directory");
    expect_true(model.size() == 1, "One measurement must remain");
    expect_true(model.measurements()[0].get_date().to_string() == "2025.03.02", "Remaining row mismatch");

    const std::string log_content = read_text_file(log_file);
    expect_true(log_content.find(":2:") != std::string::npos, "Log must contain failed ADD line");
    expect_true(log_content.find(":3:") != std::string::npos, "Log must contain failed REM line");
    expect_true(log_content.find(":4:") != std::string::npos, "Log must contain failed SAVE line");
}

void test_apply_commands_missing_file_throws() {
    const auto missing_file = tests_temp_dir() / "missing_commands.txt";
    const auto log_file = tests_temp_dir() / "missing_commands.log";

    std::filesystem::remove(missing_file);

    PressureMonitorModel model(log_file.string());
    expect_throw<FileReadException>(
        [&model, &missing_file]() {
            model.apply_commands_from_file(missing_file.string());
        },
        "Missing commands file must throw FileReadException"
    );
}

} // namespace

int main() {
    const std::vector<std::pair<std::string, std::function<void()>>> tests = {
        {"load_skips_invalid_lines_and_logs", test_load_skips_invalid_lines_and_logs},
        {"validation_when_adding_measurements", test_validation_when_adding_measurements},
        {"save_and_reload_roundtrip", test_save_and_reload_roundtrip},
        {"missing_file_throws", test_missing_file_throws},
        {"load_from_first_available_uses_fallback", test_load_from_first_available_uses_fallback},
        {"apply_commands_add_rem_save", test_apply_commands_add_rem_save},
        {"apply_commands_rem_with_date_and_value_fields", test_apply_commands_rem_with_date_and_value_fields},
        {"apply_commands_logs_errors_and_continues", test_apply_commands_logs_errors_and_continues},
        {"apply_commands_missing_file_throws", test_apply_commands_missing_file_throws},
    };

    int failed = 0;

    for (const auto& test : tests) {
        try {
            test.second();
            std::cout << "[PASS] " << test.first << "\n";
        } catch (const std::exception& exception) {
            ++failed;
            std::cout << "[FAIL] " << test.first << ": " << exception.what() << "\n";
        }
    }

    if (failed > 0) {
        std::cout << "\nTotal failed: " << failed << "\n";
        return 1;
    }

    std::cout << "\nAll model tests passed.\n";
    return 0;
}
