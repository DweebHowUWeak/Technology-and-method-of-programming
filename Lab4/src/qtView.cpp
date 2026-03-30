#include "qtView.h"

#include "exceptions.h"

#include <QDialog>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QString>
#include <QStringList>
#include <QTableWidgetItem>
#include <QVBoxLayout>

#include <stdexcept>
#include <string>
#include <vector>

namespace {

double parse_double_strict(const std::string& text, const std::string& field_name) {
    size_t consumed = 0;

    try {
        const double value = std::stod(text, &consumed);
        if (consumed != text.size()) {
            throw ParseException(field_name + ": invalid numeric value");
        }

        return value;
    } catch (const std::invalid_argument&) {
        throw ParseException(field_name + ": invalid numeric value");
    } catch (const std::out_of_range&) {
        throw ParseException(field_name + ": value is out of range");
    }
}

int parse_int_strict(const std::string& text, const std::string& field_name) {
    size_t consumed = 0;

    try {
        const int value = std::stoi(text, &consumed);
        if (consumed != text.size()) {
            throw ParseException(field_name + ": invalid integer value");
        }

        return value;
    } catch (const std::invalid_argument&) {
        throw ParseException(field_name + ": invalid integer value");
    } catch (const std::out_of_range&) {
        throw ParseException(field_name + ": value is out of range");
    }
}

} // namespace

PressureMonitorWindow::PressureMonitorWindow(PressureMonitorModel& model, QWidget* parent)
    : QWidget(parent)
    , model_(model) {
    setWindowTitle(QStringLiteral("PressureMonitor (Qt)"));
    resize(980, 620);

    auto* root = new QVBoxLayout(this);

    auto* top_bar = new QHBoxLayout();
    auto* load_btn = new QPushButton(QStringLiteral("Загрузить"), this);
    auto* commands_btn = new QPushButton(QStringLiteral("Команды"), this);
    auto* save_btn = new QPushButton(QStringLiteral("Сохранить"), this);
    auto* add_btn = new QPushButton(QStringLiteral("Добавить"), this);
    auto* remove_btn = new QPushButton(QStringLiteral("Удалить"), this);
    auto* exit_btn = new QPushButton(QStringLiteral("Выход"), this);

    top_bar->addWidget(load_btn);
    top_bar->addWidget(commands_btn);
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
    connect(commands_btn, &QPushButton::clicked, this, [this]() { on_apply_commands(); });
    connect(save_btn, &QPushButton::clicked, this, [this]() { on_save(); });
    connect(add_btn, &QPushButton::clicked, this, [this]() { on_add(); });
    connect(remove_btn, &QPushButton::clicked, this, [this]() { on_remove(); });
    connect(exit_btn, &QPushButton::clicked, this, [this]() { close(); });

    const std::vector<std::string> startup_candidates = {
        "data/measurements.txt",
        "data.txt",
        "../data/measurements.txt",
        "../data.txt",
    };

    std::string loaded_path;
    PressureMonitorModel::LoadResult startup_result {};
    if (model_.load_from_first_available(startup_candidates, loaded_path, startup_result)) {
        QString status =
            QStringLiteral("Автозагрузка: %1 записей из %2")
                .arg(static_cast<qulonglong>(startup_result.loaded_count))
                .arg(QString::fromStdString(loaded_path));

        if (startup_result.skipped_count > 0) {
            status += QStringLiteral("; пропущено %1, лог: %2")
                          .arg(static_cast<qulonglong>(startup_result.skipped_count))
                          .arg(QString::fromStdString(model_.log_file_path()));
        }

        set_status(status);
    } else {
        set_status(QStringLiteral("Файл данных не найден. Можно загрузить вручную."));
    }

    refresh_table();
}

void PressureMonitorWindow::set_status(const QString& text) {
    status_label_->setText(text);
}

void PressureMonitorWindow::refresh_table() {
    const auto& items = model_.measurements();
    table_->setRowCount(static_cast<int>(items.size()));

    for (int row = 0; row < static_cast<int>(items.size()); ++row) {
        const auto& item = items[static_cast<size_t>(row)];

        table_->setItem(row, 0, new QTableWidgetItem(QString::number(row + 1)));
        table_->setItem(row, 1, new QTableWidgetItem(QString::fromStdString(item.get_date().to_string())));
        table_->setItem(row, 2, new QTableWidgetItem(QString::number(item.get_altitude(), 'f', 1)));
        table_->setItem(row, 3, new QTableWidgetItem(QString::number(item.get_value())));
    }
}

