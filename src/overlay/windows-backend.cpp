#include "overlay-backend.hpp"
#include "config.hpp"
#include "ipc.hpp"
#include "i18n.hpp"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <QCoreApplication>
#include <QEventLoop>
#include <QImage>
#include <QTimer>
#include <QString>

#include <cstring>
#include <iostream>
#include <string>

namespace {

class Win32OverlayWindow final {
public:
    Win32OverlayWindow() = default;
    Win32OverlayWindow(const Win32OverlayWindow&) = delete;
    Win32OverlayWindow& operator=(const Win32OverlayWindow&) = delete;

    ~Win32OverlayWindow() {
        if (window_) {
            DestroyWindow(window_);
            window_ = nullptr;
        }
        if (memoryDc_ && previousBitmap_) {
            SelectObject(memoryDc_, previousBitmap_);
        }
        if (bitmap_) {
            DeleteObject(bitmap_);
            bitmap_ = nullptr;
        }
        if (memoryDc_) {
            DeleteDC(memoryDc_);
            memoryDc_ = nullptr;
        }
    }

    bool create(const QImage& source, int offsetX, int offsetY, QString* error) {
        if (source.isNull() || source.width() <= 0 || source.height() <= 0 ||
            source.width() > 16384 || source.height() > 16384) {
            setError(error, QStringLiteral("Crosshair image has invalid dimensions"));
            return false;
        }

        image_ = source.convertToFormat(QImage::Format_ARGB32_Premultiplied);
        offsetX_ = offsetX;
        offsetY_ = offsetY;
        if (image_.isNull()) {
            setError(error, QStringLiteral("Could not convert crosshair image"));
            return false;
        }

        if (!createBitmap(error) || !createNativeWindow(error)) {
            return false;
        }
        if (!updatePosition(error)) {
            return false;
        }

        ShowWindow(window_, SW_SHOWNOACTIVATE);
        visible_ = true;
        SetWindowPos(window_, HWND_TOPMOST, 0, 0, 0, 0,
                     SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
        return true;
    }

    bool setVisible(bool visible) {
        if (!window_) {
            return false;
        }

        visible_ = visible;
        if (visible_) {
            ShowWindow(window_, SW_SHOWNOACTIVATE);
            SetWindowPos(window_, HWND_TOPMOST, 0, 0, 0, 0,
                         SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
        } else {
            ShowWindow(window_, SW_HIDE);
        }
        return true;
    }

    bool isVisible() const noexcept { return visible_; }
    bool isRunning() const noexcept { return running_; }

    void closeRequested() noexcept { running_ = false; }

    void handleMessage(UINT message, WPARAM wParam) {
        switch (message) {
        case WM_DISPLAYCHANGE:
        case WM_DPICHANGED:
            updatePosition(nullptr);
            break;
        case WM_ENDSESSION:
            if (wParam != 0) {
                running_ = false;
            }
            break;
        default:
            break;
        }
    }

    static LRESULT CALLBACK windowProcedure(HWND hwnd, UINT message,
                                             WPARAM wParam, LPARAM lParam) {
        auto* self = reinterpret_cast<Win32OverlayWindow*>(
            GetWindowLongPtrW(hwnd, GWLP_USERDATA));

        if (message == WM_NCCREATE) {
            const auto* create =
                reinterpret_cast<const CREATESTRUCTW*>(lParam);
            self = static_cast<Win32OverlayWindow*>(create->lpCreateParams);
            if (self) {
                self->window_ = hwnd;
                SetWindowLongPtrW(hwnd, GWLP_USERDATA,
                                  reinterpret_cast<LONG_PTR>(self));
            }
        }

        if (self) {
            if (message == WM_NCHITTEST) {
                return HTTRANSPARENT;
            }
            if (message == WM_MOUSEACTIVATE) {
                return MA_NOACTIVATE;
            }
            if (message == WM_CLOSE) {
                self->closeRequested();
                return 0;
            }
            self->handleMessage(message, wParam);
        }

        if (message == WM_NCDESTROY) {
            if (self) {
                self->window_ = nullptr;
            }
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
        }

        return DefWindowProcW(hwnd, message, wParam, lParam);
    }

private:
    static void setError(QString* target, const QString& message) {
        if (target) {
            *target = message;
        }
    }

    static QString win32Error(const QString& operation) {
        return operation + QStringLiteral(" (Win32 error %1)")
            .arg(static_cast<unsigned long>(GetLastError()));
    }

    bool createBitmap(QString* error) {
        HDC screenDc = GetDC(nullptr);
        if (!screenDc) {
            setError(error, win32Error(QStringLiteral("Could not acquire screen DC")));
            return false;
        }

        memoryDc_ = CreateCompatibleDC(screenDc);
        if (!memoryDc_) {
            ReleaseDC(nullptr, screenDc);
            setError(error, win32Error(QStringLiteral("Could not create memory DC")));
            return false;
        }

        BITMAPINFO bitmapInfo {};
        bitmapInfo.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bitmapInfo.bmiHeader.biWidth = image_.width();
        bitmapInfo.bmiHeader.biHeight = -image_.height();
        bitmapInfo.bmiHeader.biPlanes = 1;
        bitmapInfo.bmiHeader.biBitCount = 32;
        bitmapInfo.bmiHeader.biCompression = BI_RGB;

        void* pixels = nullptr;
        bitmap_ = CreateDIBSection(screenDc, &bitmapInfo, DIB_RGB_COLORS,
                                   &pixels, nullptr, 0);
        ReleaseDC(nullptr, screenDc);

        if (!bitmap_ || !pixels) {
            setError(error, win32Error(QStringLiteral("Could not create alpha bitmap")));
            return false;
        }

        previousBitmap_ = SelectObject(memoryDc_, bitmap_);
        if (!previousBitmap_ || previousBitmap_ == HGDI_ERROR) {
            previousBitmap_ = nullptr;
            setError(error, win32Error(QStringLiteral("Could not select alpha bitmap")));
            return false;
        }

        const std::size_t rowBytes =
            static_cast<std::size_t>(image_.width()) * 4U;
        auto* destination = static_cast<unsigned char*>(pixels);
        for (int row = 0; row < image_.height(); ++row) {
            std::memcpy(destination + static_cast<std::size_t>(row) * rowBytes,
                        image_.constScanLine(row), rowBytes);
        }
        return true;
    }

    bool createNativeWindow(QString* error) {
        HINSTANCE instance = GetModuleHandleW(nullptr);
        constexpr wchar_t className[] = L"CppCrosshairWin32Overlay";

        WNDCLASSEXW windowClass {};
        windowClass.cbSize = sizeof(windowClass);
        windowClass.lpfnWndProc = &Win32OverlayWindow::windowProcedure;
        windowClass.hInstance = instance;
        windowClass.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        windowClass.lpszClassName = className;

        if (!RegisterClassExW(&windowClass) &&
            GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
            setError(error, win32Error(QStringLiteral("Could not register overlay window")));
            return false;
        }

        constexpr DWORD extendedStyle =
            WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW;
        window_ = CreateWindowExW(
            extendedStyle, className, L"CppCrosshair Overlay", WS_POPUP,
            0, 0, image_.width(), image_.height(),
            nullptr, nullptr, instance, this);

        if (!window_) {
            setError(error, win32Error(QStringLiteral("Could not create overlay window")));
            return false;
        }
        return true;
    }

    bool updatePosition(QString* error) {
        if (!window_ || !memoryDc_) {
            setError(error, QStringLiteral("Overlay window is not initialized"));
            return false;
        }

        MONITORINFO info {};
        info.cbSize = sizeof(info);
        const BOOL foundPrimary = EnumDisplayMonitors(
            nullptr, nullptr,
            [](HMONITOR monitor, HDC, LPRECT, LPARAM data) -> BOOL {
                auto* monitorInfo = reinterpret_cast<MONITORINFO*>(data);
                MONITORINFO candidate {};
                candidate.cbSize = sizeof(candidate);
                if (GetMonitorInfoW(monitor, &candidate) &&
                    (candidate.dwFlags & MONITORINFOF_PRIMARY) != 0) {
                    *monitorInfo = candidate;
                    return FALSE;
                }
                return TRUE;
            },
            reinterpret_cast<LPARAM>(&info));
        if (foundPrimary == FALSE &&
            (info.dwFlags & MONITORINFOF_PRIMARY) == 0) {
            setError(error, win32Error(QStringLiteral("Could not query primary monitor")));
            return false;
        }
        if ((info.dwFlags & MONITORINFOF_PRIMARY) == 0) {
            setError(error, QStringLiteral("Windows did not report a primary monitor"));
            return false;
        }

        const RECT bounds = info.rcMonitor;
        const int x = bounds.left +
            ((bounds.right - bounds.left - image_.width()) / 2) + offsetX_;
        const int y = bounds.top +
            ((bounds.bottom - bounds.top - image_.height()) / 2) + offsetY_;

        POINT destination {x, y};
        POINT source {0, 0};
        SIZE size {image_.width(), image_.height()};
        BLENDFUNCTION blend {};
        blend.BlendOp = AC_SRC_OVER;
        blend.SourceConstantAlpha = 255;
        blend.AlphaFormat = AC_SRC_ALPHA;

        HDC screenDc = GetDC(nullptr);
        if (!screenDc) {
            setError(error, win32Error(QStringLiteral("Could not acquire screen DC")));
            return false;
        }

        const BOOL updated = UpdateLayeredWindow(
            window_, screenDc, &destination, &size, memoryDc_, &source,
            0, &blend, ULW_ALPHA);
        ReleaseDC(nullptr, screenDc);
        if (!updated) {
            setError(error, win32Error(QStringLiteral("Could not update layered window")));
            return false;
        }

        if (visible_) {
            SetWindowPos(window_, HWND_TOPMOST, x, y, image_.width(), image_.height(),
                         SWP_NOACTIVATE | SWP_SHOWWINDOW);
        } else {
            SetWindowPos(window_, HWND_TOPMOST, x, y, image_.width(), image_.height(),
                         SWP_NOACTIVATE | SWP_NOREDRAW);
        }
        return true;
    }

    HWND window_ = nullptr;
    HDC memoryDc_ = nullptr;
    HBITMAP bitmap_ = nullptr;
    HGDIOBJ previousBitmap_ = nullptr;
    QImage image_;
    int offsetX_ = 0;
    int offsetY_ = 0;
    bool visible_ = false;
    bool running_ = true;
};

} // namespace

int runWin32Overlay() {
    using cppcrosshair::ipc::Service;

    const cppcrosshair::Config config = cppcrosshair::loadConfig();
    const QString imagePath =
        QString::fromUtf8(config.xpmPath.data(),
                          static_cast<qsizetype>(config.xpmPath.size()));
    const QImage image(imagePath);
    if (image.isNull()) {
        std::cerr << "Could not load crosshair image: "
                  << imagePath.toStdString() << "\n";
        return 1;
    }

    Win32OverlayWindow window;
    QString error;
    if (!window.create(image, config.offsetX, config.offsetY, &error)) {
        std::cerr << error.toStdString() << "\n";
        return 1;
    }

    cppcrosshair::ipc::LocalServer server;
    if (!server.listen(Service::Overlay, [&](const std::string& command) -> std::string {
            if (command == "STATUS" || command == "PING") {
                return std::string("OK running backend=win32 ") +
                       (window.isVisible() ? "visible" : "hidden");
            }

            if (command == "SHOW" || command == "HIDE" || command == "TOGGLE") {
                const bool visible = command == "SHOW"
                    ? true
                    : command == "HIDE" ? false : !window.isVisible();
                if (!window.setVisible(visible)) {
                    return "ERR could not change overlay visibility";
                }
                return std::string("OK ") + (visible ? "visible" : "hidden");
            }

            if (command == "RELOAD_LANGUAGE") {
                if (auto* application = QCoreApplication::instance()) {
                    cppcrosshair::i18n::installTranslations(
                        *application, cppcrosshair::loadConfig().language);
                    return "OK language reloaded";
                }
                return "ERR translation app unavailable";
            }

            if (command == "STOP") {
                QTimer::singleShot(10, QCoreApplication::instance(),
                                   [&window]() { window.closeRequested(); });
                return "OK stopping";
            }

            return "ERR unknown command";
        })) {
        std::cerr << "Could not start overlay IPC server: "
                  << server.errorString().toStdString() << "\n";
        return 1;
    }

    while (cppcrosshairOverlayRunning && window.isRunning()) {
        MSG message {};
        while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) {
            if (message.message == WM_QUIT) {
                window.closeRequested();
                break;
            }
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }

        QCoreApplication::processEvents(QEventLoop::AllEvents, 5);
        Sleep(10);
    }

    return 0;
}
