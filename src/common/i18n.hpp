#pragma once

#include <QCoreApplication>
#include <QDebug>
#include <QFile>
#include <QLocale>
#include <QTranslator>
#include <QString>

#include <string>

namespace cppcrosshair::i18n {

inline QString qt(const char* id) {
    return qtTrId(id);
}

inline std::string text(const char* id) {
    return qt(id).toUtf8().toStdString();
}

inline std::string formatSingle(const char* id, const char* fallback,
                                const std::string& argument) {
    std::string result = text(id);
    if (result.empty() || result == id) {
        result = fallback;
    }
    const std::string marker = "%1";
    const std::size_t position = result.find(marker);
    if (position != std::string::npos) {
        result.replace(position, marker.size(), argument);
    }
    return result;
}

inline QString toQString(const QString& value) {
    return value;
}

inline QString toQString(const std::string& value) {
    return QString::fromStdString(value);
}

inline QString toQString(const char* value) {
    return QString::fromUtf8(value);
}

template <typename... Args>
inline std::string format(const char* id, const Args&... args) {
    QString result = qt(id);
    ((result = result.arg(toQString(args))), ...);
    return result.toUtf8().toStdString();
}

inline QString effectiveLanguage(const std::string& requested) {
    if (requested == "ru") {
        return QStringLiteral("ru");
    }
    if (requested == "en") {
        return QStringLiteral("en");
    }
    return QLocale::system().language() == QLocale::Russian
        ? QStringLiteral("ru")
        : QStringLiteral("en");
}

inline std::string backendNotBuiltMessage(const std::string& backend,
                                          const std::string& requestedLanguage) {
    if (effectiveLanguage(requestedLanguage) == QStringLiteral("ru")) {
        return "Бэкенд " + backend + " не включён в эту сборку.";
    }
    return "The " + backend + " backend was not built into this package.";
}

inline bool installTranslations(QCoreApplication& application,
                                const std::string& requestedLanguage) {
    static QTranslator translator;
    application.removeTranslator(&translator);

    const QString language = effectiveLanguage(requestedLanguage);
    const QString catalog = QStringLiteral(
        ":/cppcrosshair/i18n/cppcrosshair_%1.qm").arg(language);

    if (!QFile::exists(catalog)) {
        qWarning().noquote()
            << QStringLiteral("Translation resource is missing: %1").arg(catalog);
        return false;
    }

    if (!translator.load(catalog)) {
        qWarning().noquote()
            << QStringLiteral("Could not load translation resource: %1").arg(catalog);
        return false;
    }

    // qtTrId() looks up IDs, not source phrases. Check both a CLI ID and a
    // Designer .ui ID before installing the catalogue, so a wrong/miscompiled
    // resource cannot silently turn every visible label into its raw ID.
    const QString cliProbe =
        translator.translate(nullptr, "cli.component.editor", nullptr);
    const QString uiProbe =
        translator.translate(nullptr, "editor.tab.settings", nullptr);
    if (cliProbe.isEmpty() || cliProbe == QStringLiteral("cli.component.editor") ||
        uiProbe.isEmpty() || uiProbe == QStringLiteral("editor.tab.settings")) {
        qWarning().noquote()
            << QStringLiteral("Translation catalogue has no working ID entries: %1")
                   .arg(catalog);
        return false;
    }

    if (!application.installTranslator(&translator)) {
        qWarning().noquote()
            << QStringLiteral("Could not install translation catalogue: %1").arg(catalog);
        return false;
    }
    return true;
}

} // namespace cppcrosshair::i18n
