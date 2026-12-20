#include "editor-window.h"
#include "ui_overlay_editor_window.h"
#include "config.hpp"
#include "i18n.hpp"
#include "ipc.hpp"
#include "terminal-about-dialog.h"
#include "pixel-canvas.h"
#include "icon.xpm"

#include <QFile>
#include <QSaveFile>
#include <QTextStream>
#include <QMessageBox>
#include <QRegularExpression>
#include <QPushButton>
#include <QMap>
#include <QList>
#include <QComboBox>
#include <QSignalBlocker>
#include <QEvent>
#include <QCoreApplication>

EditorWindow::EditorWindow(QWidget* parent)
    : QWidget(parent), ui(new Ui::overlay_editor_window) {
    ui->setupUi(this);
    ui->sett_language_combo->setItemData(0, QStringLiteral("system"));
    ui->sett_language_combo->setItemData(1, QStringLiteral("en"));
    ui->sett_language_combo->setItemData(2, QStringLiteral("ru"));
    retranslateUi();
    setWindowIcon(QIcon(QPixmap(app_icon_xpm)));
    ui->verticalLayout_2->setAlignment(ui->pixel_canvas, Qt::AlignCenter);
    ui->xoffset_spin->setRange(-2048, 2048);
    ui->yoffset_spin->setRange(-2048, 2048);

    const auto config = cppcrosshair::loadConfig();
    ui->xoffset_spin->setValue(config.offsetX);
    ui->yoffset_spin->setValue(config.offsetY);
    const int languageIndex =
        ui->sett_language_combo->findData(QString::fromStdString(config.language));
    if (languageIndex >= 0) {
        ui->sett_language_combo->setCurrentIndex(languageIndex);
    }

    // Process control and hotkey controls are deliberately not connected:
    // all runtime management belongs to the cppcrosshair CLI.
    ui->main_tabs->removeTab(ui->main_tabs->indexOf(ui->tab_controller));
    ui->hotkey_overlay_keyseq->setVisible(false);
    ui->info_hotkey_lbl->setVisible(false);

    setupPalette();
    connect(ui->editor_save_btn, &QPushButton::clicked,
            this, &EditorWindow::saveXpmFile);
    connect(ui->editor_cancel_btn, &QPushButton::clicked,
            this, &EditorWindow::cancelChanges);
    connect(ui->editor_clear_btn, &QPushButton::clicked,
            ui->pixel_canvas, &PixelCanvas::clearCanvas);
    connect(ui->sett_about_btn, &QPushButton::clicked,
            this, &EditorWindow::showAboutDialog);
    connect(ui->sett_language_combo, &QComboBox::currentIndexChanged,
            this, [this](int index) {
                const std::string language =
                    ui->sett_language_combo->itemData(index).toString().toStdString();
                auto config = cppcrosshair::loadConfig();
                config.language = language;
                if (!cppcrosshair::saveConfig(config)) {
                    const QSignalBlocker blocker(ui->sett_language_combo);
                    const int previous =
                        ui->sett_language_combo->findData(QString::fromStdString(
                            cppcrosshair::loadConfig().language));
                    if (previous >= 0) {
                        ui->sett_language_combo->setCurrentIndex(previous);
                    }
                    QMessageBox::warning(
                        this, cppcrosshair::i18n::qt("editor.warning.title"),
                        cppcrosshair::i18n::qt("editor.error.language_save"));
                    return;
                }
                if (auto* application = QCoreApplication::instance()) {
                    cppcrosshair::i18n::installTranslations(
                        *application, config.language);
                }
                std::string response;
                cppcrosshair::ipc::request(
                    cppcrosshair::ipc::Service::Overlay,
                    "RELOAD_LANGUAGE", response);
            });
    updateWindowTitle();
    loadXpmFile();
}

EditorWindow::~EditorWindow() {
    delete ui;
}

void EditorWindow::changeEvent(QEvent* event) {
    if (event->type() == QEvent::LanguageChange) {
        retranslateUi();
        updateWindowTitle();
    }
    QWidget::changeEvent(event);
}

