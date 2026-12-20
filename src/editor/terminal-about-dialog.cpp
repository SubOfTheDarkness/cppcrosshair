#include "terminal-about-dialog.h"
#include "i18n.hpp"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QTextEdit>
#include <QPushButton>
#include <QKeyEvent>
#include <QSpacerItem>
#include <QCoreApplication>
#include <QSysInfo>
#include <QProcessEnvironment>

TerminalAboutDialog::TerminalAboutDialog(QWidget *parent, const QString &description)
    : QDialog(parent)
{
    setWindowTitle("system_info --about");
    setMinimumSize(540, 390);

    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setContentsMargins(10, 10, 10, 10);

    QTextEdit *txtAbout = new QTextEdit(this);
    txtAbout->setReadOnly(true);
    txtAbout->setStyleSheet(
        "QTextEdit {"
        "    background-color: #0c0c0c;"
        "    border: 1px solid #222222;"
        "    font-family: 'Source Code Pro', 'Fira Code', 'Courier New', monospace;"
        "    font-size: 12px;"
        "}"
    );

    QString globalAppName = QCoreApplication::applicationName();
    if (globalAppName.isEmpty()) {
        globalAppName = cppcrosshair::i18n::qt("about.unknown_application");
    }

    QString globalVersion = QCoreApplication::applicationVersion();
    if (globalVersion.isEmpty()) {
        globalVersion = "1.0.0";
    }

    QString systemUser = QProcessEnvironment::systemEnvironment().value("USER");
    if (systemUser.isEmpty()) {
        systemUser = cppcrosshair::i18n::qt("about.default_user");
    }

    QString systemHost = QSysInfo::machineHostName();
    if (systemHost.isEmpty()) {
        systemHost = cppcrosshair::i18n::qt("about.default_host");
    }

    const QString paleRed = "#ff7675";
    const QString white = "#ffffff";
    const QString brightRed = "#ff003c";
    const QString softYellow = "#f1c40f";

    const QString promptTop = QString(
        "<span style='color: %1;'>╭─</span>"
        "<span style='color: %2;'>%3</span>"
        "<span style='color: %4;'>@</span>"
        "<span style='color: %2;'>%5</span> "
        "<span style='color: %4;'>%6</span> "
        "<span style='color: %4;'>~</span> "
        "<span style='color: %4;'>%7</span> "
        "<span style='color: %8;'>0s</span>")
        .arg(paleRed, brightRed, systemUser, white, systemHost,
             cppcrosshair::i18n::qt("about.prompt.in"),
             cppcrosshair::i18n::qt("about.prompt.took"), softYellow);

    const QString promptBottom =
        QString("<span style='color: %1;'>╰─λ</span>").arg(paleRed);

    QString htmlContent =
        "%1<br>"
        "%2 ./%3 --about<br><br>"
        "--------------------------------------------------<br>"
        "<span style='color: #00FF66;'>▶ %4</span> %5<br>"
        "<span style='color: #00FF66;'>▶ %6 </span> v%7<br>"
        "<span style='color: #00FF66;'>▶ %8 </span> SubOfTheDarkness<br>"
        "<span style='color: #00FF66;'>▶ %9</span> %10<br>"
        "--------------------------------------------------<br><br>"
        "<span style='color: #E6DB74;'>%11</span><br>"
        "<span style='color: #888888; font-size: 11px;'>%12</span><br><br>"
        "%1<br>"
        "%2 <span style='color: #ffffff; background-color: #ffffff;'>&nbsp;</span>";
    htmlContent = htmlContent
        .arg(promptTop)
        .arg(promptBottom)
        .arg(globalAppName.toLower().replace(" ", "_"))
        .arg(cppcrosshair::i18n::qt("about.label.application"))
        .arg(globalAppName)
        .arg(cppcrosshair::i18n::qt("about.label.version"))
        .arg(globalVersion)
        .arg(cppcrosshair::i18n::qt("about.label.developer"))
        .arg(cppcrosshair::i18n::qt("about.label.description"))
        .arg(description)
        .arg(cppcrosshair::i18n::qt("about.license_notice"))
        .arg(cppcrosshair::i18n::qt("about.license_text"));

    txtAbout->setHtml(htmlContent);
    layout->addWidget(txtAbout);

    QPushButton *btnClose = new QPushButton(
        cppcrosshair::i18n::qt("about.close"), this);
    btnClose->setStyleSheet(
        "QPushButton {"
        "    background-color: #1e1e1e;"
        "    color: #ff7675;"
        "    border: 1px solid #333333;"
        "    font-family: monospace;"
        "    padding: 5px 15px;"
        "}"
        "QPushButton:hover {"
        "    background-color: #2a2a2a;"
        "    border-color: #ff003c;"
        "    color: #ffffff;"
        "}"
    );
    connect(btnClose, &QPushButton::clicked, this, &QDialog::accept);

    QHBoxLayout *btnLayout = new QHBoxLayout();
    btnLayout->addItem(new QSpacerItem(
        40, 20, QSizePolicy::Expanding, QSizePolicy::Minimum));
    btnLayout->addWidget(btnClose);
    layout->addLayout(btnLayout);

    setAttribute(Qt::WA_DeleteOnClose);
}

void TerminalAboutDialog::keyPressEvent(QKeyEvent *event) {
    if (event->modifiers() == Qt::ControlModifier && event->key() == Qt::Key_D) {
        event->accept();
        this->accept();
        return;
    }

    QDialog::keyPressEvent(event);
}

void TerminalAboutDialog::showAbout(QWidget *parent, const QString &description) {
    TerminalAboutDialog *dialog = new TerminalAboutDialog(parent, description);
    dialog->exec();
}
