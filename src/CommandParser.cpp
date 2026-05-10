#include "CommandParser.hpp"

#include <algorithm>
#include <cctype>
#include <sstream>
#include <unordered_map>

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

std::vector<std::string> tokenize(const std::string& input) {
    std::vector<std::string> tokens;
    std::string current;
    bool in_quotes = false;

    for (char ch : input) {
        if (ch == '"') {
            in_quotes = !in_quotes;
            continue;
        }

        if (std::isspace(static_cast<unsigned char>(ch)) && !in_quotes) {
            if (!current.empty()) {
                tokens.push_back(current);
                current.clear();
            }
            continue;
        }

        current.push_back(ch);
    }

    if (!current.empty()) {
        tokens.push_back(current);
    }

    return tokens;
}

std::string normalizeCommand(std::string input) {
    input = trim(input);
    std::transform(input.begin(), input.end(), input.begin(), [](unsigned char ch) {
        return static_cast<char>(std::tolower(ch));
    });
    if (input.empty()) {
        return {};
    }
    if (input == "cancel") {
        return "/cancel";
    }
    if (input.front() != '/') {
        input.insert(input.begin(), '/');
    }
    return input;
}

const std::vector<CommandInfo>& commands() {
    static const std::vector<CommandInfo> entries = {
        {"/help", "help", "local", "Show available commands", false},
        {"/login", "login", "auth", "Login as admin", false},
        {"/logout", "logout", "auth", "Logout current user", false},
        {"/dashboard", "dashboard", "local", "Show dashboard overview", false},
        {"/students", "students", "local", "View student list", false},
        {"/add", "add", "form", "Add new student", false},
        {"/edit", "edit", "form", "Edit selected student", false},
        {"/delete", "delete", "confirm", "Delete selected student", true},
        {"/search", "search", "local", "Search students by ID or name", false},
        {"/sort", "sort", "local", "Sort students by score", false},
        {"/filter", "filter", "local", "Filter by grade or gender", false},
        {"/export", "export", "modal", "Export students to CSV", false},
        {"/import", "import", "modal", "Import students from CSV", false},
        {"/email", "email", "local", "Prepare email report", false},
        {"/settings", "settings", "local", "Show settings", false},
        {"/about", "about", "local", "Show about page", false},
        {"/clear", "clear", "local", "Clear output", false},
        {"/exit", "exit", "confirm", "Exit program", true},
        {"/next", "next", "local", "Go to next page", false},
        {"/prev", "prev", "local", "Go to previous page", false},
        {"/theme", "theme", "local", "Change theme", false},
        {"/export-folder", "export-folder", "local", "Change export folder", false},
        {"/ai", "ai", "ai", "Open AI assistant or run AI commands", false},
        {"/cancel", "cancel", "local", "Cancel current form", false},
    };
    return entries;
}

const std::unordered_map<std::string, CommandType>& commandMap() {
    static const std::unordered_map<std::string, CommandType> map = {
        {"/help", CommandType::Help}, {"help", CommandType::Help},
        {"/login", CommandType::Login}, {"login", CommandType::Login},
        {"/logout", CommandType::Logout}, {"logout", CommandType::Logout},
        {"/dashboard", CommandType::Dashboard}, {"dashboard", CommandType::Dashboard},
        {"/students", CommandType::Students}, {"students", CommandType::Students},
        {"/add", CommandType::Add}, {"add", CommandType::Add},
        {"/edit", CommandType::Edit}, {"edit", CommandType::Edit},
        {"/delete", CommandType::Delete}, {"delete", CommandType::Delete},
        {"/search", CommandType::Search}, {"search", CommandType::Search},
        {"/sort", CommandType::Sort}, {"sort", CommandType::Sort},
        {"/filter", CommandType::Filter}, {"filter", CommandType::Filter},
        {"/export", CommandType::Export}, {"export", CommandType::Export},
        {"/import", CommandType::Import}, {"import", CommandType::Import},
        {"/email", CommandType::Email}, {"email", CommandType::Email},
        {"/settings", CommandType::Settings}, {"settings", CommandType::Settings},
        {"/about", CommandType::About}, {"about", CommandType::About},
        {"/clear", CommandType::Clear}, {"clear", CommandType::Clear},
        {"/exit", CommandType::Exit}, {"exit", CommandType::Exit},
        {"/next", CommandType::Next}, {"next", CommandType::Next},
        {"/prev", CommandType::Prev}, {"prev", CommandType::Prev},
        {"/theme", CommandType::Theme}, {"theme", CommandType::Theme},
        {"/export-folder", CommandType::ExportFolder}, {"export-folder", CommandType::ExportFolder},
        {"/ai", CommandType::Ai}, {"ai", CommandType::Ai},
        {"/cancel", CommandType::Cancel}, {"cancel", CommandType::Cancel},
    };
    return map;
}

