#pragma once

#include "app-paths.hpp"

#include <QDir>
#include <QSettings>
#include <QString>

#include <string>

namespace cppcrosshair {

struct Config {
    std::string xpmPath;
    int offsetX = 0;
    int offsetY = 0;
    std::string language = "system";
};

inline QString fromUtf8(const std::string& value) {
    return QString::fromUtf8(value.data(), static_cast<qsizetype>(value.size()));
}

inline std::string toUtf8(const QString& value) {
    const QByteArray bytes = value.toUtf8();
    return std::string(bytes.constData(), static_cast<std::size_t>(bytes.size()));
}

// Kept as a compatibility wrapper while the remaining call sites move to AppPaths.
inline std::string configDirectory() {
    return toUtf8(AppPaths::configDirectory());
}

inline Config loadConfig() {
    Config config;
    config.xpmPath = toUtf8(AppPaths::crosshairImage());

    const QString filePath = AppPaths::configFile();
    if (filePath.isEmpty()) {
        return config;
    }

    QSettings settings(filePath, QSettings::IniFormat);
    settings.setFallbacksEnabled(false);

    const QString language =
        settings.value(QStringLiteral("General/language"),
                       settings.value(QStringLiteral("language"),
                                      QStringLiteral("system"))).toString();
    if (language == QStringLiteral("system") ||
        language == QStringLiteral("en") ||
        language == QStringLiteral("ru")) {
        config.language = toUtf8(language);
    }

    const QString imagePath =
        settings.value(QStringLiteral("Overlay/xpm_path"), fromUtf8(config.xpmPath))
            .toString();
    if (!imagePath.isEmpty()) {
        config.xpmPath = toUtf8(QDir::fromNativeSeparators(imagePath));
    }

    bool offsetOk = false;
    const int offsetX =
        settings.value(QStringLiteral("Overlay/offset_x"), 0).toInt(&offsetOk);
    if (offsetOk) {
        config.offsetX = offsetX;
    }

    const int offsetY =
        settings.value(QStringLiteral("Overlay/offset_y"), 0).toInt(&offsetOk);
    if (offsetOk) {
        config.offsetY = offsetY;
    }

    return config;
}

inline bool saveConfig(const Config& config) {
    const QString directory = AppPaths::configDirectory();
    if (!AppPaths::ensureDirectory(directory)) {
        return false;
    }

    const QString filePath = AppPaths::configFile();
    if (filePath.isEmpty()) {
        return false;
    }

    QSettings settings(filePath, QSettings::IniFormat);
    settings.setFallbacksEnabled(false);
    settings.beginGroup(QStringLiteral("General"));
    settings.setValue(QStringLiteral("language"), fromUtf8(config.language));
    settings.endGroup();
    settings.setValue(
        QStringLiteral("Overlay/xpm_path"),
        QDir::fromNativeSeparators(fromUtf8(config.xpmPath)));
    settings.setValue(QStringLiteral("Overlay/offset_x"), config.offsetX);
    settings.setValue(QStringLiteral("Overlay/offset_y"), config.offsetY);
    settings.sync();

    return settings.status() == QSettings::NoError;
}

} // namespace cppcrosshair
