#pragma once
#include <cerrno>
#include <cstring>
#include <functional>
#include <string>
#include <sys/file.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <poll.h>
#include <fcntl.h>
#include <unistd.h>
#include <cstdlib>

namespace cppcrosshair::ipc {
enum class Service { Overlay, Editor };
inline const char* serviceName(Service service) { return service == Service::Overlay ? "overlay" : "editor"; }
inline std::string runtimeDirectory() {
    const char* runtime = std::getenv("XDG_RUNTIME_DIR");
    if (runtime && *runtime) return std::string(runtime) + "/cppcrosshair";
    return "/tmp/cppcrosshair-" + std::to_string(static_cast<unsigned long>(getuid()));
}
inline bool ensureRuntimeDirectory() {
    const std::string path = runtimeDirectory();
    if (mkdir(path.c_str(), 0700) != 0 && errno != EEXIST) return false;
    struct stat info {};
    if (lstat(path.c_str(), &info) != 0 || !S_ISDIR(info.st_mode) || info.st_uid != getuid()) {
        errno = EPERM; return false;
    }
    return (info.st_mode & 0077) == 0 || chmod(path.c_str(), 0700) == 0;
}
inline std::string socketPath(Service service) { return runtimeDirectory() + "/" + serviceName(service) + ".sock"; }
inline std::string lockPath(Service service) { return runtimeDirectory() + "/" + serviceName(service) + ".lock"; }

class InstanceLock {
public:
    InstanceLock() = default;
    InstanceLock(const InstanceLock&) = delete;
    InstanceLock& operator=(const InstanceLock&) = delete;
    ~InstanceLock() { if (fd_ >= 0) { flock(fd_, LOCK_UN); close(fd_); } }
    bool acquire(Service service) {
        if (fd_ >= 0 || !ensureRuntimeDirectory()) return false;
        fd_ = open(lockPath(service).c_str(), O_CREAT | O_RDWR | O_CLOEXEC, 0600);
        if (fd_ < 0) return false;
        if (flock(fd_, LOCK_EX | LOCK_NB) != 0) { close(fd_); fd_ = -1; return false; }
        return true;
    }
private:
    int fd_ = -1;
};

inline int createServer(Service service) {
    if (!ensureRuntimeDirectory()) return -1;
    const std::string path = socketPath(service);
    sockaddr_un address {};
    if (path.size() >= sizeof(address.sun_path)) { errno = ENAMETOOLONG; return -1; }
    const int fd = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
    if (fd < 0) return -1;
    address.sun_family = AF_UNIX;
    std::strncpy(address.sun_path, path.c_str(), sizeof(address.sun_path) - 1);
    unlink(path.c_str());
    if (bind(fd, reinterpret_cast<sockaddr*>(&address), sizeof(address)) != 0 ||
        chmod(path.c_str(), 0600) != 0 || listen(fd, 8) != 0) {
        close(fd); unlink(path.c_str()); return -1;
    }
    return fd;
}
inline void closeServer(Service service, int fd) {
    if (fd >= 0) close(fd);
    unlink(socketPath(service).c_str());
}
inline bool writeAll(int fd, const char* data, std::size_t size) {
    std::size_t sent = 0;
    while (sent < size) {
        const ssize_t count = send(fd, data + sent, size - sent, MSG_NOSIGNAL);
        if (count < 0) { if (errno == EINTR) continue; return false; }
        if (count == 0) return false;
        sent += static_cast<std::size_t>(count);
    }
    return true;
}
inline bool request(Service service, const std::string& command, std::string& response, int timeoutMs = 1200) {
    response.clear();
    const std::string path = socketPath(service);
    sockaddr_un address {};
    if (path.size() >= sizeof(address.sun_path)) return false;
    const int fd = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
    if (fd < 0) return false;
    timeval timeout {};
    timeout.tv_sec = timeoutMs / 1000;
    timeout.tv_usec = (timeoutMs % 1000) * 1000;
    setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
    setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout));
    address.sun_family = AF_UNIX;
    std::strncpy(address.sun_path, path.c_str(), sizeof(address.sun_path) - 1);
    if (connect(fd, reinterpret_cast<sockaddr*>(&address), sizeof(address)) != 0) { close(fd); return false; }
    const std::string message = command + "\n";
    if (!writeAll(fd, message.data(), message.size())) { close(fd); return false; }
    char buffer[256];
    while (response.size() < 4096) {
        const ssize_t count = recv(fd, buffer, sizeof(buffer), 0);
        if (count < 0) { if (errno == EINTR) continue; break; }
        if (count == 0) break;
        response.append(buffer, static_cast<std::size_t>(count));
        const auto newline = response.find('\n');
        if (newline != std::string::npos) { response.erase(newline); break; }
    }
    close(fd);
    return !response.empty();
}
inline bool serveOne(int serverFd, int timeoutMs,
                     const std::function<std::string(const std::string&)>& handler) {
    pollfd descriptor {};
    descriptor.fd = serverFd; descriptor.events = POLLIN;
    const int ready = poll(&descriptor, 1, timeoutMs);
    if (ready <= 0 || !(descriptor.revents & POLLIN)) return false;
    const int client = accept4(serverFd, nullptr, nullptr, SOCK_CLOEXEC);
    if (client < 0) return false;
    timeval timeout {}; timeout.tv_sec = 2;
    setsockopt(client, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
    setsockopt(client, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout));
    std::string command;
    char character = '\0';
    while (command.size() < 256) {
        const ssize_t count = recv(client, &character, 1, 0);
        if (count <= 0 || character == '\n') break;
        if (character != '\r') command.push_back(character);
    }
    const std::string response = (command.empty() ? "ERR empty command" : handler(command)) + "\n";
    writeAll(client, response.data(), response.size());
    close(client);
    return true;
}
} // namespace cppcrosshair::ipc
