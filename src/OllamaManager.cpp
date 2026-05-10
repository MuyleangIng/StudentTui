#include "OllamaManager.hpp"

#include <curl/curl.h>

#include <algorithm>
#include <cctype>
#include <sstream>

namespace {

size_t writeCallback(void* contents, size_t size, size_t nmemb, void* userp) {
    const auto total = size * nmemb;
    auto* output = static_cast<std::string*>(userp);
    output->append(static_cast<const char*>(contents), total);
    return total;
}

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

std::string joinUrl(const std::string& base, const std::string& endpoint) {
    if (base.empty()) {
        return endpoint;
    }
    if (base.back() == '/' && !endpoint.empty() && endpoint.front() == '/') {
        return base.substr(0, base.size() - 1) + endpoint;
    }
    if (base.back() != '/' && !endpoint.empty() && endpoint.front() != '/') {
        return base + "/" + endpoint;
    }
    return base + endpoint;
}

}  // namespace

OllamaManager::OllamaManager()
    : baseUrl_("http://localhost:11434"),
      currentModel_("qwen3:30b-a3b"),
      codeModel_("codellama:latest") {
    curl_global_init(CURL_GLOBAL_DEFAULT);
}

bool OllamaManager::isServerRunning() {
    lastError_.clear();
    long status_code = 0;
    const auto response = getRequest("/api/tags", &status_code);
    if (!lastError_.empty()) {
        return false;
    }
    return status_code >= 200 && status_code < 500 && !response.empty();
}

void OllamaManager::setBaseUrl(const std::string& url) {
    baseUrl_ = trim(url);
}

void OllamaManager::setModel(const std::string& model) {
    currentModel_ = trim(model);
}

void OllamaManager::setCodeModel(const std::string& model) {
    codeModel_ = trim(model);
}

void OllamaManager::setTimeoutSeconds(int seconds) {
    timeoutSeconds_ = std::max(1, seconds);
}

std::string OllamaManager::getModel() const {
    return currentModel_;
}

std::string OllamaManager::getCodeModel() const {
    return codeModel_;
}

std::string OllamaManager::getBaseUrl() const {
    return baseUrl_;
}

int OllamaManager::getTimeoutSeconds() const {
    return timeoutSeconds_;
}

std::string OllamaManager::getLastError() const {
    return lastError_;
}

std::string OllamaManager::ask(const std::string& prompt) {
    return askWithModel(currentModel_, prompt);
}

std::string OllamaManager::askWithModel(const std::string& model, const std::string& prompt) {
    lastError_.clear();

    if (trim(model).empty()) {
        lastError_ = "Model is not configured.";
        return {};
    }

    std::ostringstream body;
    body << "{"
         << "\"model\":\"" << escapeJson(model) << "\","
         << "\"prompt\":\"" << escapeJson(prompt) << "\","
         << "\"stream\":false"
         << "}";

    long status_code = 0;
    const auto raw = postJson("/api/generate", body.str(), &status_code);
    if (!lastError_.empty()) {
        return {};
    }

    const auto error = extractErrorField(raw);
    if (!error.empty()) {
        lastError_ = lowercase(error).find("model") != std::string::npos
            ? "Model not found. Run: ollama list"
            : error;
        return {};
    }

    const auto response = trim(extractResponseField(raw));
    if (response.empty()) {
        lastError_ = "No response from Ollama.";
        return {};
    }

    return response;
}

std::string OllamaManager::generateClassReport(const std::vector<Student>& students) {
    std::ostringstream prompt;
    prompt << "You are an academic assistant. Analyze this student dataset and provide:\n"
           << "1. Overall class performance\n"
           << "2. Highest and lowest performance\n"
           << "3. Grade distribution\n"
           << "4. Students who may need support\n"
           << "5. Short recommendations\n\n"
           << "Student data:\n"
           << "ID,Name,Gender,Average,Grade\n";

    for (const auto& student : students) {
        prompt << student.id << ','
               << student.name << ','
               << student.gender << ','
               << student.average << ','
               << student.grade << '\n';
    }

    return ask(prompt.str());
}

std::string OllamaManager::generateStudentSummary(const Student& student) {
    std::ostringstream prompt;
    prompt << "Analyze this student:\n"
           << "ID: " << student.id << '\n'
           << "Name: " << student.name << '\n'
           << "Gender: " << student.gender << '\n'
           << "Average: " << student.average << '\n'
           << "Grade: " << student.grade << "\n\n"
           << "Give a short academic performance summary and improvement suggestion.";
    return ask(prompt.str());
}

std::string OllamaManager::explainCode(const std::string& codeOrQuestion) {
    std::ostringstream prompt;
    prompt << "You are a local C++ and tooling assistant. Help with this request.\n\n"
           << codeOrQuestion;
    return askWithModel(codeModel_, prompt.str());
}

