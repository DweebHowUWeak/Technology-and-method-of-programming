#ifndef CLI_VIEW_H
#define CLI_VIEW_H

#include "pressureMonitorModel.h"

class CliView {
public:
    explicit CliView(PressureMonitorModel& model);

    int run();

private:
    PressureMonitorModel& model_;

    void clear_screen() const;
    void wait_for_enter() const;
    void display_table() const;
    int show_menu() const;

    void add_measurement();
    void remove_measurement();
    void load_from_file();
    void save_to_file() const;
};

#endif // CLI_VIEW_H
