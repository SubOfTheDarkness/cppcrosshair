#pragma once

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>
#include <sys/stat.h>
#include <unistd.h>

namespace cppcrosshair {

struct Config {
    std::string xpmPath;
    int offsetX = 0;
    int offsetY = 0;
    std::string language = "system";
};

inline std::string configDirectory() {
    const char* xdgConfig = std::getenv("XDG_CONFIG_HOME");
    if (xdgConfig && *xdgConfig) {
        return std::string(xdgConfig) + "/cppcrosshair";
    }

    const char* home = std::getenv("HOME");
    if (home && *home) {
        return std::string(home) + "/.config/cppcrosshair";
    }

    return "./.config/cppcrosshair";
}

inline std::string trim(std::string value) {
    const auto first = std::find_if_not(value.begin(), value.end(),
        [](unsigned char ch) { return std::isspace(ch) != 0; });
    const auto last = std::find_if_not(value.rbegin(), value.rend(),
        [](unsigned char ch) { return std::isspace(ch) != 0; }).base();

    if (first >= last) {
        return {};
    }
    return std::string(first, last);
}

inline Config loadConfig() {
    Config config;
    const std::string directory = configDirectory();
    config.xpmPath = directory + "/crosshair.xpm";

    std::ifstream file(directory + "/config.ini");
    if (!file.is_open()) {
        return config;
    }

    std::string line;
    while (std::getline(file, line)) {
        line = trim(line);
        if (line.empty() || line[0] == '#' || line[0] == ';' || line[0] == '[') {
            continue;
        }

        const std::size_t separator = line.find('=');
        if (separator == std::string::npos) {
            continue;
        }

        const std::string key = trim(line.substr(0, separator));
        const std::string value = trim(line.substr(separator + 1));

        try {
            if (key == "xpm_path" && !value.empty()) {
                config.xpmPath = value;
            } else if (key == "offset_x") {
                config.offsetX = std::stoi(value);
            } else if (key == "offset_y") {
                config.offsetY = std::stoi(value);
            } else if (key == "language" &&
                       (value == "system" || value == "en" || value == "ru")) {
                config.language = value;
            }
            // The legacy "hotkey" key is intentionally ignored.
        } catch (...) {
            // Keep the default value for malformed numeric settings.
        }
    }

    return config;
}

inline bool saveConfig(const Config& config) {
    const std::filesystem::path directory(configDirectory());
    std::error_code error;
    std::filesystem::create_directories(directory, error);
    if (error) {
        return false;
    }

    const std::filesystem::path destination = directory / "config.ini";
    const std::filesystem::path temporary =
        directory / ("config.ini.tmp." + std::to_string(static_cast<unsigned long>(getpid())));

    {
        std::ofstream file(temporary, std::ios::trunc);
        if (!file.is_open()) {
            return false;
        }

        file << "[General]\n";
        file << "language = " << config.language << "\n";
        file << "\n[Overlay]\n";
        file << "xpm_path = " << config.xpmPath << "\n";
        file << "offset_x = " << config.offsetX << "\n";
        file << "offset_y = " << config.offsetY << "\n";
        file.flush();
        if (!file.good()) {
            file.close();
            std::filesystem::remove(temporary, error);
            return false;
        }
    }

    chmod(temporary.c_str(), 0600);
    std::filesystem::rename(temporary, destination, error);
    if (error) {
        std::filesystem::remove(temporary, error);
        return false;
    }

    return true;
}

} // namespace cppcrosshair
