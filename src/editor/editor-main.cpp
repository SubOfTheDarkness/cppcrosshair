#include "editor-window.h"
#include "ipc.hpp"
#include "config.hpp"
#include "i18n.hpp"
#include "windows/dpi-awareness.hpp"

#ifndef CPP_CROSSHAIR_VERSION
#define CPP_CROSSHAIR_VERSION "2.0.0"
#endif

#include <QApplication>
#include <QTimer>

#include <iostream>

int main(int argc, char* argv[]) {
    using cppcrosshair::ipc::Service;

    cppcrosshair::platform::windows::enablePerMonitorDpiAwareness();

    QApplication app(argc, argv);
    QApplication::setApplicationName("CppCrosshair Editor");
    QApplication::setApplicationVersion(CPP_CROSSHAIR_VERSION);
    cppcrosshair::i18n::installTranslations(app, cppcrosshair::loadConfig().language);

    cppcrosshair::ipc::InstanceLock instanceLock;
    if (!instanceLock.acquire(Service::Editor)) {
        std::string response;
        cppcrosshair::ipc::request(Service::Editor, "ACTIVATE", response);
        return 0;
    }

    EditorWindow window;
    cppcrosshair::ipc::LocalServer server;
    if (!server.listen(Service::Editor, [&](const std::string& command) -> std::string {
            if (command == "STATUS" || command == "PING") {
                return "OK running";
            }

            if (command == "ACTIVATE") {
                if (window.isMinimized()) {
                    window.showNormal();
                } else {
                    window.show();
                }
                window.raise();
                window.activateWindow();
                return "OK activated";
            }

            if (command == "RELOAD_LANGUAGE") {
                cppcrosshair::i18n::installTranslations(
                    app, cppcrosshair::loadConfig().language);
                return "OK language reloaded";
            }

            if (command == "STOP") {
                QTimer::singleShot(10, &app, [&app]() { app.quit(); });
                return "OK stopping";
            }

            return "ERR unknown command";
        })) {
        std::cerr << "Could not start editor IPC server: "
                  << server.errorString().toStdString() << "\n";
        return 1;
    }

    window.show();
    return app.exec();
}
