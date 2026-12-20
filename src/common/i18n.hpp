#pragma once

#include <QCoreApplication>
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

inline bool installTranslations(QCoreApplication& application,
                                const std::string& requestedLanguage) {
    static QTranslator translator;
    application.removeTranslator(&translator);

    const QString language = effectiveLanguage(requestedLanguage);
    const QString catalog = QStringLiteral(
        ":/cppcrosshair/i18n/cppcrosshair_%1.qm").arg(language);
    if (!translator.load(catalog)) {
        return false;
    }
    return application.installTranslator(&translator);
}

} // namespace cppcrosshair::i18n
