#pragma once

#include "CommandParser.hpp"
#include "CsvManager.hpp"
#include "DatabaseManager.hpp"
#include "OllamaManager.hpp"
#include "Student.hpp"
#include "StudentManager.hpp"
#include "Theme.hpp"
#include "UserManager.hpp"

#include <ftxui/component/component.hpp>
#include <ftxui/component/screen_interactive.hpp>
#include <ftxui/dom/elements.hpp>

#include <atomic>
#include <filesystem>
#include <future>
#include <functional>
#include <string>
#include <vector>

class TuiApp {
public:
    TuiApp();
    int run();

private:
    enum class Screen {
        Welcome,
        Dashboard,
        Students,
        Ai,
        Help,
        About,
        Settings,
    };

    enum class ModalType {
        None,
        Login,
        LogoutConfirm,
        StudentDetails,
        AddStudent,
        EditStudent,
        EditStudentId,
        DeleteConfirm,
        ExportConfirm,
        ExportCustomPath,
    };

    enum class StatusType {
        Info,
        Success,
        Warning,
        Error,
    };

    void configureComponents();
    void initializeStorage();
    bool handleGlobalEvent(const ftxui::Event& event);
    void submitInput();
    void handleCommand(const std::string& command);

    void runCommand(const ParsedCommand& command);
    void executeCommand(const std::string& raw);
    void exitApp();
    void handleAiCommand(const std::vector<std::string>& args);
    void startAiTask(const std::string& modeLabel, std::function<std::string()> task);
    void pollAiTask();

    void setScreen(Screen screen);
    void openModal(ModalType modal);
    void closeModal();

    void openLoginModal();
    void openLogoutModal();
    void openAddModal();
    void openEditModalForSelected();
    void openEditModalForId(const std::string& id);
    void openEditIdPrompt();
    void openDeleteModalForSelected();
    void openDeleteModalForId(const std::string& id);
    void openStudentDetails();
    void openExportModal();

    void handleModalSubmit(const std::string& value);
    void handleLoginSubmit(const std::string& value);
    void handleAddSubmit(const std::string& value);
    void handleEditSubmit(const std::string& value);
    void handleEditIdSubmit(const std::string& value);
    void handleDeleteSubmit(const std::string& value);
    void handleLogoutSubmit(const std::string& value);
    void handleExportConfirmSubmit(const std::string& value);
    void handleExportPathSubmit(const std::string& value);

    void updateStudentsView(const std::vector<Student>& students, const std::string& title);
    void syncStudentsView();
    void changeStudentPage(int delta);
    void moveStudentSelection(int delta);
    void selectStudentById(const std::string& id);

    bool requireLoggedIn();
    bool requireStudentView();
    bool requireStudentManagement();
    bool requireExport();

    void showDashboard();
    void showAi();
    void showHelp();
    void showAbout();
    void showSettings();

    void setStatus(StatusType type, const std::string& message);
    void setTask(const std::string& state, const std::string& next);
    void pushRecentActivity(const std::string& text);
    void appendOutput(const std::string& line);
    void appendOutputBlock(const std::string& text);

    std::string currentTime() const;
    std::string promptHint() const;
    std::string modalHint() const;
    std::string exportDefaultPath() const;

    void openPalette();
    void closePalette();
    void updatePalette();
    void movePalette(int delta);
    void fillPaletteSelection();
    void runPaletteSelection();

    ftxui::Element renderLayout();
    ftxui::Element renderMainPanel() const;
    ftxui::Element renderSidebar() const;
    ftxui::Element renderStatusRows(const std::vector<std::pair<std::string, std::string>>& rows) const;
    ftxui::Element renderFooter() const;
    ftxui::Element renderPalette() const;
    ftxui::Element renderModal() const;
    ftxui::Element renderDashboard() const;
    ftxui::Element renderStudents() const;
    ftxui::Element renderAi() const;
    ftxui::Element renderHelp() const;
    ftxui::Element renderWelcome() const;
    ftxui::Element renderSimplePage(const std::string& title, const std::vector<std::string>& lines) const;
    ftxui::Element renderOutputHistory() const;

    DatabaseManager database_;
    StudentManager students_;
    UserManager users_;
    OllamaManager ollama_;
    Theme theme_;

    ftxui::Component input_;
    ftxui::Component container_;

    std::function<void()> exit_loop_;
    std::atomic<bool> running_ = false;

    Screen screen_ = Screen::Welcome;
    ModalType modal_ = ModalType::None;
    StatusType status_type_ = StatusType::Info;

    std::string input_text_;
    std::string status_message_ = "Type login or press Tab for command suggestions.";

    std::vector<CommandInfo> command_infos_;
    std::vector<int> palette_matches_;
    int palette_selected_ = 0;
    int palette_offset_ = 0;
    int palette_page_size_ = 10;
    bool palette_open_ = false;
    bool palette_requested_ = false;

    std::vector<std::string> quick_menu_ = {"dashboard", "students", "add", "export", "help"};
    std::vector<std::string> ai_history_;
    std::vector<std::string> output_history_;

    std::vector<Student> current_view_;
    std::string current_view_title_ = "Students";
    int current_page_ = 0;
    int page_size_ = 10;
    int selected_index_ = 0;

    std::filesystem::path database_path_ = "data/students.db";
    std::filesystem::path export_folder_ = "exports";
    std::string last_export_path_ = "exports/students.csv";
    std::string pending_export_path_;
    bool pending_overwrite_check_ = false;

    std::string task_state_ = "Idle";
    std::string next_action_ = "Login to continue";
    std::vector<std::string> recent_activity_;
    bool ai_enabled_ = true;
    bool ai_online_ = false;
    std::string ai_default_model_ = "qwen3:30b-a3b";
    std::string ai_code_model_ = "codellama:latest";
    std::string ai_base_url_ = "http://localhost:11434";
    int ai_timeout_seconds_ = 120;
    bool ai_request_in_flight_ = false;
    std::string ai_pending_label_;
    std::future<std::string> ai_future_;

    std::string modal_error_;
    int modal_step_ = 0;
    Student draft_;
    std::string login_username_;
    std::string login_password_;
    std::string target_student_id_;
};
