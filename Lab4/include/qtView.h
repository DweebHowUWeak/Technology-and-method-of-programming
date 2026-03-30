#ifndef QT_VIEW_H
#define QT_VIEW_H

#include "pressureMonitorModel.h"

#include <QLabel>
#include <QString>
#include <QTableWidget>
#include <QWidget>

class PressureMonitorWindow : public QWidget {
public:
    explicit PressureMonitorWindow(PressureMonitorModel& model, QWidget* parent = nullptr);

private:
    PressureMonitorModel& model_;
    QTableWidget* table_ = nullptr;
    QLabel* status_label_ = nullptr;

    void set_status(const QString& text);
    void refresh_table();

    void on_load();
    void on_apply_commands();
    void on_save();
    void on_add();
    void on_remove();
};

#endif // QT_VIEW_H
