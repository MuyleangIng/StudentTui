#pragma once

#include "Student.hpp"
#include "StudentManager.hpp"

#include <filesystem>
#include <string>
#include <vector>

struct ImportSummary {
    int total_rows = 0;
    int imported = 0;
    int skipped = 0;
    int duplicates = 0;
    int invalid = 0;
    std::vector<std::string> messages;
};

class CsvManager {
public:
    static bool exportStudents(
        const std::filesystem::path& path,
        const std::vector<Student>& students,
        std::string& error
    );

    static ImportSummary importStudents(
        const std::filesystem::path& path,
        StudentManager& manager
    );
};

