#include "sis/validation.hpp"

#include <algorithm>
#include <cctype>
#include <regex>

namespace sis {

namespace {

constexpr std::size_t kMaxIdLength = 12;
constexpr std::size_t kMaxNameLength = 50;
constexpr std::size_t kMaxEmailLength = 100;

bool is_ascii_alpha(unsigned char c) { return std::isalpha(c) != 0 && c < 128; }

}  // namespace

std::string trim(const std::string& s) {
    const auto first = s.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) {
        return "";
    }
    const auto last = s.find_last_not_of(" \t\r\n");
    return s.substr(first, last - first + 1);
}

std::string to_upper(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return c < 128 ? std::toupper(c) : c; });
    return s;
}

std::string to_lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return c < 128 ? std::tolower(c) : c; });
    return s;
}

std::size_t utf8_length(const std::string& s) {
    // continuation bytes look like 10xxxxxx, count everything else
    return static_cast<std::size_t>(std::count_if(s.begin(), s.end(), [](unsigned char c) {
        return (c & 0xC0) != 0x80;
    }));
}

std::optional<std::string> validate_id(const std::string& id) {
    if (id.empty() || id.size() > kMaxIdLength) {
        return "student id must be 1-12 digits";
    }
    const bool digits_only = std::all_of(id.begin(), id.end(),
                                         [](unsigned char c) { return std::isdigit(c) != 0; });
    if (!digits_only) {
        return "student id must contain only digits";
    }
    return std::nullopt;
}

std::optional<std::string> validate_name(const std::string& field, const std::string& value) {
    if (trim(value).empty()) {
        return field + " can not be empty";
    }
    if (utf8_length(value) > kMaxNameLength) {
        return field + " can be at most 50 characters";
    }
    // non-ASCII bytes are allowed so Turkish letters (ç, ğ, ş, ...) work
    for (unsigned char c : value) {
        if (c >= 128 || is_ascii_alpha(c) || c == ' ' || c == '-' || c == '\'') {
            continue;
        }
        return field + " can only contain letters, spaces, - and '";
    }
    return std::nullopt;
}

std::optional<std::string> validate_dept(const std::string& dept) {
    if (dept.size() < 2 || dept.size() > 10) {
        return "dept must be 2-10 letters (e.g. CENG)";
    }
    if (!std::all_of(dept.begin(), dept.end(), is_ascii_alpha)) {
        return "dept must contain only letters (e.g. CENG)";
    }
    return std::nullopt;
}

std::optional<std::string> validate_email(const std::string& email) {
    static const std::regex pattern(R"(^[A-Za-z0-9._%+-]+@[A-Za-z0-9-]+(\.[A-Za-z0-9-]+)*\.[A-Za-z]{2,}$)");
    if (email.size() > kMaxEmailLength) {
        return "email can be at most 100 characters";
    }
    if (!std::regex_match(email, pattern)) {
        return "email '" + email + "' is not valid";
    }
    return std::nullopt;
}

std::optional<std::string> validate_student(const Student& s) {
    if (auto err = validate_id(s.id)) return err;
    if (auto err = validate_name("name", s.name)) return err;
    if (auto err = validate_name("surname", s.surname)) return err;
    if (auto err = validate_dept(s.dept)) return err;
    if (auto err = validate_email(s.email)) return err;
    return std::nullopt;
}

}  // namespace sis
