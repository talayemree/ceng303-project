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

add_executable(sis src/main.cpp)
target_include_directories(sis PRIVATE ${PROJECT_SOURCE_DIR}/include)
target_compile_definitions(sis PRIVATE SIS_VERSION="${PROJECT_VERSION}")
target_compile_options(sis PRIVATE -Wall -Wextra -Wpedantic)

install(TARGETS sis RUNTIME DESTINATION bin)
