#pragma once

#include "app-paths.hpp"
#include "ipc.hpp"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QProcess>
#include <QStringList>

#ifdef Q_OS_WIN
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace cppcrosshair {

#ifndef CPP_CROSSHAIR_LIBEXECDIR_REL
#define CPP_CROSSHAIR_LIBEXECDIR_REL "libexec/cppcrosshair"
#endif

class ProcessManager final {
public:
    static QString componentExecutable(ipc::Service service) {
        QString fileName = service == ipc::Service::Overlay
            ? QStringLiteral("cppcrosshair-overlay")
            : QStringLiteral("cppcrosshair-editor");
#ifdef Q_OS_WIN
        fileName += QStringLiteral(".exe");
#endif

        const QDir applicationDirectory(QCoreApplication::applicationDirPath());
        const QString besideManager = applicationDirectory.filePath(fileName);
        if (isExecutable(besideManager)) {
            return besideManager;
        }

        const QDir prefix(applicationDirectory.absoluteFilePath(QStringLiteral("..")));
        const QString relativeLibexec =
            QString::fromUtf8(CPP_CROSSHAIR_LIBEXECDIR_REL);
        const QString installedComponent =
            prefix.filePath(QDir(relativeLibexec).filePath(fileName));
        if (isExecutable(installedComponent)) {
            return installedComponent;
        }

        return {};
    }

    static bool startDetached(ipc::Service service, const QString& backend,
                              QString* error = nullptr) {
        const QString executable = componentExecutable(service);
        if (executable.isEmpty()) {
            if (error) {
                *error = QStringLiteral("Could not locate the component executable");
            }
            return false;
        }

        const QString logPath =
            AppPaths::logFile(QString::fromLatin1(ipc::serviceName(service)));
        const QString logDirectory = QFileInfo(logPath).absolutePath();
        if (logPath.isEmpty() || !AppPaths::ensureDirectory(logDirectory)) {
            if (error) {
                *error = QStringLiteral("Could not create the component log directory");
            }
            return false;
        }

        QProcess process;
        process.setProgram(executable);
        process.setWorkingDirectory(QCoreApplication::applicationDirPath());
        process.setStandardInputFile(QProcess::nullDevice());
        process.setProcessChannelMode(QProcess::MergedChannels);
        process.setStandardOutputFile(logPath, QIODevice::Truncate);
#ifdef Q_OS_WIN
        process.setCreateProcessArgumentsModifier(
            [](QProcess::CreateProcessArguments* arguments) {
                arguments->flags |= CREATE_NO_WINDOW;
            });
#endif

        if (service == ipc::Service::Overlay && !backend.isEmpty()) {
            process.setArguments({QStringLiteral("--backend"), backend});
        }

        if (!process.startDetached()) {
            if (error) {
                *error = process.errorString();
            }
            return false;
        }

        return true;
    }

private:
    static bool isExecutable(const QString& path) {
        const QFileInfo info(path);
        return info.exists() && info.isFile() && info.isExecutable();
    }
};

} // namespace cppcrosshair
