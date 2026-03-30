#include <QApplication>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QString>
#include <QStringList>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>
#include <QWidget>

#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

#ifdef PM_HAS_X11
#include <X11/Xlib.h>
#endif

#include "fileReader.h"
#include "parser.h"
#include "storage.h"

namespace {

bool has_non_empty_env(const char* name) {
    const char* value = std::getenv(name);
    return value != nullptr && *value != '\0';
}

bool read_measurements_from_file(const std::string& filename, std::vector<PressureMeasurement>& out) {
    std::ifstream check(filename);
    if (!check.is_open()) {
        return false;
    }

    FileReader reader;
    Parser parser;
    out = parser.parse_lines(reader.read_lines(filename));
    return true;
}

bool load_into_storage(Storage& storage, const std::string& filename, size_t& count_out) {
    std::vector<PressureMeasurement> measurements;
    if (!read_measurements_from_file(filename, measurements)) {
        return false;
    }

    storage.clear();
    for (const auto& measurement : measurements) {
        storage.add(measurement);
    }

    count_out = measurements.size();
    return true;
}

bool save_storage_to_file(const Storage& storage, const std::string& filename) {
    std::ofstream file(filename);
    if (!file.is_open()) {
        return false;
    }

    for (const auto& measurement : storage.get_all()) {
        file << measurement.to_file_string() << "\n";
    }

    return true;
}

bool startup_load(Storage& storage, std::string& loaded_path, size_t& loaded_count) {
    const std::vector<std::string> candidates = {
        "data/measurements.txt",
        "data.txt",
        "../data/measurements.txt",
        "../data.txt",
    };

    for (const auto& path : candidates) {
        if (load_into_storage(storage, path, loaded_count)) {
            loaded_path = path;
            return true;
        }
    }

    return false;
}

class PressureMonitorWindow : public QWidget {
public:
    PressureMonitorWindow() {
        setWindowTitle(QStringLiteral("PressureMonitor (Qt)"));
        resize(980, 620);

        auto* root = new QVBoxLayout(this);

        auto* top_bar = new QHBoxLayout();
        auto* load_btn = new QPushButton(QStringLiteral("Загрузить"), this);
        auto* save_btn = new QPushButton(QStringLiteral("Сохранить"), this);
        auto* add_btn = new QPushButton(QStringLiteral("Добавить"), this);
        auto* remove_btn = new QPushButton(QStringLiteral("Удалить"), this);
        auto* exit_btn = new QPushButton(QStringLiteral("Выход"), this);

        top_bar->addWidget(load_btn);
        top_bar->addWidget(save_btn);
        top_bar->addWidget(add_btn);
        top_bar->addWidget(remove_btn);
        top_bar->addStretch();
        top_bar->addWidget(exit_btn);

        table_ = new QTableWidget(this);
        table_->setColumnCount(4);
        table_->setHorizontalHeaderLabels(
            QStringList() << QStringLiteral("№")
                          << QStringLiteral("Дата")
                          << QStringLiteral("Высота (м)")
                          << QStringLiteral("Давление (мм)")
        );
        table_->setSelectionBehavior(QAbstractItemView::SelectRows);
        table_->setSelectionMode(QAbstractItemView::SingleSelection);
        table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
        table_->verticalHeader()->setVisible(false);
        table_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
        table_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
        table_->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
        table_->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Stretch);

        status_label_ = new QLabel(QStringLiteral("Готово"), this);
        status_label_->setMinimumHeight(28);

        root->addLayout(top_bar);
        root->addWidget(table_);
        root->addWidget(status_label_);

        connect(load_btn, &QPushButton::clicked, this, [this]() { on_load(); });
        connect(save_btn, &QPushButton::clicked, this, [this]() { on_save(); });
        connect(add_btn, &QPushButton::clicked, this, [this]() { on_add(); });
        connect(remove_btn, &QPushButton::clicked, this, [this]() { on_remove(); });
        connect(exit_btn, &QPushButton::clicked, this, [this]() { close(); });

        std::string loaded_path;
        size_t loaded_count = 0;
        if (startup_load(storage_, loaded_path, loaded_count)) {
            set_status(
                QStringLiteral("Автозагрузка: %1 записей из %2")
                    .arg(static_cast<qulonglong>(loaded_count))
                    .arg(QString::fromStdString(loaded_path))
            );
        } else {
            set_status(QStringLiteral("Файл данных не найден. Можно загрузить вручную."));
        }

