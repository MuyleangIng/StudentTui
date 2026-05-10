cmake_minimum_required(VERSION 3.20)

project(StudentTUI
    VERSION 1.0.0
    DESCRIPTION "Modern C++20 terminal student management dashboard"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)

FetchContent_Declare(
    ftxui
    GIT_REPOSITORY https://github.com/ArthurSonzogni/FTXUI.git
    GIT_TAG v5.0.0
)
FetchContent_MakeAvailable(ftxui)

find_package(SQLite3 REQUIRED)
find_package(CURL)

if (NOT CURL_FOUND)
    message(FATAL_ERROR "libcurl is required for Ollama AI assistant support.")
endif()

add_executable(StudentTUI
    src/main.cpp
    src/Student.cpp
    src/User.cpp
    src/UserManager.cpp
    src/StudentManager.cpp
    src/DatabaseManager.cpp
    src/CsvManager.cpp
    src/CommandParser.cpp
    src/OllamaManager.cpp
    src/TuiApp.cpp
    src/Theme.cpp
)

target_include_directories(StudentTUI
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(StudentTUI
    PRIVATE
        ftxui::component
        SQLite::SQLite3
        CURL::libcurl
)

if (MSVC)
    target_compile_options(StudentTUI PRIVATE /W4 /permissive-)
else()
    target_compile_options(StudentTUI PRIVATE -Wall -Wextra -Wpedantic)
endif()
