#pragma once

#include "Student.hpp"

#include <filesystem>
#include <string>
#include <vector>

struct sqlite3;

class DatabaseManager {
public:
    DatabaseManager() = default;
    ~DatabaseManager();

    DatabaseManager(const DatabaseManager&) = delete;
    DatabaseManager& operator=(const DatabaseManager&) = delete;

    bool open(const std::filesystem::path& path, std::string& error);
    void close();

    bool isOpen() const;
    std::string status() const;
    std::filesystem::path path() const;

    std::vector<Student> loadStudents(std::string& error) const;
    bool insertStudent(const Student& student, std::string& error);
    bool updateStudent(const Student& student, std::string& error);
    bool deleteStudent(const std::string& id, std::string& error);

private:
    bool execute(const std::string& sql, std::string& error) const;

    sqlite3* db_ = nullptr;
    std::filesystem::path path_;
};