        refresh_table();
    }

private:
    Storage storage_;
    QTableWidget* table_ = nullptr;
    QLabel* status_label_ = nullptr;

    void set_status(const QString& text) {
        status_label_->setText(text);
    }

    void refresh_table() {
        table_->setRowCount(static_cast<int>(storage_.size()));

        const auto& measurements = storage_.get_all();
        for (int row = 0; row < static_cast<int>(measurements.size()); ++row) {
            const auto& measurement = measurements[static_cast<size_t>(row)];

            table_->setItem(row, 0, new QTableWidgetItem(QString::number(row + 1)));
            table_->setItem(row, 1, new QTableWidgetItem(QString::fromStdString(measurement.get_date().to_string())));
            table_->setItem(row, 2, new QTableWidgetItem(QString::number(measurement.get_altitude(), 'f', 1)));
            table_->setItem(row, 3, new QTableWidgetItem(QString::number(measurement.get_value())));
        }
    }

    void on_load() {
        const QString selected = QFileDialog::getOpenFileName(
            this,
            QStringLiteral("Выберите файл с измерениями"),
            QStringLiteral("data/measurements.txt"),
            QStringLiteral("Текстовые файлы (*.txt);;Все файлы (*)")
        );

        if (selected.isEmpty()) {
            set_status(QStringLiteral("Загрузка отменена"));
            return;
        }

        size_t count = 0;
        const std::string filename = selected.toStdString();
        if (!load_into_storage(storage_, filename, count)) {
            QMessageBox::warning(this, QStringLiteral("Ошибка"), QStringLiteral("Не удалось загрузить данные из файла."));
            set_status(QStringLiteral("Ошибка загрузки: %1").arg(selected));
            return;
        }

        refresh_table();
        set_status(
            QStringLiteral("Загружено %1 записей из %2")
                .arg(static_cast<qulonglong>(count))
                .arg(selected)
        );
    }

    void on_save() {
        if (storage_.is_empty()) {
            QMessageBox::information(this, QStringLiteral("Сохранение"), QStringLiteral("Нет данных для сохранения."));
            set_status(QStringLiteral("Сохранение отменено: нет данных"));
            return;
        }

        const QString selected = QFileDialog::getSaveFileName(
            this,
            QStringLiteral("Сохранить измерения"),
            QStringLiteral("data/measurements.txt"),
            QStringLiteral("Текстовые файлы (*.txt);;Все файлы (*)")
        );

        if (selected.isEmpty()) {
            set_status(QStringLiteral("Сохранение отменено"));
            return;
        }

        const std::string filename = selected.toStdString();
        if (!save_storage_to_file(storage_, filename)) {
            QMessageBox::warning(this, QStringLiteral("Ошибка"), QStringLiteral("Не удалось сохранить файл."));
            set_status(QStringLiteral("Ошибка сохранения: %1").arg(selected));
            return;
        }

        set_status(
            QStringLiteral("Сохранено %1 записей в %2")
                .arg(static_cast<qulonglong>(storage_.size()))
                .arg(selected)
        );
    }

    void on_add() {
        QDialog dialog(this);
        dialog.setWindowTitle(QStringLiteral("Добавить измерение"));

        auto* layout = new QFormLayout(&dialog);

        auto* date_edit = new QLineEdit(&dialog);
        date_edit->setPlaceholderText(QStringLiteral("ГГГГ.ММ.ДД"));

        auto* altitude_edit = new QLineEdit(&dialog);
        altitude_edit->setPlaceholderText(QStringLiteral("Например: 120.5"));

        auto* pressure_edit = new QLineEdit(&dialog);
        pressure_edit->setPlaceholderText(QStringLiteral("Например: 755"));

        layout->addRow(QStringLiteral("Дата"), date_edit);
        layout->addRow(QStringLiteral("Высота (м)"), altitude_edit);
        layout->addRow(QStringLiteral("Давление (мм)"), pressure_edit);

        auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
        layout->addWidget(buttons);

        QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
        QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

        if (dialog.exec() != QDialog::Accepted) {
            set_status(QStringLiteral("Добавление отменено"));
            return;
        }

        try {
            const std::string date = date_edit->text().toStdString();
            const double altitude = std::stod(altitude_edit->text().toStdString());
            const int pressure = std::stoi(pressure_edit->text().toStdString());

            storage_.add(PressureMeasurement(date, altitude, pressure));
            refresh_table();
            set_status(QStringLiteral("Измерение добавлено"));
        } catch (const std::exception&) {
            QMessageBox::warning(this, QStringLiteral("Ошибка"), QStringLiteral("Неверный формат данных."));
            set_status(QStringLiteral("Ошибка добавления: неверный ввод"));
        }
    }

