#include "sis/repository.hpp"

#include <set>
#include <string_view>

namespace sis {

namespace {

[[noreturn]] void throw_duplicate(const pqxx::unique_violation& e) {
    const std::string_view msg = e.what();
    if (msg.find("students_email_key") != std::string_view::npos) {
        throw DuplicateError("this email is already used by another student");
    }
    throw DuplicateError("a student with this id already exists");
}

}  // namespace

void StudentRepository::ensure_schema() {
    pqxx::work tx(conn_);
    tx.exec(
        "CREATE TABLE IF NOT EXISTS students ("
        "  id         VARCHAR(12)  PRIMARY KEY,"
        "  name       VARCHAR(50)  NOT NULL,"
        "  surname    VARCHAR(50)  NOT NULL,"
        "  dept       VARCHAR(10)  NOT NULL,"
        "  email      VARCHAR(100) NOT NULL UNIQUE,"
        "  created_at TIMESTAMPTZ  NOT NULL DEFAULT now()"
        ")");
    tx.commit();
}

void StudentRepository::add(const Student& s) {
    try {
        pqxx::work tx(conn_);
        tx.exec_params(
            "INSERT INTO students (id, name, surname, dept, email) VALUES ($1, $2, $3, $4, $5)",
            s.id, s.name, s.surname, s.dept, s.email);
        tx.commit();
    } catch (const pqxx::unique_violation& e) {
        throw_duplicate(e);
    }
}

std::vector<Student> StudentRepository::list() {
    pqxx::read_transaction tx(conn_);
    std::vector<Student> students;
    for (const auto& row : tx.exec("SELECT id, name, surname, dept, email FROM students ORDER BY id")) {
        students.push_back({row[0].as<std::string>(), row[1].as<std::string>(),
                            row[2].as<std::string>(), row[3].as<std::string>(),
                            row[4].as<std::string>()});
    }
    return students;
}

bool StudentRepository::update(const std::string& id,
                               const std::map<std::string, std::string>& fields) {
    // column names can't be query parameters, so only known names go into the SQL
    static const std::set<std::string> allowed{"name", "surname", "dept", "email"};

    std::string sql = "UPDATE students SET ";
    pqxx::params params;
    int n = 1;
    for (const auto& [column, value] : fields) {
        if (allowed.count(column) == 0) {
            throw std::invalid_argument("can not update column '" + column + "'");
        }
        if (n > 1) {
            sql += ", ";
        }
        sql += column + " = $" + std::to_string(n++);
        params.append(value);
    }
    if (n == 1) {
        throw std::invalid_argument("nothing to update");
    }
    sql += " WHERE id = $" + std::to_string(n);
    params.append(id);

    try {
        pqxx::work tx(conn_);
        const auto result = tx.exec_params(sql, params);
        tx.commit();
        return result.affected_rows() == 1;
    } catch (const pqxx::unique_violation& e) {
        throw_duplicate(e);
    }
}

bool StudentRepository::remove(const std::string& id) {
    pqxx::work tx(conn_);
    const auto result = tx.exec_params("DELETE FROM students WHERE id = $1", id);
    tx.commit();
    return result.affected_rows() == 1;
}

}  // namespace sis
