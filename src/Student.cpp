#include "Student.hpp"

#include <algorithm>
#include <cctype>
#include <utility>

namespace {

std::string trim(const std::string& value) {
    auto begin = value.begin();
    while (begin != value.end() && std::isspace(static_cast<unsigned char>(*begin))) {
        ++begin;
    }

    auto end = value.end();
    do {
        if (end == begin) {
            break;
        }
        --end;
    } while (std::isspace(static_cast<unsigned char>(*end)));

    if (begin == value.end()) {
        return {};
    }

    return std::string(begin, end + 1);
}

std::string lowercase(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char ch) {
        return static_cast<char>(std::tolower(ch));
    });
    return value;
}

}  // namespace

Student::Student(std::string id_value, std::string name_value, std::string gender_value, double average_value)
    : id(std::move(id_value)),
      name(std::move(name_value)),
      gender(normalizeGender(gender_value)),
      average(average_value),
      grade(calculateGrade(average_value)) {}

std::string Student::calculateGrade(double average) {
    if (average >= 90.0) {
        return "A";
    }
    if (average >= 80.0) {
        return "B";
    }
    if (average >= 70.0) {
        return "C";
    }
    if (average >= 60.0) {
        return "D";
    }
    if (average >= 50.0) {
        return "E";
    }
    return "F";
}

std::string Student::normalizeGender(const std::string& value) {
    const auto normalized = lowercase(trim(value));
    if (normalized == "male" || normalized == "m") {
        return "Male";
    }
    if (normalized == "female" || normalized == "f") {
        return "Female";
    }
    if (normalized == "other" || normalized == "o") {
        return "Other";
    }
    return trim(value);
}

bool Student::isValidGender(const std::string& value) {
    const auto normalized = normalizeGender(value);
    return normalized == "Male" || normalized == "Female" || normalized == "Other";
}
