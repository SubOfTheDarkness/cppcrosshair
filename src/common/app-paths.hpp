#pragma once

#include <QDir>
#include <QStandardPaths>
#include <QString>
#include <QtGlobal>

namespace cppcrosshair {

class AppPaths final {
public:
    static QString configDirectory() {
        const QString base =
            QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation);
        if (base.isEmpty()) {
            return {};
        }
        return QDir(base).filePath(QStringLiteral("cppcrosshair"));
    }

    static QString configFile() {
        const QString directory = configDirectory();
        return directory.isEmpty()
            ? QString{}
            : QDir(directory).filePath(QStringLiteral("config.ini"));
    }

    static QString crosshairImage() {
        const QString directory = configDirectory();
        return directory.isEmpty()
            ? QString{}
            : QDir(directory).filePath(QStringLiteral("crosshair.xpm"));
    }

    static QString stateDirectory() {
#if QT_VERSION >= QT_VERSION_CHECK(6, 7, 0)
        const QString genericStateBase =
            QStandardPaths::writableLocation(QStandardPaths::GenericStateLocation);
        if (!genericStateBase.isEmpty()) {
            return QDir(genericStateBase).filePath(QStringLiteral("cppcrosshair"));
        }
#endif

#ifdef Q_OS_WIN
        const QString base =
            QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation);
        return base.isEmpty()
            ? QString{}
            : QDir(base).filePath(QStringLiteral("cppcrosshair/state"));
#else
        QString base = qEnvironmentVariable("XDG_STATE_HOME");
        if (base.isEmpty()) {
            const QString home =
                QStandardPaths::writableLocation(QStandardPaths::HomeLocation);
            if (home.isEmpty()) {
                return {};
            }
            base = QDir(home).filePath(QStringLiteral(".local/state"));
        }
        return QDir(base).filePath(QStringLiteral("cppcrosshair"));
#endif
    }

    static QString logFile(const QString& component) {
        const QString directory = stateDirectory();
        return directory.isEmpty()
            ? QString{}
            : QDir(directory).filePath(component + QStringLiteral(".log"));
    }

    static bool ensureDirectory(const QString& path) {
        return !path.isEmpty() && QDir().mkpath(path);
    }
};

} // namespace cppcrosshair