    void on_remove() {
        if (storage_.is_empty()) {
            QMessageBox::information(this, QStringLiteral("Удаление"), QStringLiteral("Нет данных для удаления."));
            set_status(QStringLiteral("Удаление отменено: нет данных"));
            return;
        }

        bool ok = false;
        const int index = QInputDialog::getInt(
            this,
            QStringLiteral("Удалить измерение"),
            QStringLiteral("Введите номер строки:"),
            1,
            1,
            static_cast<int>(storage_.size()),
            1,
            &ok
        );

        if (!ok) {
            set_status(QStringLiteral("Удаление отменено"));
            return;
        }

        if (!storage_.remove_at(static_cast<size_t>(index - 1))) {
            QMessageBox::warning(this, QStringLiteral("Ошибка"), QStringLiteral("Неверный индекс."));
            set_status(QStringLiteral("Ошибка удаления"));
            return;
        }

        refresh_table();
        set_status(QStringLiteral("Измерение удалено"));
    }
};

void clear_screen() {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

void wait_for_enter() {
    std::cout << "\nНажмите Enter для продолжения...";
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    std::cin.get();
}

void display_table_cli(const Storage& storage) {
    clear_screen();

    std::cout << "╔════════════════════════════════════════════════╗\n";
    std::cout << "║              ИЗМЕРЕНИЯ ДАВЛЕНИЯ               ║\n";
    std::cout << "╠══════╦════════════╦════════════╦═══════════════╣\n";
    std::cout << "║  №   ║    Дата    ║  Высота(м) ║ Давление(мм)  ║\n";
    std::cout << "╠══════╬════════════╬════════════╬═══════════════╣\n";

    if (storage.is_empty()) {
        std::cout << "║                   Нет данных                  ║\n";
    } else {
        const auto& measurements = storage.get_all();
        for (size_t i = 0; i < measurements.size(); ++i) {
            const auto& m = measurements[i];
            std::cout << "║ " << std::setw(4) << (i + 1) << " ║ "
                      << m.get_date().to_string() << " ║ "
                      << std::setw(10) << std::fixed << std::setprecision(1) << m.get_altitude() << " ║ "
                      << std::setw(13) << m.get_value() << " ║\n";
        }
    }

    std::cout << "╚══════╩════════════╩════════════╩═══════════════╝\n";
}

int show_menu_cli() {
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

void add_measurement_cli(Storage& storage) {
    clear_screen();
    std::cout << "=== ДОБАВЛЕНИЕ НОВОГО ИЗМЕРЕНИЯ ===\n\n";

    std::string date_str;
    double altitude = 0.0;
    int value = 0;

    std::cout << "Введите дату (ГГГГ.ММ.ДД): ";
    std::cin >> date_str;

    std::cout << "Введите высоту (м): ";
    std::cin >> altitude;

    std::cout << "Введите давление (мм рт.ст.): ";
    std::cin >> value;

    try {
        storage.add(PressureMeasurement(date_str, altitude, value));
        std::cout << "\nИзмерение успешно добавлено.\n";
    } catch (const std::exception& e) {
        std::cout << "\nОшибка при создании измерения: " << e.what() << "\n";
    }

    wait_for_enter();
}

void remove_measurement_cli(Storage& storage) {
    display_table_cli(storage);

    if (storage.is_empty()) {
        wait_for_enter();
        return;
    }

    std::cout << "\nВведите номер измерения для удаления (0 - отмена): ";
    size_t index = 0;
    std::cin >> index;

    if (index == 0) {
        return;
    }

    if (storage.remove_at(index - 1)) {
        std::cout << "\nИзмерение удалено.\n";
    } else {
        std::cout << "\nНеверный номер.\n";
    }

    wait_for_enter();
}

void load_from_file_cli(Storage& storage) {
    clear_screen();
    std::cout << "=== ЗАГРУЗКА ИЗ ФАЙЛА ===\n\n";

    std::string filename;
    std::cout << "Введите имя файла (по умолчанию 'data/measurements.txt'): ";
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    std::getline(std::cin, filename);

    if (filename.empty()) {
        filename = "data/measurements.txt";
    }

    size_t count = 0;
    if (!load_into_storage(storage, filename, count)) {
        std::cout << "\nОшибка: не удалось прочитать файл " << filename << "\n";
    } else {
        std::cout << "\nЗагружено " << count << " записей из файла " << filename << "\n";
    }

    wait_for_enter();
}

void save_to_file_cli(const Storage& storage) {
    clear_screen();
    std::cout << "=== СОХРАНЕНИЕ В ФАЙЛ ===\n\n";

    if (storage.is_empty()) {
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

    if (!save_storage_to_file(storage, filename)) {
        std::cout << "\nОшибка: не удалось сохранить файл " << filename << "\n";
    } else {
        std::cout << "\nСохранено " << storage.size() << " записей в файл " << filename << "\n";
    }

    wait_for_enter();
}

int run_cli() {
    Storage storage;

    std::string loaded_path;
    size_t loaded_count = 0;
    if (startup_load(storage, loaded_path, loaded_count)) {
        std::cout << "Автозагрузка: " << loaded_count << " записей из " << loaded_path << "\n";
    } else {
        std::cout << "Файл данных не найден. Начинаем с пустого списка.\n";
    }
    wait_for_enter();

    bool running = true;
    while (running) {
        display_table_cli(storage);

        const int choice = show_menu_cli();
        switch (choice) {
            case 1:
                wait_for_enter();
                break;
            case 2:
                add_measurement_cli(storage);
                break;
            case 3:
                remove_measurement_cli(storage);
                break;
            case 4:
                load_from_file_cli(storage);
                break;
            case 5:
                save_to_file_cli(storage);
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

bool has_graphical_session() {
#ifdef _WIN32
    return true;
#else
    if (has_non_empty_env("WAYLAND_DISPLAY")) {
        return true;
    }

    if (!has_non_empty_env("DISPLAY")) {
        return false;
    }

#ifdef PM_HAS_X11
    Display* display = XOpenDisplay(std::getenv("DISPLAY"));
    if (display == nullptr) {
        return false;
    }

    XCloseDisplay(display);
#endif

    return true;
#endif
}

bool has_arg(int argc, char* argv[], const std::string& arg) {
    for (int i = 1; i < argc; ++i) {
        if (arg == argv[i]) {
            return true;
        }
    }

    return false;
}

void print_usage(const char* exe_name) {
    std::cout << "Использование: " << exe_name << " [--gui | --cli | --help]\n";
    std::cout << "  --gui   Принудительно запустить Qt-интерфейс\n";
    std::cout << "  --cli   Принудительно запустить консольный интерфейс\n";
    std::cout << "  --help  Показать эту справку\n";
}

}  // namespace

int main(int argc, char* argv[]) {
    const bool force_gui = has_arg(argc, argv, "--gui");
    const bool force_cli = has_arg(argc, argv, "--cli");
    const bool show_help = has_arg(argc, argv, "--help");

    if (show_help) {
        print_usage(argv[0]);
        return 0;
    }

    if (force_gui && force_cli) {
        std::cerr << "Ошибка: одновременно указаны --gui и --cli\n";
        return 2;
    }

#if defined(__linux__)
    // В некоторых окружениях QT_QPA_PLATFORMTHEME=gtk3 вызывает падение
    // раньше открытия окна, если DISPLAY недоступен.
    qputenv("QT_QPA_PLATFORMTHEME", QByteArray());
#endif

    if (force_cli) {
        return run_cli();
    }

    const bool gui_available = has_graphical_session();
    if (force_gui && !gui_available) {
        std::cerr << "Ошибка: GUI принудительно запрошен, но недоступен в текущем окружении.\n";
        return 1;
    }

    if (!gui_available) {
        std::cout << "GUI недоступен (нет рабочего X11/Wayland). Запускаю CLI-режим.\n";
        return run_cli();
    }

    QApplication app(argc, argv);

    PressureMonitorWindow window;
    window.show();

    return app.exec();
}
