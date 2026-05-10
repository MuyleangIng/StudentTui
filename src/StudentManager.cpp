#include "StudentManager.hpp"

#include <algorithm>
#include <cctype>
#include <limits>
#include <numeric>

namespace {

std::string trim(const std::string& value) {
    const auto first = value.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) {
        return {};
    }
    const auto last = value.find_last_not_of(" \t\r\n");
    return value.substr(first, last - first + 1);
}

std::string lowercase(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char ch) {
        return static_cast<char>(std::tolower(ch));
    });
    return value;
}

}  // namespace

StudentManager::StudentManager(DatabaseManager& database)
    : database_(database) {}

bool StudentManager::load(std::string& error) {
    students_ = database_.loadStudents(error);
    return error.empty();
}

const std::vector<Student>& StudentManager::allStudents() const {
    return students_;
}

bool StudentManager::exists(const std::string& id) const {
    return findById(id) != nullptr;
}

const Student* StudentManager::findById(const std::string& id) const {
    const auto normalized_id = trim(id);
    const auto found = std::find_if(students_.begin(), students_.end(), [&](const Student& student) {
        return student.id == normalized_id;
    });
    return found == students_.end() ? nullptr : &(*found);
}

bool StudentManager::addStudent(Student student, std::string& message) {
    student.id = trim(student.id);
    student.name = trim(student.name);
    student.gender = Student::normalizeGender(student.gender);
    student.grade = Student::calculateGrade(student.average);

    if (!validateForAdd(student, message)) {
        return false;
    }

    if (!database_.insertStudent(student, message)) {
        message = "ERROR: Could not save student: " + message;
        return false;
    }

    students_.push_back(student);
    std::sort(students_.begin(), students_.end(), [](const Student& a, const Student& b) {
        return a.id < b.id;
    });

    message = "SUCCESS: Student added successfully.";
    return true;
}

bool StudentManager::updateStudent(Student student, std::string& message) {
    student.id = trim(student.id);
    student.name = trim(student.name);
    student.gender = Student::normalizeGender(student.gender);
    student.grade = Student::calculateGrade(student.average);

    if (!validateForUpdate(student, message)) {
        return false;
    }

    if (!database_.updateStudent(student, message)) {
        message = "ERROR: Could not update student: " + message;
        return false;
    }

    auto found = std::find_if(students_.begin(), students_.end(), [&](const Student& existing) {
        return existing.id == student.id;
    });
    if (found != students_.end()) {
        *found = student;
    }

    message = "SUCCESS: Student updated successfully.";
    return true;
}

bool StudentManager::deleteStudent(const std::string& id, std::string& message) {
    const auto normalized_id = trim(id);
    if (normalized_id.empty()) {
        message = "ERROR: Student ID cannot be empty.";
        return false;
    }

    if (!exists(normalized_id)) {
        message = "ERROR: Student ID was not found.";
        return false;
    }

    if (!database_.deleteStudent(normalized_id, message)) {
        message = "ERROR: Could not delete student: " + message;
        return false;
    }

    students_.erase(
        std::remove_if(students_.begin(), students_.end(), [&](const Student& student) {
            return student.id == normalized_id;
        }),
        students_.end()
    );

    message = "SUCCESS: Student deleted successfully.";
    return true;
}

std::vector<Student> StudentManager::search(const std::string& keyword) const {
    const auto needle = lowercase(trim(keyword));
    std::vector<Student> results;

    if (needle.empty()) {
        return results;
    }

    for (const auto& student : students_) {
        if (lowercase(student.id).find(needle) != std::string::npos ||
            lowercase(student.name).find(needle) != std::string::npos) {
            results.push_back(student);
        }
    }

    return results;
}

std::vector<Student> StudentManager::sortedByScore(bool descending) const {
    auto results = students_;
    std::sort(results.begin(), results.end(), [&](const Student& a, const Student& b) {
        return descending ? a.average > b.average : a.average < b.average;
    });
    return results;
}

std::vector<Student> StudentManager::filterByGrade(const std::string& grade) const {
    const auto wanted = lowercase(trim(grade));
    std::vector<Student> results;
    for (const auto& student : students_) {
        if (lowercase(student.grade) == wanted) {
            results.push_back(student);
        }
    }
    return results;
}

std::vector<Student> StudentManager::filterByGender(const std::string& gender) const {
    const auto wanted = Student::normalizeGender(gender);
    std::vector<Student> results;
    for (const auto& student : students_) {
        if (student.gender == wanted) {
            results.push_back(student);
        }
    }
    return results;
}

StudentStats StudentManager::stats() const {
    StudentStats result;
    result.total = static_cast<int>(students_.size());

    if (students_.empty()) {
        return result;
    }

    double total_score = 0.0;
    result.highest_score = std::numeric_limits<double>::lowest();
    result.lowest_score = std::numeric_limits<double>::max();

    for (const auto& student : students_) {
        total_score += student.average;
        result.highest_score = std::max(result.highest_score, student.average);
        result.lowest_score = std::min(result.lowest_score, student.average);
        if (student.grade == "A") {
            ++result.grade_a_count;
        }
        if (student.grade == "F") {
            ++result.failed_count;
        }
    }

    result.class_average = total_score / static_cast<double>(students_.size());
    return result;
}

bool StudentManager::validateForAdd(const Student& student, std::string& message) const {
    if (!validateCommon(student, message)) {
        return false;
    }

    if (exists(student.id)) {
        message = "WARNING: Student ID already exists.";
        return false;
    }

    return true;
}

bool StudentManager::validateForUpdate(const Student& student, std::string& message) const {
    if (!validateCommon(student, message)) {
        return false;
    }

    if (!exists(student.id)) {
        message = "ERROR: Student ID was not found.";
        return false;
    }

    return true;
}

bool StudentManager::validateCommon(const Student& student, std::string& message) {
    if (trim(student.id).empty()) {
        message = "ERROR: Student ID cannot be empty.";
        return false;
    }

    if (trim(student.name).empty()) {
        message = "ERROR: Name cannot be empty.";
        return false;
    }

    if (!Student::isValidGender(student.gender)) {
        message = "ERROR: Gender must be Male, Female, or Other.";
        return false;
    }

    if (student.average < 0.0 || student.average > 100.0) {
        message = "ERROR: Average score must be between 0 and 100.";
        return false;
    }

    return true;
}

