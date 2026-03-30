#include "cliView.h"

#include "exceptions.h"

#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

namespace {

double parse_double_strict(const std::string& text) {
    size_t consumed = 0;
    const double value = std::stod(text, &consumed);
    if (consumed != text.size()) {
        throw ParseException("Altitude must be a numeric value");
    }

    return value;
}

int parse_int_strict(const std::string& text) {
    size_t consumed = 0;
    const int value = std::stoi(text, &consumed);
    if (consumed != text.size()) {
        throw ParseException("Pressure must be an integer value");
    }

    return value;
}

} // namespace

CliView::CliView(PressureMonitorModel& model)
    : model_(model) {}

void CliView::clear_screen() const {
#ifdef _WIN32
    std::system("cls");
#else
    std::system("clear");
#endif
}

void CliView::wait_for_enter() const {
    std::cout << "\nНажмите Enter для продолжения...";
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    std::cin.get();
}

void CliView::display_table() const {
    clear_screen();

    std::cout << "╔════════════════════════════════════════════════╗\n";
    std::cout << "║              ИЗМЕРЕНИЯ ДАВЛЕНИЯ               ║\n";
    std::cout << "╠══════╦════════════╦════════════╦═══════════════╣\n";
    std::cout << "║  №   ║    Дата    ║  Высота(м) ║ Давление(мм)  ║\n";
    std::cout << "╠══════╬════════════╬════════════╬═══════════════╣\n";

    if (model_.is_empty()) {
        std::cout << "║                   Нет данных                  ║\n";
    } else {
        const auto& items = model_.measurements();
        for (size_t i = 0; i < items.size(); ++i) {
            const auto& item = items[i];
            std::cout << "║ " << std::setw(4) << (i + 1) << " ║ "
                      << item.get_date().to_string() << " ║ "
                      << std::setw(10) << std::fixed << std::setprecision(1) << item.get_altitude() << " ║ "
                      << std::setw(13) << item.get_value() << " ║\n";
        }
    }

    std::cout << "╚══════╩════════════╩════════════╩═══════════════╝\n";
}

int CliView::show_menu() const {
    std::cout << "\nМЕНЮ:\n";
    std::cout << "1. Показать все измерения\n";
    std::cout << "2. Добавить измерение\n";
    std::cout << "3. Удалить измерение\n";
    std::cout << "4. Загрузить из файла\n";
    std::cout << "5. Сохранить в файл\n";
    std::cout << "0. Выход\n";
    std::cout << "Выберите действие: ";

    int choice = -1;
    std::cin >> choice;

    if (std::cin.fail()) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return -1;
    }

    return choice;
}

void CliView::add_measurement() {
    clear_screen();
    std::cout << "=== ДОБАВЛЕНИЕ НОВОГО ИЗМЕРЕНИЯ ===\n\n";

    std::string date_str;
    std::string altitude_str;
    std::string pressure_str;

    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

    std::cout << "Введите дату (ГГГГ.ММ.ДД): ";
    std::getline(std::cin, date_str);

    std::cout << "Введите высоту (м): ";
    std::getline(std::cin, altitude_str);

    std::cout << "Введите давление (мм рт.ст.): ";
    std::getline(std::cin, pressure_str);

    try {
        const double altitude = parse_double_strict(altitude_str);
        const int pressure = parse_int_strict(pressure_str);
        model_.add_measurement(date_str, altitude, pressure);
        std::cout << "\nИзмерение успешно добавлено.\n";
    } catch (const std::exception& exception) {
        std::cout << "\nОшибка: " << exception.what() << "\n";
    }

    wait_for_enter();
}

void CliView::remove_measurement() {
    display_table();

    if (model_.is_empty()) {
        wait_for_enter();
        return;
    }

    std::cout << "\nВведите номер измерения для удаления (0 - отмена): ";

    size_t index = 0;
    std::cin >> index;

    if (std::cin.fail()) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "\nНеверный ввод.\n";
        wait_for_enter();
        return;
    }

    if (index == 0) {
        return;
    }

    if (model_.remove_measurement(index - 1)) {
        std::cout << "\nИзмерение удалено.\n";
    } else {
        std::cout << "\nНеверный номер.\n";
    }

    wait_for_enter();
}

void CliView::load_from_file() {
    clear_screen();
    std::cout << "=== ЗАГРУЗКА ИЗ ФАЙЛА ===\n\n";

    std::string filename;
    std::cout << "Введите имя файла (по умолчанию 'data/measurements.txt'): ";

    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    std::getline(std::cin, filename);

    if (filename.empty()) {
        filename = "data/measurements.txt";
    }

    try {
        const auto result = model_.load_from_file(filename);

        std::cout << "\nЗагружено " << result.loaded_count
                  << " записей из файла " << filename << "\n";

        if (result.skipped_count > 0) {
            std::cout << "Пропущено " << result.skipped_count
                      << " некорректных строк. Подробности: "
                      << model_.log_file_path() << "\n";
        }
    } catch (const std::exception& exception) {
        std::cout << "\nОшибка загрузки: " << exception.what() << "\n";
    }

    wait_for_enter();
}

void CliView::save_to_file() const {
    clear_screen();
    std::cout << "=== СОХРАНЕНИЕ В ФАЙЛ ===\n\n";

    if (model_.is_empty()) {
        std::cout << "Нет данных для сохранения.\n";
        wait_for_enter();
        return;
    }

    std::string filename;
    std::cout << "Введите имя файла для сохранения: ";

    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    std::getline(std::cin, filename);

    if (filename.empty()) {
        filename = "data/measurements.txt";
    }

    try {
        model_.save_to_file(filename);
        std::cout << "\nСохранено " << model_.size()
                  << " записей в файл " << filename << "\n";
    } catch (const std::exception& exception) {
        std::cout << "\nОшибка сохранения: " << exception.what() << "\n";
    }

    wait_for_enter();
}

int CliView::run() {
    const std::vector<std::string> startup_candidates = {
        "data/measurements.txt",
        "data.txt",
        "../data/measurements.txt",
        "../data.txt",
    };

    std::string loaded_path;
    PressureMonitorModel::LoadResult startup_result {};
    if (model_.load_from_first_available(startup_candidates, loaded_path, startup_result)) {
        std::cout << "Автозагрузка: " << startup_result.loaded_count
                  << " записей из " << loaded_path << "\n";

        if (startup_result.skipped_count > 0) {
            std::cout << "Пропущено " << startup_result.skipped_count
                      << " некорректных строк. Лог: "
                      << model_.log_file_path() << "\n";
        }
    } else {
        std::cout << "Файл данных не найден. Начинаем с пустого списка.\n";
    }

    wait_for_enter();

    bool running = true;
    while (running) {
        display_table();

        const int choice = show_menu();
        switch (choice) {
            case 1:
                wait_for_enter();
                break;
            case 2:
                add_measurement();
                break;
            case 3:
                remove_measurement();
                break;
            case 4:
                load_from_file();
                break;
            case 5:
                save_to_file();
                break;
            case 0:
                running = false;
                break;
            default:
                std::cout << "\nНеверный выбор.\n";
                wait_for_enter();
                break;
        }
    }

    std::cout << "\nПрограмма завершена.\n";
    return 0;
}
