#include "DatabaseManager.hpp"

#include <sqlite3.h>

#include <filesystem>
#include <sstream>

namespace {

std::string sqliteError(sqlite3* db) {
    return db ? sqlite3_errmsg(db) : "SQLite database is not open.";
}

}  // namespace

DatabaseManager::~DatabaseManager() {
    close();
}

bool DatabaseManager::open(const std::filesystem::path& path, std::string& error) {
    close();
    path_ = path;

    if (!path_.parent_path().empty()) {
        std::error_code ec;
        std::filesystem::create_directories(path_.parent_path(), ec);
        if (ec) {
            error = "Could not create database folder: " + ec.message();
            return false;
        }
    }

    if (sqlite3_open(path_.string().c_str(), &db_) != SQLITE_OK) {
        error = sqliteError(db_);
        close();
        return false;
    }

    sqlite3_busy_timeout(db_, 3000);

    const std::string schema = R"SQL(
        CREATE TABLE IF NOT EXISTS students (
            id TEXT PRIMARY KEY,
            name TEXT NOT NULL,
            gender TEXT NOT NULL,
            average REAL NOT NULL,
            grade TEXT NOT NULL
        );
    )SQL";

    return execute(schema, error);
}

void DatabaseManager::close() {
    if (db_ != nullptr) {
        sqlite3_close(db_);
        db_ = nullptr;
    }
}

bool DatabaseManager::isOpen() const {
    return db_ != nullptr;
}

std::string DatabaseManager::status() const {
    return isOpen() ? "Connected" : "Offline";
}

std::filesystem::path DatabaseManager::path() const {
    return path_;
}

std::vector<Student> DatabaseManager::loadStudents(std::string& error) const {
    std::vector<Student> students;
    if (!db_) {
        error = "SQLite database is not open.";
        return students;
    }

    const char* sql = "SELECT id, name, gender, average, grade FROM students ORDER BY id ASC;";
    sqlite3_stmt* statement = nullptr;

    if (sqlite3_prepare_v2(db_, sql, -1, &statement, nullptr) != SQLITE_OK) {
        error = sqliteError(db_);
        return students;
    }

    int rc = SQLITE_OK;
    while ((rc = sqlite3_step(statement)) == SQLITE_ROW) {
        Student student;
        student.id = reinterpret_cast<const char*>(sqlite3_column_text(statement, 0));
        student.name = reinterpret_cast<const char*>(sqlite3_column_text(statement, 1));
        student.gender = reinterpret_cast<const char*>(sqlite3_column_text(statement, 2));
        student.average = sqlite3_column_double(statement, 3);
        student.grade = reinterpret_cast<const char*>(sqlite3_column_text(statement, 4));
        students.push_back(student);
    }

    if (rc != SQLITE_DONE) {
        error = sqliteError(db_);
        sqlite3_finalize(statement);
        return {};
    }

    sqlite3_finalize(statement);
    error.clear();
    return students;
}

bool DatabaseManager::insertStudent(const Student& student, std::string& error) {
    if (!db_) {
        error = "SQLite database is not open.";
        return false;
    }

    const char* sql = R"SQL(
        INSERT INTO students (id, name, gender, average, grade)
        VALUES (?, ?, ?, ?, ?);
    )SQL";

    sqlite3_stmt* statement = nullptr;
    if (sqlite3_prepare_v2(db_, sql, -1, &statement, nullptr) != SQLITE_OK) {
        error = sqliteError(db_);
        return false;
    }

    sqlite3_bind_text(statement, 1, student.id.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(statement, 2, student.name.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(statement, 3, student.gender.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_double(statement, 4, student.average);
    sqlite3_bind_text(statement, 5, student.grade.c_str(), -1, SQLITE_TRANSIENT);

    const bool ok = sqlite3_step(statement) == SQLITE_DONE;
    if (!ok) {
        error = sqliteError(db_);
    } else {
        error.clear();
    }

    sqlite3_finalize(statement);
    return ok;
}

bool DatabaseManager::updateStudent(const Student& student, std::string& error) {
    if (!db_) {
        error = "SQLite database is not open.";
        return false;
    }

    const char* sql = R"SQL(
        UPDATE students
        SET name = ?, gender = ?, average = ?, grade = ?
        WHERE id = ?;
    )SQL";

    sqlite3_stmt* statement = nullptr;
    if (sqlite3_prepare_v2(db_, sql, -1, &statement, nullptr) != SQLITE_OK) {
        error = sqliteError(db_);
        return false;
    }

    sqlite3_bind_text(statement, 1, student.name.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(statement, 2, student.gender.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_double(statement, 3, student.average);
    sqlite3_bind_text(statement, 4, student.grade.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(statement, 5, student.id.c_str(), -1, SQLITE_TRANSIENT);

    const bool ok = sqlite3_step(statement) == SQLITE_DONE;
    if (!ok) {
        error = sqliteError(db_);
    } else if (sqlite3_changes(db_) == 0) {
        error = "No student row was updated.";
        sqlite3_finalize(statement);
        return false;
    } else {
        error.clear();
    }

    sqlite3_finalize(statement);
    return ok;
}

bool DatabaseManager::deleteStudent(const std::string& id, std::string& error) {
    if (!db_) {
        error = "SQLite database is not open.";
        return false;
    }

    const char* sql = "DELETE FROM students WHERE id = ?;";
    sqlite3_stmt* statement = nullptr;

    if (sqlite3_prepare_v2(db_, sql, -1, &statement, nullptr) != SQLITE_OK) {
        error = sqliteError(db_);
        return false;
    }

    sqlite3_bind_text(statement, 1, id.c_str(), -1, SQLITE_TRANSIENT);

    const bool ok = sqlite3_step(statement) == SQLITE_DONE;
    if (!ok) {
        error = sqliteError(db_);
    } else if (sqlite3_changes(db_) == 0) {
        error = "Student ID was not found.";
        sqlite3_finalize(statement);
        return false;
    } else {
        error.clear();
    }

    sqlite3_finalize(statement);
    return ok;
}

bool DatabaseManager::execute(const std::string& sql, std::string& error) const {
    if (!db_) {
        error = "SQLite database is not open.";
        return false;
    }

    char* raw_error = nullptr;
    const int rc = sqlite3_exec(db_, sql.c_str(), nullptr, nullptr, &raw_error);
    if (rc != SQLITE_OK) {
        error = raw_error ? raw_error : sqliteError(db_);
        sqlite3_free(raw_error);
        return false;
    }

    error.clear();
    return true;
}
