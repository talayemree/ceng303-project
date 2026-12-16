#ifndef SIS_VALIDATION_HPP
#define SIS_VALIDATION_HPP

#include <cstddef>
#include <optional>
#include <string>

#include "sis/student.hpp"

namespace sis {

// All validate_* functions return an error message, or std::nullopt if the
// value is fine.
std::optional<std::string> validate_id(const std::string& id);
std::optional<std::string> validate_name(const std::string& field, const std::string& value);
std::optional<std::string> validate_dept(const std::string& dept);
std::optional<std::string> validate_email(const std::string& email);
std::optional<std::string> validate_student(const Student& s);

std::string trim(const std::string& s);
std::string to_upper(std::string s);
std::string to_lower(std::string s);

// number of characters (not bytes) in a UTF-8 string, so "Şahin" is 5
std::size_t utf8_length(const std::string& s);

}  // namespace sis

#endif  // SIS_VALIDATION_HPP