void PressureMonitorWindow::on_load() {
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

    try {
        const auto result = model_.load_from_file(selected.toStdString());
        refresh_table();

        QString status = QStringLiteral("Загружено %1 записей из %2")
                             .arg(static_cast<qulonglong>(result.loaded_count))
                             .arg(selected);

        if (result.skipped_count > 0) {
            status += QStringLiteral("; пропущено %1, лог: %2")
                          .arg(static_cast<qulonglong>(result.skipped_count))
                          .arg(QString::fromStdString(model_.log_file_path()));
        }

        set_status(status);
    } catch (const std::exception& exception) {
        QMessageBox::warning(this, QStringLiteral("Ошибка"), QString::fromUtf8(exception.what()));
        set_status(QStringLiteral("Ошибка загрузки: %1").arg(selected));
    }
}

void PressureMonitorWindow::on_apply_commands() {
    const QString selected = QFileDialog::getOpenFileName(
        this,
        QStringLiteral("Выберите файл с командами"),
        QStringLiteral("."),
        QStringLiteral("Текстовые файлы (*.txt *.cmd);;Все файлы (*)")
    );

    if (selected.isEmpty()) {
        set_status(QStringLiteral("Обработка команд отменена"));
        return;
    }

    try {
        const auto result = model_.apply_commands_from_file(selected.toStdString());
        refresh_table();

        QString status = QStringLiteral("Команд: %1, успешно: %2, ошибок: %3")
                             .arg(static_cast<qulonglong>(result.total_commands))
                             .arg(static_cast<qulonglong>(result.applied_commands))
                             .arg(static_cast<qulonglong>(result.failed_commands));

        status += QStringLiteral("; ADD: %1, удалено: %2, SAVE: %3")
                      .arg(static_cast<qulonglong>(result.added_count))
                      .arg(static_cast<qulonglong>(result.removed_count))
                      .arg(static_cast<qulonglong>(result.save_count));

        if (result.failed_commands > 0) {
            status += QStringLiteral("; лог: %1")
                          .arg(QString::fromStdString(model_.log_file_path()));
        }

        set_status(status);
    } catch (const std::exception& exception) {
        QMessageBox::warning(this, QStringLiteral("Ошибка"), QString::fromUtf8(exception.what()));
        set_status(QStringLiteral("Ошибка обработки файла команд: %1").arg(selected));
    }
}

void PressureMonitorWindow::on_save() {
    if (model_.is_empty()) {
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

    try {
        model_.save_to_file(selected.toStdString());
        set_status(QStringLiteral("Сохранено %1 записей в %2")
                       .arg(static_cast<qulonglong>(model_.size()))
                       .arg(selected));
    } catch (const std::exception& exception) {
        QMessageBox::warning(this, QStringLiteral("Ошибка"), QString::fromUtf8(exception.what()));
        set_status(QStringLiteral("Ошибка сохранения: %1").arg(selected));
    }
}

void PressureMonitorWindow::on_add() {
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
        const std::string date_str = date_edit->text().toStdString();
        const double altitude = parse_double_strict(altitude_edit->text().toStdString(), "Altitude");
        const int pressure = parse_int_strict(pressure_edit->text().toStdString(), "Pressure");

        model_.add_measurement(date_str, altitude, pressure);
        refresh_table();
        set_status(QStringLiteral("Измерение добавлено"));
    } catch (const std::exception& exception) {
        QMessageBox::warning(this, QStringLiteral("Ошибка"), QString::fromUtf8(exception.what()));
        set_status(QStringLiteral("Ошибка добавления: неверный ввод"));
    }
}

void PressureMonitorWindow::on_remove() {
    if (model_.is_empty()) {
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
        static_cast<int>(model_.size()),
        1,
        &ok
    );

    if (!ok) {
        set_status(QStringLiteral("Удаление отменено"));
        return;
    }

    if (!model_.remove_measurement(static_cast<size_t>(index - 1))) {
        QMessageBox::warning(this, QStringLiteral("Ошибка"), QStringLiteral("Неверный индекс."));
        set_status(QStringLiteral("Ошибка удаления"));
        return;
    }

    refresh_table();
    set_status(QStringLiteral("Измерение удалено"));
}
