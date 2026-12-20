#pragma once

#include <QWidget>

class QEvent;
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

protected:
    void changeEvent(QEvent* event) override;

private:
    Ui::overlay_editor_window* ui;
    void setupPalette();
    void retranslateUi();
    void updateWindowTitle();
    void loadXpmFile();
};
