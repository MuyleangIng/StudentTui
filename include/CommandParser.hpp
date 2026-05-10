#pragma once

#include <string>
#include <vector>

struct CommandInfo {
    std::string command;
    std::string alias;
    std::string category;
    std::string description;
    bool confirm = false;
};

enum class CommandType {
    Empty,
    Help,
    Login,
    Logout,
    Dashboard,
    Students,
    Add,
    Edit,
    Delete,
    Search,
    Sort,
    Filter,
    Export,
    Import,
    Email,
    Settings,
    About,
    Clear,
    Exit,
    Next,
    Prev,
    Theme,
    ExportFolder,
    Ai,
    Cancel,
    Unknown
};

struct ParsedCommand {
    CommandType type = CommandType::Unknown;
    std::string raw;
    std::vector<std::string> args;
    std::string error;
};

class CommandParser {
public:
    static ParsedCommand parse(const std::string& input);
    static std::vector<std::string> supportedCommands();
    static std::vector<CommandInfo> commandInfos();
    static std::string commandName(CommandType type);
    static std::string suggestCommand(const std::string& input);
};
