#pragma once

#include "app-paths.hpp"

#include <QByteArray>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFileDevice>
#include <QHash>
#include <QLocalServer>
#include <QLocalSocket>
#include <QLockFile>
#include <QSet>
#include <QStandardPaths>
#include <QTimer>
#include <QtGlobal>

#include <functional>
#include <memory>
#include <string>

namespace cppcrosshair::ipc {

enum class Service { Overlay, Editor };

inline const char* serviceName(Service service) {
    return service == Service::Overlay ? "overlay" : "editor";
}

inline QString runtimeDirectory() {
#ifdef Q_OS_WIN
    return {};
#else
    QString directory;
    uint expectedOwner = 0;
    const QString xdgRuntime = qEnvironmentVariable("XDG_RUNTIME_DIR");
    if (!xdgRuntime.isEmpty()) {
        expectedOwner = QFileInfo(xdgRuntime).ownerId();
        directory = QDir(xdgRuntime).filePath(QStringLiteral("cppcrosshair"));
    } else {
        const QString home =
            QStandardPaths::writableLocation(QStandardPaths::HomeLocation);
        const QFileInfo homeInfo(home);
        expectedOwner = homeInfo.ownerId();
        const QString temporary =
            QStandardPaths::writableLocation(QStandardPaths::TempLocation);
        directory = QDir(temporary).filePath(
            QStringLiteral("cppcrosshair-%1").arg(expectedOwner));
    }

    if (directory.isEmpty() || !QDir().mkpath(directory)) {
        return {};
    }

    QFileInfo directoryInfo(directory);
    if (!directoryInfo.isDir() || directoryInfo.isSymLink() ||
        directoryInfo.ownerId() != expectedOwner) {
        return {};
    }

    const QFileDevice::Permissions ownerOnly =
        QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner;
    if (!QFile::setPermissions(directory, ownerOnly)) {
        return {};
    }

    directoryInfo.refresh();
    if (!directoryInfo.isDir() || directoryInfo.isSymLink() ||
        directoryInfo.ownerId() != expectedOwner) {
        return {};
    }

    return directory;
#endif
}

inline QString serverName(Service service) {
#ifdef Q_OS_WIN
    const QByteArray identity =
        QDir::homePath().toUtf8() + '\n' + qEnvironmentVariable("SESSIONNAME").toUtf8();
    const QByteArray hash =
        QCryptographicHash::hash(identity, QCryptographicHash::Sha256)
            .toHex().left(20);
    return QStringLiteral("cppcrosshair_%1_%2")
        .arg(QString::fromLatin1(hash), QString::fromLatin1(serviceName(service)));
#else
    const QString directory = runtimeDirectory();
    if (directory.isEmpty()) {
        return {};
    }
    return QDir(directory).filePath(
        QString::fromLatin1(serviceName(service)) + QStringLiteral(".sock"));
#endif
}

class InstanceLock final {
public:
    InstanceLock() = default;
    InstanceLock(const InstanceLock&) = delete;
    InstanceLock& operator=(const InstanceLock&) = delete;

    bool acquire(Service service) {
        if (lock_) {
            return false;
        }

#ifdef Q_OS_WIN
        const QString directory = AppPaths::stateDirectory();
        if (!AppPaths::ensureDirectory(directory)) {
            return false;
        }
#else
        const QString directory = runtimeDirectory();
        if (directory.isEmpty()) {
            return false;
        }
#endif

        const QString path = QDir(directory).filePath(
            QString::fromLatin1(serviceName(service)) + QStringLiteral(".lock"));
        lock_ = std::make_unique<QLockFile>(path);
        // Keep Qt's PID/host-based stale-lock recovery for crashed processes.
        if (!lock_->tryLock(0)) {
            lock_.reset();
            return false;
        }
        return true;
    }

private:
    std::unique_ptr<QLockFile> lock_;
};

class LocalServer final : public QObject {
public:
    using Handler = std::function<std::string(const std::string&)>;

    explicit LocalServer(QObject* parent = nullptr)
        : QObject(parent) {
        connect(&server_, &QLocalServer::newConnection,
                this, [this]() { acceptConnections(); });
    }

    LocalServer(const LocalServer&) = delete;
    LocalServer& operator=(const LocalServer&) = delete;

    ~LocalServer() override {
        close();
    }

