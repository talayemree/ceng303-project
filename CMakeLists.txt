cmake_minimum_required(VERSION 3.16)

project(sis
    VERSION 0.1.0
    DESCRIPTION "Student Information System"
    LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

find_package(PkgConfig REQUIRED)
pkg_check_modules(PQXX REQUIRED IMPORTED_TARGET libpqxx)

# everything except main() goes into a library so the tests can link it too
add_library(sis_core STATIC
    src/validation.cpp
    src/args.cpp
    src/repository.cpp
    src/logger.cpp)
target_include_directories(sis_core PUBLIC ${PROJECT_SOURCE_DIR}/include)
target_link_libraries(sis_core PUBLIC PkgConfig::PQXX)
target_compile_options(sis_core PRIVATE -Wall -Wextra -Wpedantic)

add_executable(sis src/main.cpp)
target_link_libraries(sis PRIVATE sis_core)
target_compile_definitions(sis PRIVATE SIS_VERSION="${PROJECT_VERSION}")
target_compile_options(sis PRIVATE -Wall -Wextra -Wpedantic)

install(TARGETS sis RUNTIME DESTINATION bin)

# ---------- tests (ctest) ----------
option(SIS_BUILD_TESTS "Build the tests" ON)
if(SIS_BUILD_TESTS)
    enable_testing()

    add_executable(unit_tests tests/unit_tests.cpp)
    target_link_libraries(unit_tests PRIVATE sis_core)
    target_compile_options(unit_tests PRIVATE -Wall -Wextra -Wpedantic)
    add_test(NAME unit_tests COMMAND unit_tests)

    # needs a running postgres, see tests/db_tests.cpp
    add_executable(db_tests tests/db_tests.cpp)
    target_link_libraries(db_tests PRIVATE sis_core)
    target_compile_options(db_tests PRIVATE -Wall -Wextra -Wpedantic)
    add_test(NAME db_tests COMMAND db_tests)
    set_tests_properties(db_tests PROPERTIES SKIP_RETURN_CODE 77)
endif()
