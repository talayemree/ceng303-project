#ifndef SIS_REPOSITORY_HPP
#define SIS_REPOSITORY_HPP

#include <map>
#include <stdexcept>
#include <string>
#include <vector>

#include <pqxx/pqxx>

#include "sis/student.hpp"

namespace sis {

// thrown when the id or email is already used by another student
struct DuplicateError : std::runtime_error {
    using std::runtime_error::runtime_error;
};

// All database access for the students table. Every write runs in its own
// transaction (pqxx::work), so a failed command never leaves half changes.
class StudentRepository {
public:
    explicit StudentRepository(pqxx::connection& conn) : conn_(conn) {}

    void ensure_schema();
    void add(const Student& s);
    std::vector<Student> list();
    // fields: column -> new value, only name/surname/dept/email are allowed.
    // returns false if there is no student with this id
    bool update(const std::string& id, const std::map<std::string, std::string>& fields);
    bool remove(const std::string& id);

private:
    pqxx::connection& conn_;
};

}  // namespace sis

#endif  // SIS_REPOSITORY_HPP