    bool listen(Service service, Handler handler) {
        close();
        handler_ = std::move(handler);
        name_ = serverName(service);
        if (name_.isEmpty()) {
            error_ = QStringLiteral("Could not determine a local IPC endpoint");
            return false;
        }

        server_.setSocketOptions(QLocalServer::UserAccessOption);
        if (server_.listen(name_)) {
            return true;
        }

        // Do not unlink a live server. Probe first, and remove only a stale endpoint.
        QLocalSocket probe;
        probe.connectToServer(name_);
        if (probe.waitForConnected(100)) {
            error_ = QStringLiteral("Another component is already listening");
            probe.disconnectFromServer();
            return false;
        }

        QLocalServer::removeServer(name_);
        if (!server_.listen(name_)) {
            error_ = server_.errorString();
            return false;
        }
        return true;
    }

    QString errorString() const {
        return error_;
    }

    void close() {
        for (QLocalSocket* socket : sockets_) {
            if (socket) {
                socket->abort();
            }
        }
        sockets_.clear();
        requestBuffers_.clear();
        const bool ownedEndpoint = server_.isListening();
        server_.close();
        if (ownedEndpoint && !name_.isEmpty()) {
            QLocalServer::removeServer(name_);
        }
        name_.clear();
        handler_ = {};
    }

private:
    void acceptConnections() {
        while (server_.hasPendingConnections()) {
            QLocalSocket* socket = server_.nextPendingConnection();
            if (!socket) {
                continue;
            }

            sockets_.insert(socket);
            requestBuffers_.insert(socket, {});
            connect(socket, &QLocalSocket::readyRead,
                    this, [this, socket]() { readRequest(socket); });
            connect(socket, &QLocalSocket::disconnected,
                    this, [this, socket]() {
                        sockets_.remove(socket);
                        requestBuffers_.remove(socket);
                        socket->deleteLater();
                    });

            // A client that connects but never sends a complete request must not
            // keep a server-side socket alive indefinitely.
            QTimer::singleShot(3000, socket, [this, socket]() {
                if (requestBuffers_.contains(socket)) {
                    requestBuffers_.remove(socket);
                    sockets_.remove(socket);
                    socket->abort();
                }
            });

            if (socket->bytesAvailable() > 0) {
                readRequest(socket);
            }
        }
    }

    void sendResponse(QLocalSocket* socket, const QByteArray& response) {
        requestBuffers_.remove(socket);
        QByteArray payload = response;
        payload.append('\n');
        socket->write(payload);
        socket->flush();
        socket->disconnectFromServer();
    }

    void readRequest(QLocalSocket* socket) {
        auto it = requestBuffers_.find(socket);
        if (it == requestBuffers_.end()) {
            return;
        }

        it.value().append(socket->readAll());
        const qsizetype newline = it.value().indexOf('\n');
        if (newline < 0) {
            if (it.value().size() > 256) {
                sendResponse(socket, QByteArrayLiteral("ERR request too long"));
            }
            return;
        }
        if (newline > 256) {
            sendResponse(socket, QByteArrayLiteral("ERR request too long"));
            return;
        }

        QByteArray request = it.value().left(newline);
        if (request.endsWith('\r')) {
            request.chop(1);
        }

        if (request.isEmpty()) {
            sendResponse(socket, QByteArrayLiteral("ERR empty command"));
            return;
        }

        std::string response;
        try {
            response = handler_
                ? handler_(std::string(request.constData(),
                                        static_cast<std::size_t>(request.size())))
                : "ERR server unavailable";
        } catch (...) {
            response = "ERR request handler failed";
        }

        sendResponse(socket, QByteArray(response.data(),
                                        static_cast<qsizetype>(response.size())));
    }

    QLocalServer server_;
    QString name_;
    QString error_;
    Handler handler_;
    QSet<QLocalSocket*> sockets_;
    QHash<QLocalSocket*, QByteArray> requestBuffers_;
};

inline bool request(Service service, const std::string& command,
                    std::string& response, int timeoutMs = 1200) {
    response.clear();
    const QString name = serverName(service);
    if (name.isEmpty()) {
        return false;
    }

    QLocalSocket socket;
    socket.connectToServer(name, QIODevice::ReadWrite);
    if (!socket.waitForConnected(timeoutMs)) {
        return false;
    }

    QByteArray message(command.data(), static_cast<qsizetype>(command.size()));
    message.append('\n');
    if (socket.write(message) != message.size() ||
        !socket.waitForBytesWritten(timeoutMs)) {
        return false;
    }

    QByteArray received;
    while (!received.contains('\n')) {
        if (!socket.waitForReadyRead(timeoutMs)) {
            return false;
        }
        received.append(socket.readAll());
        if (received.size() > 4096) {
            return false;
        }
    }

    const qsizetype newline = received.indexOf('\n');
    response.assign(received.constData(), static_cast<std::size_t>(newline));
    if (!response.empty() && response.back() == '\r') {
        response.pop_back();
    }
    return !response.empty();
}

} // namespace cppcrosshair::ipc