void EditorWindow::retranslateUi() {
    ui->main_tabs->setTabText(
        ui->main_tabs->indexOf(ui->tab_editor),
        cppcrosshair::i18n::qt("editor.tab.editor"));
    ui->palette_eraser_btn->setText(
        cppcrosshair::i18n::qt("editor.palette.eraser"));
    ui->info_xoffset_lbl_2->setText(
        cppcrosshair::i18n::qt("editor.offset.x"));
    ui->info_yoffset_lbl->setText(
        cppcrosshair::i18n::qt("editor.offset.y"));
    ui->info_hotkey_lbl->setText(
        cppcrosshair::i18n::qt("editor.hotkey.toggle"));
    ui->editor_cancel_btn->setText(
        cppcrosshair::i18n::qt("editor.button.cancel"));
    ui->editor_clear_btn->setText(
        cppcrosshair::i18n::qt("editor.button.clear"));
    ui->editor_save_btn->setText(
        cppcrosshair::i18n::qt("editor.button.save"));
    ui->ctrl_toggle_btn->setText(
        cppcrosshair::i18n::qt("editor.button.start"));
    ui->main_tabs->setTabText(
        ui->main_tabs->indexOf(ui->tab_controller),
        cppcrosshair::i18n::qt("editor.tab.controller"));
    ui->sett_language_lbl->setText(
        cppcrosshair::i18n::qt("editor.language.label"));
    ui->sett_language_combo->setItemText(
        0, cppcrosshair::i18n::qt("editor.language.system"));
    ui->sett_language_combo->setItemText(
        1, cppcrosshair::i18n::qt("editor.language.en"));
    ui->sett_language_combo->setItemText(
        2, cppcrosshair::i18n::qt("editor.language.ru"));
    ui->sett_about_btn->setText(
        cppcrosshair::i18n::qt("editor.button.about"));
    ui->main_tabs->setTabText(
        ui->main_tabs->indexOf(ui->tab_settings),
        cppcrosshair::i18n::qt("editor.tab.settings"));

    const auto config = cppcrosshair::loadConfig();
    const QSignalBlocker blocker(ui->sett_language_combo);
    const int languageIndex =
        ui->sett_language_combo->findData(QString::fromStdString(config.language));
    if (languageIndex >= 0) {
        ui->sett_language_combo->setCurrentIndex(languageIndex);
    }
}

void EditorWindow::updateWindowTitle() {
    setWindowTitle(cppcrosshair::i18n::qt("editor.window.title_version")
        .arg(cppcrosshair::i18n::qt("editor.window.title"))
        .arg(QCoreApplication::applicationVersion()));
}

void EditorWindow::setupPalette() {
    struct PaletteItem { QPushButton* button; QString color; };
    const QList<PaletteItem> palette = {
        {ui->palette_red_btn, "#FF0000"}, {ui->palette_blue_btn, "#0000FF"},
        {ui->palette_green_btn, "#00FF00"}, {ui->palette_lblue_btn, "#00CED1"},
        {ui->palette_dgreen_btn, "#006400"}, {ui->palette_yellow_btn, "#FFFF00"},
        {ui->palette_white_btn, "#FFFFFF"}, {ui->palette_magenta_btn, "#FF00FF"},
        {ui->palette_black_btn, "#000000"}, {ui->palette_orange_btn, "#FF8C00"}
    };

    const QString style =
        "QPushButton { background-color: %1; border: 1px solid #7f8c8d; "
        "border-radius: 4px; min-width: 24px; max-width: 24px; "
        "min-height: 24px; max-height: 24px; } "
        "QPushButton:hover { border: 2px solid #2c3e50; }";

    for (const auto& item : palette) {
        item.button->setText("");
        item.button->setStyleSheet(style.arg(item.color));
        connect(item.button, &QPushButton::clicked, this, [this, item]() {
            ui->pixel_canvas->setBrushColor(QColor(item.color));
            ui->pixel_canvas->setCursor(Qt::CrossCursor);
        });
    }

    connect(ui->palette_eraser_btn, &QPushButton::clicked, this, [this]() {
        ui->pixel_canvas->setEraserMode(true);
        ui->pixel_canvas->setCursor(Qt::PointingHandCursor);
    });
}

void EditorWindow::cancelChanges() {
    const auto config = cppcrosshair::loadConfig();
    ui->xoffset_spin->setValue(config.offsetX);
    ui->yoffset_spin->setValue(config.offsetY);
    loadXpmFile();
}

