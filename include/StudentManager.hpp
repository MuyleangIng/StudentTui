#pragma once

#include "DatabaseManager.hpp"
#include "Student.hpp"

#include <map>
#include <string>
#include <vector>

struct StudentStats {
    int total = 0;
    double class_average = 0.0;
    double highest_score = 0.0;
    double lowest_score = 0.0;
    int grade_a_count = 0;
    int failed_count = 0;
};

class StudentManager {
public:
    explicit StudentManager(DatabaseManager& database);

    bool load(std::string& error);

    const std::vector<Student>& allStudents() const;
    bool exists(const std::string& id) const;
    const Student* findById(const std::string& id) const;

    bool addStudent(Student student, std::string& message);
    bool updateStudent(Student student, std::string& message);
    bool deleteStudent(const std::string& id, std::string& message);

    std::vector<Student> search(const std::string& keyword) const;
    std::vector<Student> sortedByScore(bool descending) const;
    std::vector<Student> filterByGrade(const std::string& grade) const;
    std::vector<Student> filterByGender(const std::string& gender) const;

    StudentStats stats() const;

private:
    bool validateForAdd(const Student& student, std::string& message) const;
    bool validateForUpdate(const Student& student, std::string& message) const;
    static bool validateCommon(const Student& student, std::string& message);

    DatabaseManager& database_;
    std::vector<Student> students_;
};

