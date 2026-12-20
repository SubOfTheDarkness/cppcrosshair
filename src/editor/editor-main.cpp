#include "editor-window.h"
#include "ipc.hpp"
#include "config.hpp"
#include "i18n.hpp"

#ifndef CPP_CROSSHAIR_VERSION
#define CPP_CROSSHAIR_VERSION "2.0.0"
#endif

#include <QApplication>
#include <QMetaObject>

#include <atomic>
#include <iostream>
#include <thread>
#include <sys/socket.h>
#include <unistd.h>

int main(int argc, char* argv[]) {
    using cppcrosshair::ipc::Service;

    // Logs are redirected to a file by the manager; flush each message promptly.
    std::cout.setf(std::ios::unitbuf);
    std::cerr.setf(std::ios::unitbuf);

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

    const int server = cppcrosshair::ipc::createServer(Service::Editor);
    if (server < 0) {
        return 1;
    }

    EditorWindow window;
    window.show();

    std::atomic_bool serverRunning {true};
    std::thread serverThread([&]() {
        while (serverRunning.load()) {
            cppcrosshair::ipc::serveOne(
                server, 200, [&](const std::string& command) -> std::string {
                    if (command == "STATUS" || command == "PING") {
                        return "OK running";
                    }

                    if (command == "ACTIVATE") {
                        QMetaObject::invokeMethod(&window, [&window]() {
                            if (window.isMinimized()) {
                                window.showNormal();
                            } else {
                                window.show();
                            }
                            window.raise();
                            window.activateWindow();
                        }, Qt::QueuedConnection);
                        return "OK activated";
                    }

                    if (command == "RELOAD_LANGUAGE") {
                        QMetaObject::invokeMethod(&app, [&app]() {
                            cppcrosshair::i18n::installTranslations(
                                app, cppcrosshair::loadConfig().language);
                        }, Qt::QueuedConnection);
                        return "OK language reload queued";
                    }

                    if (command == "STOP") {
                        QMetaObject::invokeMethod(&app, [&app]() {
                            app.quit();
                        }, Qt::QueuedConnection);
                        return "OK stopping";
                    }

                    return "ERR unknown command";
                });
        }
    });

    const int result = app.exec();
    serverRunning.store(false);
    shutdown(server, SHUT_RDWR);
    close(server);
    serverThread.join();
    cppcrosshair::ipc::closeServer(Service::Editor, -1);

    return result;
}
