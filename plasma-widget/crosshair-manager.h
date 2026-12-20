#pragma once
#include <QObject>
#include <QString>
#include <QStringList>
class CrosshairManager : public QObject {
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(bool isRunning READ isRunning NOTIFY isRunningChanged)
public:
    explicit CrosshairManager(QObject* parent = nullptr);
    bool isRunning() const;
public slots:
    void checkProcess();
    void toggleOverlay();
    void openEditorApp();
signals:
    void isRunningChanged(bool running);
    void logMessage(const QString& message);
private:
    bool running_ = false;
    bool runCommand(const QStringList& arguments);
};