int distance(const std::string& left, const std::string& right) {
    const std::size_t rows = left.size() + 1;
    const std::size_t cols = right.size() + 1;
    std::vector<int> dp(rows * cols, 0);

    for (std::size_t i = 0; i < rows; ++i) {
        dp[i * cols] = static_cast<int>(i);
    }
    for (std::size_t j = 0; j < cols; ++j) {
        dp[j] = static_cast<int>(j);
    }

    for (std::size_t i = 1; i < rows; ++i) {
        for (std::size_t j = 1; j < cols; ++j) {
            const int cost = left[i - 1] == right[j - 1] ? 0 : 1;
            dp[i * cols + j] = std::min({
                dp[(i - 1) * cols + j] + 1,
                dp[i * cols + (j - 1)] + 1,
                dp[(i - 1) * cols + (j - 1)] + cost
            });
        }
    }

    return dp.back();
}

}  // namespace

ParsedCommand CommandParser::parse(const std::string& input) {
    ParsedCommand result;
    result.raw = trim(input);

    if (result.raw.empty()) {
        result.type = CommandType::Empty;
        return result;
    }

    const auto tokens = tokenize(result.raw);
    if (tokens.empty()) {
        result.type = CommandType::Empty;
        return result;
    }

    const auto command = normalizeCommand(tokens.front());
    const auto found = commandMap().find(command);
    if (found == commandMap().end()) {
        result.type = CommandType::Unknown;
        const auto suggestion = suggestCommand(tokens.front());
        result.error = "ERROR: Unknown command \"" + tokens.front() + "\".";
        if (!suggestion.empty()) {
            result.error += "\nDid you mean \"" + suggestion + "\"?";
        } else {
            result.error += "\nTry /help.";
        }
        return result;
    }

    result.type = found->second;
    result.args.assign(tokens.begin() + 1, tokens.end());
    return result;
}

std::vector<std::string> CommandParser::supportedCommands() {
    std::vector<std::string> items;
    items.reserve(commands().size());
    for (const auto& info : commands()) {
        items.push_back(info.command);
    }
    return items;
}

std::vector<CommandInfo> CommandParser::commandInfos() {
    return commands();
}

std::string CommandParser::commandName(CommandType type) {
    switch (type) {
        case CommandType::Help:
            return "/help";
        case CommandType::Login:
            return "/login";
        case CommandType::Logout:
            return "/logout";
        case CommandType::Dashboard:
            return "/dashboard";
        case CommandType::Students:
            return "/students";
        case CommandType::Add:
            return "/add";
        case CommandType::Edit:
            return "/edit";
        case CommandType::Delete:
            return "/delete";
        case CommandType::Search:
            return "/search";
        case CommandType::Sort:
            return "/sort";
        case CommandType::Filter:
            return "/filter";
        case CommandType::Export:
            return "/export";
        case CommandType::Import:
            return "/import";
        case CommandType::Email:
            return "/email";
        case CommandType::Settings:
            return "/settings";
        case CommandType::About:
            return "/about";
        case CommandType::Clear:
            return "/clear";
        case CommandType::Exit:
            return "/exit";
        case CommandType::Next:
            return "/next";
        case CommandType::Prev:
            return "/prev";
        case CommandType::Theme:
            return "/theme";
        case CommandType::ExportFolder:
            return "/export-folder";
        case CommandType::Ai:
            return "/ai";
        case CommandType::Cancel:
            return "/cancel";
        case CommandType::Empty:
            return "";
        case CommandType::Unknown:
        default:
            return "unknown";
    }
}

std::string CommandParser::suggestCommand(const std::string& input) {
    const auto token = lowercase(trim(input));
    if (token.empty()) {
        return {};
    }

    int best_score = 9999;
    std::string best;

    for (const auto& info : commands()) {
        const auto slash_name = lowercase(info.command);
        const auto alias_name = lowercase(info.alias);
        if (slash_name.find(token) != std::string::npos || alias_name.find(token) != std::string::npos) {
            return info.command;
        }

        const int score = std::min(distance(token, slash_name), distance(token, alias_name));
        if (score < best_score) {
            best_score = score;
            best = info.command;
        }
    }

    return best_score <= 4 ? best : std::string{};
}
