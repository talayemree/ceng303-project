#include "sis/logger.hpp"

#include <cstdlib>
#include <fstream>
#include <iostream>
#include <regex>
#include <utility>

namespace sis {

Logger::Logger(std::string path) : path_(std::move(path)) {}

void Logger::write(const std::string& level, const std::string& msg) {
    std::ofstream out(path_, std::ios::app);
    if (!out) {
        // logging should never break the actual command, just warn once
        if (!warned_) {
            std::cerr << "sis: warning: can not write log file " << path_ << "\n";
            warned_ = true;
        }
        return;
    }
    out << format_log_line(std::time(nullptr), level, mask_secrets(msg)) << "\n";
}

std::string log_path_from_env() {
    if (const char* p = std::getenv("SIS_LOG_FILE"); p != nullptr && *p != '\0') {
        return p;
    }
    if (const char* home = std::getenv("HOME"); home != nullptr && *home != '\0') {
        return std::string(home) + "/sis.log";
    }
    return "sis.log";
}

std::string format_log_line(std::time_t when, const std::string& level, const std::string& msg) {
    std::tm tm{};
    gmtime_r(&when, &tm);
    char stamp[32];
    std::strftime(stamp, sizeof(stamp), "%Y-%m-%dT%H:%M:%SZ", &tm);

    std::string lvl = level;
    if (lvl.size() < 5) lvl.resize(5, ' ');  // so the messages line up
    return std::string(stamp) + " " + lvl + " " + msg;
}

std::string mask_secrets(const std::string& text) {
    static const std::regex key_value(R"((password|passwd)(\s*[=:]\s*)('[^']*'|"[^"]*"|\S+))",
                                      std::regex::icase);
    static const std::regex flag(R"((--password|--passwd)\s+(\S+))", std::regex::icase);

    std::string out = std::regex_replace(text, key_value, "$1$2***");
    return std::regex_replace(out, flag, "$1 ***");
}

}  // namespace sis
