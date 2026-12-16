#ifndef SIS_LOGGER_HPP
#define SIS_LOGGER_HPP

#include <ctime>
#include <string>

namespace sis {

// Appends one line per command to a log file.
// The file comes from SIS_LOG_FILE, default is ~/sis.log
class Logger {
public:
    explicit Logger(std::string path);

    void info(const std::string& msg) { write("INFO", msg); }
    void error(const std::string& msg) { write("ERROR", msg); }

    const std::string& path() const { return path_; }

private:
    void write(const std::string& level, const std::string& msg);

    std::string path_;
    bool warned_ = false;
};

// SIS_LOG_FILE if set, otherwise $HOME/sis.log (or ./sis.log without HOME)
std::string log_path_from_env();

// "2026-12-12T10:15:00Z INFO  msg"
std::string format_log_line(std::time_t when, const std::string& level, const std::string& msg);

// hides anything that looks like a password (password=..., --password x)
// so it never ends up in the log file
std::string mask_secrets(const std::string& text);

}  // namespace sis

#endif  // SIS_LOGGER_HPP
