#pragma once

#include "Student.hpp"

#include <string>
#include <vector>

class OllamaManager {
public:
    OllamaManager();

    bool isServerRunning();
    void setBaseUrl(const std::string& url);
    void setModel(const std::string& model);
    void setCodeModel(const std::string& model);
    void setTimeoutSeconds(int seconds);

    std::string getModel() const;
    std::string getCodeModel() const;
    std::string getBaseUrl() const;
    int getTimeoutSeconds() const;
    std::string getLastError() const;

    std::string ask(const std::string& prompt);
    std::string askWithModel(const std::string& model, const std::string& prompt);

    std::string generateClassReport(const std::vector<Student>& students);
    std::string generateStudentSummary(const Student& student);
    std::string explainCode(const std::string& codeOrQuestion);

private:
    std::string baseUrl_;
    std::string currentModel_;
    std::string codeModel_;
    int timeoutSeconds_ = 120;
    std::string lastError_;

    std::string postJson(const std::string& endpoint, const std::string& jsonBody, long* statusCode = nullptr);
    std::string getRequest(const std::string& endpoint, long* statusCode = nullptr);
    std::string escapeJson(const std::string& text) const;
    std::string extractResponseField(const std::string& json) const;
    std::string extractErrorField(const std::string& json) const;
    std::string unescapeJsonString(const std::string& value) const;
};

