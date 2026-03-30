#include <QApplication>
#include <QByteArray>

#include <cstdlib>
#include <iostream>
#include <string>

#include "cliView.h"
#include "qtView.h"

#ifdef PM_HAS_X11
#include <X11/Xlib.h>
#undef None
#undef Status
#endif

namespace {

bool has_non_empty_env(const char* name) {
    const char* value = std::getenv(name);
    return value != nullptr && *value != '\0';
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

} // namespace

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

    PressureMonitorModel model;

#if defined(__linux__)
    qputenv("QT_QPA_PLATFORMTHEME", QByteArray());
#endif

    if (force_cli) {
        CliView cli_view(model);
        return cli_view.run();
    }

    const bool gui_available = has_graphical_session();
    if (force_gui && !gui_available) {
        std::cerr << "Ошибка: GUI принудительно запрошен, но недоступен в текущем окружении.\n";
        return 1;
    }

    if (!gui_available) {
        std::cout << "GUI недоступен (нет рабочего X11/Wayland). Запускаю CLI-режим.\n";
        CliView cli_view(model);
        return cli_view.run();
    }

    QApplication app(argc, argv);

    PressureMonitorWindow window(model);
    window.show();

    return app.exec();
}
