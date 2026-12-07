// Repository tests against a real PostgreSQL database.
// Connection comes from the PG* environment variables. To protect real data the
// tests only run when PGDATABASE contains "test", otherwise they are skipped.

#include <cstdlib>
#include <iostream>
#include <string>

#include <pqxx/pqxx>

#include "sis/repository.hpp"
#include "test_helper.hpp"

namespace {

constexpr int kSkipped = 77;  // ctest marks the test as skipped with this code

pqxx::connection& conn() {
    static pqxx::connection c;
    return c;
}

// every test starts with an empty table
sis::StudentRepository fresh_repo() {
    sis::StudentRepository repo(conn());
    repo.ensure_schema();
    pqxx::work tx(conn());
    tx.exec("DELETE FROM students");
    tx.commit();
    return repo;
}

const sis::Student kAli{"1001", "Ali", "Yilmaz", "CENG", "ali@example.com"};
const sis::Student kAyse{"1002", "Ayşe", "Şahin", "EE", "ayse@example.com"};

}  // namespace

TEST(ensure_schema_can_run_twice) {
    sis::StudentRepository repo(conn());
    repo.ensure_schema();
    repo.ensure_schema();
}

TEST(add_then_list) {
    auto repo = fresh_repo();
    repo.add(kAyse);
    repo.add(kAli);
    const auto all = repo.list();
    CHECK(all.size() == 2);
    CHECK(all[0].id == "1001");  // ordered by id
    CHECK(all[1].surname == "Şahin");
}

TEST(duplicate_id_is_rejected) {
    auto repo = fresh_repo();
    repo.add(kAli);
    sis::Student other = kAyse;
    other.id = kAli.id;
    CHECK_THROWS(repo.add(other), sis::DuplicateError);
    CHECK(repo.list().size() == 1);
}

TEST(duplicate_email_is_rejected) {
    auto repo = fresh_repo();
    repo.add(kAli);
    sis::Student other = kAyse;
    other.email = kAli.email;
    CHECK_THROWS(repo.add(other), sis::DuplicateError);
}

TEST(update_changes_only_given_fields) {
    auto repo = fresh_repo();
    repo.add(kAli);
    CHECK(repo.update("1001", {{"dept", "SE"}, {"email", "ali2@example.com"}}));
    const auto s = repo.list().at(0);
    CHECK(s.dept == "SE");
    CHECK(s.email == "ali2@example.com");
    CHECK(s.name == "Ali");
}

TEST(update_unknown_id_returns_false) {
    auto repo = fresh_repo();
    CHECK(!repo.update("9999", {{"name", "X"}}));
}

TEST(update_rejects_unknown_column) {
    auto repo = fresh_repo();
    repo.add(kAli);
    CHECK_THROWS(repo.update("1001", {{"id", "2"}}), std::invalid_argument);
}

TEST(failed_update_is_rolled_back) {
    auto repo = fresh_repo();
    repo.add(kAli);
    repo.add(kAyse);
    // name is fine but email belongs to Ali -> whole update must fail
    CHECK_THROWS(repo.update("1002", {{"name", "Changed"}, {"email", kAli.email}}),
                 sis::DuplicateError);
    CHECK(repo.list().at(1).name == "Ayşe");
}

TEST(remove_deletes_once) {
    auto repo = fresh_repo();
    repo.add(kAli);
    CHECK(repo.remove("1001"));
    CHECK(!repo.remove("1001"));
    CHECK(repo.list().empty());
}

int main() {
    const char* db = std::getenv("PGDATABASE");
    if (db == nullptr || std::string(db).find("test") == std::string::npos) {
        std::cout << "skipped: set PGDATABASE to a test database (name must contain 'test')\n";
        return kSkipped;
    }
    return test::run_all();
}
