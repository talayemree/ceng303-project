#ifndef SIS_TEST_HELPER_HPP
#define SIS_TEST_HELPER_HPP

// Very small test helper, enough for this project so we don't need an
// external test framework. Each test file defines TESTs and calls run_all().

#include <exception>
#include <functional>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

namespace test {

struct Failure {
    std::string message;
};

struct Case {
    std::string name;
    std::function<void()> fn;
};

inline std::vector<Case>& cases() {
    static std::vector<Case> all;
    return all;
}

struct Register {
    Register(std::string name, std::function<void()> fn) {
        cases().push_back({std::move(name), std::move(fn)});
    }
};

inline int run_all() {
    int failed = 0;
    for (const auto& c : cases()) {
        try {
            c.fn();
            std::cout << "[ OK ] " << c.name << "\n";
        } catch (const Failure& f) {
            ++failed;
            std::cout << "[FAIL] " << c.name << ": " << f.message << "\n";
        } catch (const std::exception& e) {
            ++failed;
            std::cout << "[FAIL] " << c.name << ": unexpected exception: " << e.what() << "\n";
        }
    }
    std::cout << (cases().size() - failed) << "/" << cases().size() << " tests passed\n";
    return failed == 0 ? 0 : 1;
}

}  // namespace test

#define TEST(name)                                         \
    static void name();                                    \
    static const test::Register register_##name(#name, name); \
    static void name()

#define CHECK(cond)                                                                       \
    do {                                                                                  \
        if (!(cond)) {                                                                    \
            throw test::Failure{std::string(#cond) + " (line " + std::to_string(__LINE__) + ")"}; \
        }                                                                                 \
    } while (0)

#define CHECK_THROWS(expr, type)                                                          \
    do {                                                                                  \
        bool thrown = false;                                                              \
        try {                                                                             \
            expr;                                                                         \
        } catch (const type&) {                                                           \
            thrown = true;                                                                \
        }                                                                                 \
        if (!thrown) {                                                                    \
            throw test::Failure{std::string(#expr) + " did not throw " #type " (line " +  \
                                std::to_string(__LINE__) + ")"};                          \
        }                                                                                 \
    } while (0)

#endif  // SIS_TEST_HELPER_HPP