std::string OllamaManager::postJson(const std::string& endpoint, const std::string& jsonBody, long* statusCode) {
    CURL* curl = curl_easy_init();
    if (!curl) {
        lastError_ = "Could not initialize libcurl.";
        return {};
    }

    std::string response;
    struct curl_slist* headers = nullptr;
    headers = curl_slist_append(headers, "Content-Type: application/json");

    curl_easy_setopt(curl, CURLOPT_URL, joinUrl(baseUrl_, endpoint).c_str());
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
    curl_easy_setopt(curl, CURLOPT_POST, 1L);
    curl_easy_setopt(curl, CURLOPT_POSTFIELDS, jsonBody.c_str());
    curl_easy_setopt(curl, CURLOPT_POSTFIELDSIZE, static_cast<long>(jsonBody.size()));
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, writeCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, timeoutSeconds_);
    curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, 5L);

    const auto result = curl_easy_perform(curl);
    long local_status = 0;
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &local_status);
    if (statusCode != nullptr) {
        *statusCode = local_status;
    }

    if (result != CURLE_OK) {
        if (result == CURLE_OPERATION_TIMEDOUT) {
            lastError_ = "Ollama request timed out. Try smaller model or shorter prompt.";
        } else if (result == CURLE_COULDNT_CONNECT) {
            lastError_ = "Ollama is not running. Please start it with: ollama serve";
        } else {
            lastError_ = curl_easy_strerror(result);
        }
    }

    curl_slist_free_all(headers);
    curl_easy_cleanup(curl);
    return response;
}

std::string OllamaManager::getRequest(const std::string& endpoint, long* statusCode) {
    CURL* curl = curl_easy_init();
    if (!curl) {
        lastError_ = "Could not initialize libcurl.";
        return {};
    }

    std::string response;
    curl_easy_setopt(curl, CURLOPT_URL, joinUrl(baseUrl_, endpoint).c_str());
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, writeCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 5L);
    curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, 3L);

    const auto result = curl_easy_perform(curl);
    long local_status = 0;
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &local_status);
    if (statusCode != nullptr) {
        *statusCode = local_status;
    }

    if (result != CURLE_OK) {
        lastError_ = result == CURLE_COULDNT_CONNECT
            ? "Ollama is not running. Please start it with: ollama serve"
            : curl_easy_strerror(result);
    }

    curl_easy_cleanup(curl);
    return response;
}

std::string OllamaManager::escapeJson(const std::string& text) const {
    std::ostringstream escaped;
    for (char ch : text) {
        switch (ch) {
            case '\\': escaped << "\\\\"; break;
            case '"': escaped << "\\\""; break;
            case '\n': escaped << "\\n"; break;
            case '\r': escaped << "\\r"; break;
            case '\t': escaped << "\\t"; break;
            default: escaped << ch; break;
        }
    }
    return escaped.str();
}

std::string OllamaManager::extractResponseField(const std::string& json) const {
    const std::string key = "\"response\":\"";
    const auto start = json.find(key);
    if (start == std::string::npos) {
        return {};
    }

    std::string raw;
    bool escaped = false;
    for (std::size_t i = start + key.size(); i < json.size(); ++i) {
        const char ch = json[i];
        if (escaped) {
            raw.push_back(ch);
            escaped = false;
            continue;
        }
        if (ch == '\\') {
            escaped = true;
            raw.push_back(ch);
            continue;
        }
        if (ch == '"') {
            break;
        }
        raw.push_back(ch);
    }

    return unescapeJsonString(raw);
}

std::string OllamaManager::extractErrorField(const std::string& json) const {
    const std::string key = "\"error\":\"";
    const auto start = json.find(key);
    if (start == std::string::npos) {
        return {};
    }

    std::string raw;
    bool escaped = false;
    for (std::size_t i = start + key.size(); i < json.size(); ++i) {
        const char ch = json[i];
        if (escaped) {
            raw.push_back(ch);
            escaped = false;
            continue;
        }
        if (ch == '\\') {
            escaped = true;
            raw.push_back(ch);
            continue;
        }
        if (ch == '"') {
            break;
        }
        raw.push_back(ch);
    }

    return unescapeJsonString(raw);
}

std::string OllamaManager::unescapeJsonString(const std::string& value) const {
    std::string output;
    bool escaped = false;
    for (char ch : value) {
        if (!escaped) {
            if (ch == '\\') {
                escaped = true;
            } else {
                output.push_back(ch);
            }
            continue;
        }

        switch (ch) {
            case 'n': output.push_back('\n'); break;
            case 'r': output.push_back('\r'); break;
            case 't': output.push_back('\t'); break;
            case '\\': output.push_back('\\'); break;
            case '"': output.push_back('"'); break;
            default: output.push_back(ch); break;
        }
        escaped = false;
    }
    return output;
}

