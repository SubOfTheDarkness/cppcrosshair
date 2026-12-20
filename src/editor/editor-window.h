#pragma once

#include <QWidget>
#include <QColor>
#include <memory>

namespace Ui { class overlay_editor_window; }

class EditorWindow : public QWidget {
    Q_OBJECT
public:
    explicit EditorWindow(QWidget* parent = nullptr);
    ~EditorWindow() override;

private slots:
    void saveXpmFile();
    void cancelChanges();
    void showAboutDialog();

private:
    Ui::overlay_editor_window* ui;
    void setupPalette();
    void loadXpmFile();
};
