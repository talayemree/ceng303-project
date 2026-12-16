// Unit tests for validation and option parsing, no database needed.

#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <stdexcept>
#include <string>

#include "sis/args.hpp"
#include "sis/logger.hpp"
#include "sis/validation.hpp"
#include "test_helper.hpp"

// ---------- validation ----------

TEST(id_with_digits_is_valid) {
    CHECK(!sis::validate_id("220201001"));
}

TEST(id_with_letters_is_rejected) {
    CHECK(sis::validate_id("22a01"));
}

TEST(empty_or_too_long_id_is_rejected) {
    CHECK(sis::validate_id(""));
    CHECK(sis::validate_id("1234567890123"));  // 13 digits
}

TEST(turkish_name_is_valid) {
    CHECK(!sis::validate_name("name", "Ayşe Gül"));
    CHECK(!sis::validate_name("surname", "Çağlar-Öztürk"));
}

TEST(name_with_digits_or_symbols_is_rejected) {
    CHECK(sis::validate_name("name", "Ali2"));
    CHECK(sis::validate_name("name", "Ali;DROP"));
}

TEST(blank_name_is_rejected) {
    CHECK(sis::validate_name("name", "   "));
}

TEST(name_limit_counts_characters_not_bytes) {
    // 50 Turkish letters = 100 bytes, still ok
    std::string name;
    for (int i = 0; i < 50; ++i) name += "ş";
    CHECK(!sis::validate_name("name", name));
    CHECK(sis::validate_name("name", name + "a"));
}

TEST(dept_rules) {
    CHECK(!sis::validate_dept("CENG"));
    CHECK(sis::validate_dept("C"));
    CHECK(sis::validate_dept("CENG1"));
}

TEST(valid_emails) {
    CHECK(!sis::validate_email("emre.talay@stu.fbu.edu.tr"));
    CHECK(!sis::validate_email("a+b@example.com"));
}

TEST(invalid_emails) {
    CHECK(sis::validate_email("nope"));
    CHECK(sis::validate_email("a@b"));
    CHECK(sis::validate_email("a b@c.com"));
    CHECK(sis::validate_email("@c.com"));
}

TEST(trim_and_case_helpers) {
    CHECK(sis::trim("  Ali \t") == "Ali");
    CHECK(sis::trim("   ").empty());
    CHECK(sis::to_upper("ceng") == "CENG");
    CHECK(sis::to_lower("A@B.COM") == "a@b.com");
}

TEST(utf8_length_counts_characters) {
    CHECK(sis::utf8_length("Şahin") == 5);
    CHECK(sis::utf8_length("") == 0);
}

TEST(validate_student_reports_first_error) {
    sis::Student s{"1", "Ali", "Yilmaz", "CENG", "ali@example.com"};
    CHECK(!sis::validate_student(s));
    s.email = "bad";
    CHECK(sis::validate_student(s));
}

// ---------- option parsing ----------

TEST(parse_options_reads_pairs) {
    const auto opts = sis::parse_options({"--id", "5", "--name", "Ali"}, {"id", "name"});
    CHECK(opts.size() == 2);
    CHECK(opts.at("id") == "5");
    CHECK(opts.at("name") == "Ali");
}

TEST(parse_options_rejects_unknown_key) {
    CHECK_THROWS(sis::parse_options({"--age", "5"}, {"id"}), std::invalid_argument);
}

TEST(parse_options_rejects_missing_value) {
    CHECK_THROWS(sis::parse_options({"--id"}, {"id", "name"}), std::invalid_argument);
    CHECK_THROWS(sis::parse_options({"--id", "--name", "x"}, {"id", "name"}), std::invalid_argument);
}

TEST(parse_options_rejects_duplicate_and_bare_values) {
    CHECK_THROWS(sis::parse_options({"--id", "1", "--id", "2"}, {"id"}), std::invalid_argument);
    CHECK_THROWS(sis::parse_options({"5"}, {"id"}), std::invalid_argument);
}

// ---------- logging ----------

TEST(log_line_has_utc_time_and_level) {
    // 1765534500 = 2025-12-12 10:15:00 UTC
    CHECK(sis::format_log_line(1765534500, "INFO", "add -> ok") ==
          "2025-12-12T10:15:00Z INFO  add -> ok");
    CHECK(sis::format_log_line(1765534500, "ERROR", "x") == "2025-12-12T10:15:00Z ERROR x");
}

TEST(passwords_are_masked) {
    CHECK(sis::mask_secrets("connect password=secret123 host=db") ==
          "connect password=*** host=db");
    CHECK(sis::mask_secrets("PGPASSWORD=abc") == "PGPASSWORD=***");
    CHECK(sis::mask_secrets("login --password hunter2") == "login --password ***");
    CHECK(sis::mask_secrets("add --id 1 --name Ali") == "add --id 1 --name Ali");
}

TEST(log_path_comes_from_env) {
    setenv("SIS_LOG_FILE", "/tmp/custom.log", 1);
    CHECK(sis::log_path_from_env() == "/tmp/custom.log");
    unsetenv("SIS_LOG_FILE");
    setenv("HOME", "/home/test", 1);
    CHECK(sis::log_path_from_env() == "/home/test/sis.log");
}

TEST(logger_appends_lines) {
    const std::string path = "unit_tests_logger.log";
    std::remove(path.c_str());

    sis::Logger log(path);
    log.info("first");
    log.error("second password=x");

    std::ifstream in(path);
    std::string line1, line2;
    std::getline(in, line1);
    std::getline(in, line2);
    CHECK(line1.find("INFO  first") != std::string::npos);
    CHECK(line2.find("ERROR second password=***") != std::string::npos);
    std::remove(path.c_str());
}

int main() { return test::run_all(); }
