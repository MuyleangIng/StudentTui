#include "CsvManager.hpp"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <set>
#include <sstream>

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

std::string csvEscape(const std::string& value) {
    const bool needs_quotes = value.find_first_of(",\"\n\r") != std::string::npos;
    if (!needs_quotes) {
        return value;
    }

    std::string escaped = "\"";
    for (char ch : value) {
        if (ch == '"') {
            escaped += "\"\"";
        } else {
            escaped.push_back(ch);
        }
    }
    escaped.push_back('"');
    return escaped;
}

std::vector<std::string> parseCsvLine(const std::string& line) {
    std::vector<std::string> fields;
    std::string current;
    bool in_quotes = false;

    for (std::size_t i = 0; i < line.size(); ++i) {
        const char ch = line[i];
        if (ch == '"') {
            if (in_quotes && i + 1 < line.size() && line[i + 1] == '"') {
                current.push_back('"');
                ++i;
            } else {
                in_quotes = !in_quotes;
            }
            continue;
        }

        if (ch == ',' && !in_quotes) {
            fields.push_back(trim(current));
            current.clear();
            continue;
        }

        current.push_back(ch);
    }

    fields.push_back(trim(current));
    return fields;
}

bool parseAverage(const std::string& value, double& average) {
    try {
        std::size_t used = 0;
        average = std::stod(trim(value), &used);
        return used == trim(value).size();
    } catch (...) {
        return false;
    }
}

}  // namespace

bool CsvManager::exportStudents(
    const std::filesystem::path& path,
    const std::vector<Student>& students,
    std::string& error
) {
    std::error_code ec;
    if (!path.parent_path().empty()) {
        std::filesystem::create_directories(path.parent_path(), ec);
        if (ec) {
            error = "Could not create export folder: " + ec.message();
            return false;
        }
    }

    std::ofstream file(path);
    if (!file) {
        error = "Could not open export file: " + path.string();
        return false;
    }

    file << "ID,Name,Gender,Average,Grade\n";

    std::set<std::string> exported_ids;
    for (const auto& student : students) {
        if (!exported_ids.insert(student.id).second) {
            continue;
        }

        file << csvEscape(student.id) << ','
             << csvEscape(student.name) << ','
             << csvEscape(student.gender) << ','
             << std::fixed << std::setprecision(2) << student.average << ','
             << csvEscape(student.grade) << '\n';
    }

    if (!file.good()) {
        error = "Failed while writing export file.";
        return false;
    }

    error.clear();
    return true;
}

ImportSummary CsvManager::importStudents(
    const std::filesystem::path& path,
    StudentManager& manager
) {
    ImportSummary summary;
    std::ifstream file(path);
    if (!file) {
        summary.invalid = 1;
        summary.skipped = 1;
        summary.messages.push_back("ERROR: Could not open import file: " + path.string());
        return summary;
    }

    std::string line;
    int line_number = 0;
    while (std::getline(file, line)) {
        ++line_number;
        if (trim(line).empty()) {
            continue;
        }

        auto fields = parseCsvLine(line);
        if (line_number == 1 && !fields.empty() && lowercase(fields[0]) == "id") {
            continue;
        }

        ++summary.total_rows;

        if (fields.size() < 4) {
            ++summary.invalid;
            ++summary.skipped;
            summary.messages.push_back("Line " + std::to_string(line_number) + ": invalid column count.");
            continue;
        }

        double average = 0.0;
        if (!parseAverage(fields[3], average)) {
            ++summary.invalid;
            ++summary.skipped;
            summary.messages.push_back("Line " + std::to_string(line_number) + ": invalid average score.");
            continue;
        }

        Student student(fields[0], fields[1], fields[2], average);
        std::string message;
        if (manager.addStudent(student, message)) {
            ++summary.imported;
            continue;
        }

        ++summary.skipped;
        if (message.find("already exists") != std::string::npos) {
            ++summary.duplicates;
        } else {
            ++summary.invalid;
        }
        summary.messages.push_back("Line " + std::to_string(line_number) + ": " + message);
    }

    return summary;
}