void EditorWindow::saveXpmFile() {
    const QString path = cppcrosshair::AppPaths::crosshairImage();
    if (path.isEmpty() ||
        !cppcrosshair::AppPaths::ensureDirectory(cppcrosshair::AppPaths::configDirectory())) {
        QMessageBox::critical(this, cppcrosshair::i18n::qt("editor.error.title"),
                              cppcrosshair::i18n::qt("editor.error.config_directory"));
        return;
    }

    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::critical(this, cppcrosshair::i18n::qt("editor.error.title"),
                              cppcrosshair::i18n::qt("editor.error.crosshair_file"));
        return;
    }

    QTextStream out(&file);
    out << "/* XPM */\nstatic char * crosshair_xpm[] = {\n\"32 32 11 1\",\n";
    out << "\"_ c None\",\n\"R c #FF0000\",\n\"B c #0000FF\",\n"
           "\"G c #00FF00\",\n\"L c #00CED1\",\n\"D c #006400\",\n"
           "\"Y c #FFFF00\",\n\"W c #FFFFFF\",\n\"M c #FF00FF\",\n"
           "\"K c #000000\",\n\"O c #FF8C00\",\n";

    const auto& grid = ui->pixel_canvas->getGridData();
    for (int row = 0; row < 32; ++row) {
        out << "\"";
        for (int column = 0; column < 32; ++column) {
            if (!grid[row][column].isValid()) {
                out << "_";
                continue;
            }

            const QString color = grid[row][column].name().toUpper();
            if (color == "#FF0000") out << "R";
            else if (color == "#0000FF") out << "B";
            else if (color == "#00FF00") out << "G";
            else if (color == "#00CED1") out << "L";
            else if (color == "#006400") out << "D";
            else if (color == "#FFFF00") out << "Y";
            else if (color == "#FFFFFF") out << "W";
            else if (color == "#FF00FF") out << "M";
            else if (color == "#000000") out << "K";
            else if (color == "#FF8C00") out << "O";
            else out << "_";
        }
        out << "\",\n";
    }
    out << "};\n";
    out.flush();

    if (out.status() != QTextStream::Ok || !file.commit()) {
        QMessageBox::critical(this, cppcrosshair::i18n::qt("editor.error.title"),
                              cppcrosshair::i18n::qt("editor.error.crosshair_file"));
        return;
    }

    auto config = cppcrosshair::loadConfig();
    config.xpmPath = path.toUtf8().toStdString();
    config.offsetX = ui->xoffset_spin->value();
    config.offsetY = ui->yoffset_spin->value();

    if (!cppcrosshair::saveConfig(config)) {
        QMessageBox::warning(this, cppcrosshair::i18n::qt("editor.warning.title"),
            cppcrosshair::i18n::qt("editor.warning.config_saved_partial"));
        return;
    }

    QMessageBox::information(this, cppcrosshair::i18n::qt("editor.success.title"),
                             cppcrosshair::i18n::qt("editor.success.saved"));
}

void EditorWindow::loadXpmFile() {
    ui->pixel_canvas->clearCanvas();
    const auto config = cppcrosshair::loadConfig();
    QFile file(QString::fromStdString(config.xpmPath));
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return;
    }

    QTextStream input(&file);
    const QString content = input.readAll();
    file.close();

    QMap<QChar, QColor> colors;
    colors['R'] = QColor("#FF0000"); colors['B'] = QColor("#0000FF");
    colors['G'] = QColor("#00FF00"); colors['L'] = QColor("#00CED1");
    colors['D'] = QColor("#006400"); colors['Y'] = QColor("#FFFF00");
    colors['W'] = QColor("#FFFFFF"); colors['M'] = QColor("#FF00FF");
    colors['K'] = QColor("#000000"); colors['O'] = QColor("#FF8C00");

    const QRegularExpression expression("\"([R_BGLDYWMKO]{32})\"");
    auto matches = expression.globalMatch(content);
    int row = 0;
    while (matches.hasNext() && row < 32) {
        const QString pixels = matches.next().captured(1);
        for (int column = 0; column < 32; ++column) {
            const QChar pixel = pixels.at(column);
            if (colors.contains(pixel)) {
                ui->pixel_canvas->setPixelColor(row, column, colors[pixel]);
            }
        }
        ++row;
    }
    ui->pixel_canvas->refresh();
}

void EditorWindow::showAboutDialog() {
    TerminalAboutDialog::showAbout(
        this, cppcrosshair::i18n::qt("editor.about.description"));
}
