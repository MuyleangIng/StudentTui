#pragma once

#include <string>

class Student {
public:
    Student() = default;
    Student(std::string id, std::string name, std::string gender, double average);

    std::string id;
    std::string name;
    std::string gender;
    double average = 0.0;
    std::string grade = "F";

    static std::string calculateGrade(double average);
    static std::string normalizeGender(const std::string& value);
    static bool isValidGender(const std::string& value);
};

