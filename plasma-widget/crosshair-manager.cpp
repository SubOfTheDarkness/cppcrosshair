#include "crosshair-manager.h"
#include <QProcess>
#include <QStandardPaths>
#include <QTimer>
CrosshairManager::CrosshairManager(QObject* parent) : QObject(parent) {
    checkProcess();
    auto* timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, &CrosshairManager::checkProcess);
    timer->start(1000);
}
bool CrosshairManager::isRunning() const { return running_; }
bool CrosshairManager::runCommand(const QStringList& arguments) {
    const QString manager = QStandardPaths::findExecutable("cppcrosshair");
    if (manager.isEmpty()) { emit logMessage("cppcrosshair command was not found in PATH."); return false; }
    QProcess process;
    process.start(manager, arguments);
    if (!process.waitForStarted(1000) || !process.waitForFinished(5000)) {
        emit logMessage("cppcrosshair command did not finish."); return false;
    }
    const QString output = QString::fromUtf8(process.readAllStandardOutput()).trimmed();
    const QString error = QString::fromUtf8(process.readAllStandardError()).trimmed();
    if (!output.isEmpty()) emit logMessage(output);
    if (!error.isEmpty()) emit logMessage(error);
    return process.exitStatus() == QProcess::NormalExit && process.exitCode() == 0;
}
void CrosshairManager::checkProcess() {
    const QString manager = QStandardPaths::findExecutable("cppcrosshair");
    if (manager.isEmpty()) return;
    QProcess process;
    process.start(manager, {"overlay", "status"});
    if (!process.waitForFinished(1500)) return;
    const bool nowRunning = process.exitCode() == 0;
    if (running_ != nowRunning) { running_ = nowRunning; emit isRunningChanged(running_); }
}
void CrosshairManager::toggleOverlay() {
    runCommand({"overlay", running_ ? "stop" : "start"});
    checkProcess();
}
void CrosshairManager::openEditorApp() { runCommand({"editor", "start"}); }