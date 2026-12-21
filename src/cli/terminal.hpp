#pragma once

#include <iostream>

#ifdef _WIN32
#include <conio.h>
#include <windows.h>
#else
#include <poll.h>
#include <termios.h>
#include <unistd.h>
#endif

namespace cppcrosshair::terminal {

class Session final {
public:
    Session() {
#ifdef _WIN32
        input_ = GetStdHandle(STD_INPUT_HANDLE);
        output_ = GetStdHandle(STD_OUTPUT_HANDLE);
        if (input_ == INVALID_HANDLE_VALUE || output_ == INVALID_HANDLE_VALUE ||
            !GetConsoleMode(input_, &inputMode_) ||
            !GetConsoleMode(output_, &outputMode_)) {
            return;
        }
        DWORD newInputMode = inputMode_ & ~(ENABLE_LINE_INPUT | ENABLE_ECHO_INPUT | ENABLE_PROCESSED_INPUT);
        if (!SetConsoleMode(input_, newInputMode)) return;
        outputCodePage_ = GetConsoleOutputCP();
        SetConsoleOutputCP(CP_UTF8);
        SetConsoleMode(output_, outputMode_ | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
        active_ = true;
#else
        if (!isatty(STDIN_FILENO) || !isatty(STDOUT_FILENO) ||
            tcgetattr(STDIN_FILENO, &original_) != 0) {
            return;
        }
        termios raw = original_;
        raw.c_lflag &= static_cast<tcflag_t>(~(ICANON | ECHO | ISIG));
        raw.c_cc[VMIN] = 0;
        raw.c_cc[VTIME] = 0;
        if (tcsetattr(STDIN_FILENO, TCSANOW, &raw) != 0) return;
        active_ = true;
#endif
        std::cout << "\x1b[?25l\x1b[?1049h" << std::flush;
    }

    ~Session() {
        if (!active_) return;
        std::cout << "\x1b[?1049l\x1b[?25h" << std::flush;
#ifdef _WIN32
        SetConsoleMode(input_, inputMode_);
        SetConsoleMode(output_, outputMode_);
        if (outputCodePage_ != 0) SetConsoleOutputCP(outputCodePage_);
#else
        tcsetattr(STDIN_FILENO, TCSANOW, &original_);
#endif
    }

    bool active() const { return active_; }

    int readKey(int waitMs = 100) {
        if (!active_) return -1;
#ifdef _WIN32
        const ULONGLONG deadline = GetTickCount64() + static_cast<ULONGLONG>(waitMs);
        while (!_kbhit()) {
            if (GetTickCount64() >= deadline) return -1;
            Sleep(5);
        }
        int key = _getch();
        if (key == 0 || key == 224) {
            const int extended = _getch();
            if (extended == 72) return 1001;
            if (extended == 80) return 1002;
            if (extended == 75) return 1003;
            if (extended == 77) return 1004;
            return -1;
        }
        if (key == 13) return 10;
        if (key == 27) return 27;
        return key;
#else
        pollfd descriptor{STDIN_FILENO, POLLIN, 0};
        if (poll(&descriptor, 1, waitMs) <= 0 || !(descriptor.revents & POLLIN)) {
            return -1;
        }
        unsigned char key = 0;
        if (read(STDIN_FILENO, &key, 1) != 1) return -1;
        if (key != 27) return key == '\r' ? 10 : key;
        pollfd continuation{STDIN_FILENO, POLLIN, 0};
        if (poll(&continuation, 1, 25) <= 0) return 27;
        unsigned char second = 0;
        if (read(STDIN_FILENO, &second, 1) != 1 || second != '[') return 27;
        if (poll(&continuation, 1, 25) <= 0) return 27;
        unsigned char third = 0;
        if (read(STDIN_FILENO, &third, 1) != 1) return 27;
        if (third == 'A') return 1001;
        if (third == 'B') return 1002;
        if (third == 'D') return 1003;
        if (third == 'C') return 1004;
        return -1;
#endif
    }

private:
    bool active_ = false;
#ifdef _WIN32
    HANDLE input_ = INVALID_HANDLE_VALUE;
    HANDLE output_ = INVALID_HANDLE_VALUE;
    DWORD inputMode_ = 0;
    DWORD outputMode_ = 0;
    UINT outputCodePage_ = 0;
#else
    termios original_{};
#endif
};

} // namespace cppcrosshair::terminal
