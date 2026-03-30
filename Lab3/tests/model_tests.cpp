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
    const auto path = std::filesystem::temp_directory_path() / "pressure_monitor_lab3_tests";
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

} // namespace

int main() {
    const std::vector<std::pair<std::string, std::function<void()>>> tests = {
        {"load_skips_invalid_lines_and_logs", test_load_skips_invalid_lines_and_logs},
        {"validation_when_adding_measurements", test_validation_when_adding_measurements},
        {"save_and_reload_roundtrip", test_save_and_reload_roundtrip},
        {"missing_file_throws", test_missing_file_throws},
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
