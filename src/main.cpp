#include <iostream>
#include <memory>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

#include <pqxx/pqxx>

#include "sis/args.hpp"
#include "sis/cli.hpp"
#include "sis/logger.hpp"
#include "sis/repository.hpp"
#include "sis/validation.hpp"

namespace {

// 0 ok, 1 wrong usage / invalid input, 2 not found or duplicate, 3 database error
enum ExitCode { kOk = 0, kUsage = 1, kNotDone = 2, kDbError = 3 };

// connects only when a command really needs the database, so --help and
// invalid input work even if postgres is down
class Database {
public:
    sis::StudentRepository& repo() {
        if (!repo_) {
            conn_ = std::make_unique<pqxx::connection>();  // uses PGHOST, PGUSER, ...
            repo_ = std::make_unique<sis::StudentRepository>(*conn_);
            repo_->ensure_schema();
        }
        return *repo_;
    }

private:
    std::unique_ptr<pqxx::connection> conn_;
    std::unique_ptr<sis::StudentRepository> repo_;
};

// last error message, main() puts it into the log file
std::string last_error;

int fail(const std::string& msg, int code) {
    last_error = msg;
    std::cerr << "sis: " << msg << "\n";
    return code;
}

std::string pad(const std::string& s, std::size_t width) {
    const std::size_t len = sis::utf8_length(s);
    return s + std::string(width > len ? width - len : 0, ' ');
}

// trims and normalizes a single field, then validates it
std::optional<std::string> clean_field(const std::string& key, std::string& value) {
    value = sis::trim(value);
    if (key == "id") return sis::validate_id(value);
    if (key == "dept") {
        value = sis::to_upper(value);
        return sis::validate_dept(value);
    }
    if (key == "email") {
        value = sis::to_lower(value);
        return sis::validate_email(value);
    }
    return sis::validate_name(key, value);
}

int cmd_add(Database& db, sis::Options opts) {
    for (const char* key : {"id", "name", "surname", "dept", "email"}) {
        if (opts.count(key) == 0) {
            return fail(std::string("add needs --") + key, kUsage);
        }
        if (auto err = clean_field(key, opts[key])) {
            return fail(*err, kUsage);
        }
    }

    const sis::Student s{opts["id"], opts["name"], opts["surname"], opts["dept"], opts["email"]};
    db.repo().add(s);
    std::cout << "student " << s.id << " added\n";
    return kOk;
}

int cmd_list(Database& db) {
    const auto students = db.repo().list();
    if (students.empty()) {
        std::cout << "no students yet\n";
        return kOk;
    }

    std::cout << pad("ID", 13) << pad("NAME", 20) << pad("SURNAME", 20) << pad("DEPT", 7)
              << "EMAIL\n";
    for (const auto& s : students) {
        std::cout << pad(s.id, 13) << pad(s.name, 20) << pad(s.surname, 20) << pad(s.dept, 7)
                  << s.email << "\n";
    }
    std::cout << students.size() << " student(s)\n";
    return kOk;
}

int cmd_update(Database& db, sis::Options opts) {
    if (opts.count("id") == 0) {
        return fail("update needs --id", kUsage);
    }
    if (opts.size() == 1) {
        return fail("update needs at least one of --name --surname --dept --email", kUsage);
    }
    for (auto& [key, value] : opts) {
        if (auto err = clean_field(key, value)) {
            return fail(*err, kUsage);
        }
    }

    const std::string id = opts["id"];
    opts.erase("id");
    if (!db.repo().update(id, opts)) {
        return fail("no student with id " + id, kNotDone);
    }
    std::cout << "student " << id << " updated\n";
    return kOk;
}

int cmd_delete(Database& db, sis::Options opts) {
    if (opts.count("id") == 0) {
        return fail("delete needs --id", kUsage);
    }
    if (auto err = clean_field("id", opts["id"])) {
        return fail(*err, kUsage);
    }
    if (!db.repo().remove(opts["id"])) {
        return fail("no student with id " + opts["id"], kNotDone);
    }
    std::cout << "student " << opts["id"] << " deleted\n";
    return kOk;
}


// runs one command and returns the exit code
int run(const std::string& command, const std::vector<std::string>& args) {
    const std::set<std::string> student_fields{"id", "name", "surname", "dept", "email"};
    Database db;

    try {
        if (command == "add") return cmd_add(db, sis::parse_options(args, student_fields));
        if (command == "update") return cmd_update(db, sis::parse_options(args, student_fields));
        if (command == "delete") return cmd_delete(db, sis::parse_options(args, {"id"}));
        if (command == "list") {
            if (!args.empty()) return fail("list takes no options", kUsage);
            return cmd_list(db);
        }
    } catch (const std::invalid_argument& e) {
        return fail(std::string(e.what()) + " (see sis --help)", kUsage);
    } catch (const sis::DuplicateError& e) {
        return fail(e.what(), kNotDone);
    } catch (const pqxx::broken_connection&) {
        return fail("can not connect to the database, is it running? (./scripts/status.sh)",
                    kDbError);
    } catch (const std::exception& e) {
        return fail(std::string("database error: ") + e.what(), kDbError);
    }

    last_error = "unknown command '" + command + "'";
    std::cerr << "sis: " << last_error << "\n\n";
    sis::print_usage(std::cerr);
    return kUsage;
}

// command line as one string for the log, values with spaces get quotes
std::string join_args(int argc, char* argv[]) {
    std::string out;
    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        if (!out.empty()) out += ' ';
        out += a.find(' ') == std::string::npos ? a : '"' + a + '"';
    }
    return out;
}

}  // namespace

int main(int argc, char* argv[]) {
    if (argc < 2) {
        sis::print_usage(std::cerr);
        return kUsage;
    }

    const std::string command = argv[1];
    const std::vector<std::string> args(argv + 2, argv + argc);

    if (command == "--help" || command == "-h") {
        sis::print_usage(std::cout);
        return kOk;
    }
    if (command == "--version" || command == "-v") {
        std::cout << "sis " << SIS_VERSION << "\n";
        return kOk;
    }

    const int code = run(command, args);

    sis::Logger log(sis::log_path_from_env());
    if (code == kOk) {
        log.info(join_args(argc, argv) + " -> ok");
    } else {
        log.error(join_args(argc, argv) + " -> exit " + std::to_string(code) + ": " + last_error);
    }
    return code;
}
