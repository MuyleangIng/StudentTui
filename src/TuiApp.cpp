#include "TuiApp.hpp"

#include <ftxui/component/component_options.hpp>
#include <ftxui/component/event.hpp>

#include <algorithm>
#include <chrono>
#include <cctype>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <thread>
#include <utility>
#include <chrono>

using namespace ftxui;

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

bool parseAverage(const std::string& value, double& average) {
    try {
        std::size_t used = 0;
        const auto text = trim(value);
        average = std::stod(text, &used);
        return used == text.size();
    } catch (...) {
        return false;
    }
}

std::string fixedOne(double value) {
    std::ostringstream stream;
    stream << std::fixed << std::setprecision(1) << value;
    return stream.str();
}

std::string fit(std::string value, std::size_t width) {
    if (value.size() <= width) {
        value.append(width - value.size(), ' ');
        return value;
    }

    if (width <= 1) {
        return value.substr(0, width);
    }

    return value.substr(0, width - 1) + ".";
}

std::string statusText(double average) {
    return average >= 50.0 ? "Pass" : "Fail";
}

std::string joinArgs(const std::vector<std::string>& args, std::size_t start_index) {
    std::ostringstream joined;
    for (std::size_t i = start_index; i < args.size(); ++i) {
        if (i > start_index) {
            joined << ' ';
        }
        joined << args[i];
    }
    return joined.str();
}

bool isYes(const std::string& value) {
    const auto normalized = lowercase(trim(value));
    return normalized == "y" || normalized == "yes";
}

bool isNo(const std::string& value) {
    const auto normalized = lowercase(trim(value));
    return normalized == "n" || normalized == "no";
}

}  // namespace

TuiApp::TuiApp()
    : students_(database_) {
    command_infos_ = CommandParser::commandInfos();
    ollama_.setBaseUrl(ai_base_url_);
    ollama_.setModel(ai_default_model_);
    ollama_.setCodeModel(ai_code_model_);
    ollama_.setTimeoutSeconds(ai_timeout_seconds_);
    configureComponents();
}

int TuiApp::run() {
    initializeStorage();
    openLoginModal();

    auto screen = ScreenInteractive::Fullscreen();
    exit_loop_ = screen.ExitLoopClosure();

    auto renderer = Renderer(container_, [&] {
        return renderLayout();
    });

    auto app = CatchEvent(renderer, [&](Event event) {
        return handleGlobalEvent(event);
    });

    running_ = true;
    std::thread refresh_thread([&] {
        while (running_) {
            std::this_thread::sleep_for(std::chrono::seconds(1));
            screen.PostEvent(Event::Custom);
        }
    });

    screen.Loop(app);
    running_ = false;
    if (refresh_thread.joinable()) {
        refresh_thread.join();
    }
    return 0;
}

void TuiApp::configureComponents() {
    InputOption option;
    option.content = &input_text_;
    option.placeholder = "Type command or press Tab for suggestions...";
    option.multiline = false;
    option.on_change = [&] {
        if (modal_ == ModalType::None && input_text_ == "/") {
            openPalette();
        } else if (palette_open_ && !palette_requested_) {
            closePalette();
        }
        if (palette_open_) {
            updatePalette();
        }
    };
    option.on_enter = [&] {
        if (palette_open_ && trim(input_text_) == "/") {
            runPaletteSelection();
            return;
        }
        submitInput();
    };

    input_ = Input(option);
    container_ = Container::Vertical({input_});
}

void TuiApp::initializeStorage() {
    std::error_code ec;
    std::filesystem::create_directories(export_folder_, ec);
    last_export_path_ = exportDefaultPath();

    std::string error;
    if (!database_.open(database_path_, error)) {
        setStatus(StatusType::Error, "Could not open SQLite database: " + error);
        return;
    }

    if (!students_.load(error)) {
        setStatus(StatusType::Error, "Could not load students: " + error);
        return;
    }

    current_view_ = students_.allStudents();
    recent_activity_ = {"System started", "Ready for login"};
    ai_online_ = ollama_.isServerRunning();
    output_history_ = {
        "Welcome to Student Management TUI.",
        "Type /help, /students, /ai, or press Tab for command suggestions.",
    };
    setTask("Idle", "Login to continue");
}

bool TuiApp::handleGlobalEvent(const Event& event) {
    if (event == Event::Custom) {
        pollAiTask();
        return false;
    }

    if (event == Event::F1) {
        showHelp();
        return true;
    }
    if (event == Event::F2) {
        if (requireLoggedIn()) {
            showDashboard();
        }
        return true;
    }
    if (event == Event::F3) {
        if (requireStudentView()) {
            syncStudentsView();
            setScreen(Screen::Students);
        }
        return true;
    }
    if (event == Event::Special(std::string(1, static_cast<char>(12)))) {
        setStatus(StatusType::Info, "Screen cleared.");
        return true;
    }
    if (event == Event::Special(std::string(1, static_cast<char>(3)))) {
        exitApp();
        return true;
    }

    if (event == Event::Tab) {
        if (palette_open_) {
            fillPaletteSelection();
        } else {
            openPalette();
            palette_requested_ = true;
        }
        return true;
    }

    if (event == Event::Escape) {
        if (palette_open_) {
            closePalette();
        } else if (modal_ != ModalType::None) {
            closeModal();
        } else if (screen_ == Screen::Students) {
            showDashboard();
        }
        return true;
    }

    if (palette_open_) {
        if (event == Event::ArrowDown) {
            movePalette(1);
            return true;
        }
        if (event == Event::ArrowUp) {
            movePalette(-1);
            return true;
        }
        if (event == Event::PageDown) {
            movePalette(palette_page_size_);
            return true;
        }
        if (event == Event::PageUp) {
            movePalette(-palette_page_size_);
            return true;
        }
    }

    if (modal_ == ModalType::StudentDetails && event.is_character()) {
        const auto key = lowercase(event.character());
        if (key == "e") {
            openEditModalForSelected();
            return true;
        }
        if (key == "d") {
            openDeleteModalForSelected();
            return true;
        }
    }

    if (screen_ == Screen::Students && modal_ == ModalType::None && !palette_open_) {
        if (event == Event::ArrowDown) {
            moveStudentSelection(1);
            return true;
        }
        if (event == Event::ArrowUp) {
            moveStudentSelection(-1);
            return true;
        }
        if (event == Event::ArrowLeft || event == Event::PageUp) {
            changeStudentPage(-1);
            return true;
        }
        if (event == Event::ArrowRight || event == Event::PageDown) {
            changeStudentPage(1);
            return true;
        }
        if (event == Event::Return) {
            openStudentDetails();
            return true;
        }
        if (event.is_character()) {
            const auto key = lowercase(event.character());
            if (key == "a") {
                openAddModal();
                return true;
            }
            if (key == "e") {
                openEditModalForSelected();
                return true;
            }
            if (key == "d") {
                openDeleteModalForSelected();
                return true;
            }
            if (key == "x") {
                openExportModal();
                return true;
            }
        }
    }

    return false;
}

void TuiApp::submitInput() {
    const std::string value = trim(input_text_);
    input_text_.clear();
    closePalette();

    if (value.empty()) {
        return;
    }

    if (lowercase(value) == "cancel" || lowercase(value) == "/cancel") {
        closeModal();
        return;
    }

    if (modal_ != ModalType::None) {
        if (!value.empty() && value.front() == '/') {
            setStatus(StatusType::Warning, "Finish the current form or press Esc / type cancel.");
            return;
        }
        handleModalSubmit(value);
        return;
    }

    handleCommand(value);
}

void TuiApp::handleCommand(const std::string& command) {
    appendOutput("> " + command);
    executeCommand(command);
}

void TuiApp::runCommand(const ParsedCommand& command) {
    if (command.type == CommandType::Empty) {
        return;
    }
    if (command.type == CommandType::Unknown) {
        setStatus(StatusType::Error, command.error);
        return;
    }

    switch (command.type) {
        case CommandType::Help:
            showHelp();
            break;
        case CommandType::Login:
            openLoginModal();
            break;
        case CommandType::Logout:
            openLogoutModal();
            break;
        case CommandType::Dashboard:
            if (requireLoggedIn()) {
                showDashboard();
            }
            break;
        case CommandType::Students:
            if (requireStudentView()) {
                syncStudentsView();
                setScreen(Screen::Students);
                setStatus(StatusType::Info, "Viewing students.");
            }
            break;
        case CommandType::Add:
            openAddModal();
            break;
        case CommandType::Edit:
            if (!command.args.empty()) {
                openEditModalForId(command.args[0]);
            } else {
                openEditModalForSelected();
            }
            break;
        case CommandType::Delete:
            if (!command.args.empty()) {
                openDeleteModalForId(command.args[0]);
            } else {
                openDeleteModalForSelected();
            }
            break;
        case CommandType::Search:
            if (!requireStudentView()) {
                break;
            }
            if (command.args.empty()) {
                setStatus(StatusType::Error, "Usage: search <keyword>");
            } else {
                updateStudentsView(students_.search(command.args[0]), "Students");
                setScreen(Screen::Students);
                setStatus(StatusType::Info, "Search results for " + command.args[0] + ".");
            }
            break;
        case CommandType::Sort:
            if (!requireStudentView()) {
                break;
            }
            if (command.args.size() != 1) {
                setStatus(StatusType::Error, "Usage: sort score-desc or sort score-asc");
            } else {
                updateStudentsView(students_.sortedByScore(command.args[0] == "score-desc"), "Students");
                setScreen(Screen::Students);
                setStatus(StatusType::Info, "Students sorted by score.");
            }
            break;
        case CommandType::Filter:
            if (!requireStudentView()) {
                break;
            }
            if (command.args.size() != 2) {
                setStatus(StatusType::Error, "Usage: filter grade A or filter gender Male");
            } else if (lowercase(command.args[0]) == "grade") {
                updateStudentsView(students_.filterByGrade(command.args[1]), "Students");
                setScreen(Screen::Students);
                setStatus(StatusType::Info, "Filtered by grade " + command.args[1] + ".");
            } else if (lowercase(command.args[0]) == "gender") {
                updateStudentsView(students_.filterByGender(command.args[1]), "Students");
                setScreen(Screen::Students);
                setStatus(StatusType::Info, "Filtered by gender " + command.args[1] + ".");
            } else {
                setStatus(StatusType::Error, "Filter field must be grade or gender.");
            }
            break;
        case CommandType::Export:
            openExportModal();
            break;
        case CommandType::Import:
            setStatus(StatusType::Warning, "Import is not wired into the new dashboard flow yet.");
            break;
        case CommandType::Email:
            setStatus(StatusType::Warning, "Email is not wired into the new dashboard flow yet.");
            break;
        case CommandType::Settings:
            showSettings();
            break;
        case CommandType::About:
            showAbout();
            break;
        case CommandType::Clear:
            setStatus(StatusType::Info, "Screen cleared.");
            break;
        case CommandType::Exit:
            exitApp();
            break;
        case CommandType::Next:
            changeStudentPage(1);
            break;
        case CommandType::Prev:
            changeStudentPage(-1);
            break;
        case CommandType::Theme:
            if (command.args.size() != 1) {
                setStatus(StatusType::Error, "Usage: theme dark or theme light");
            } else {
                const auto theme_name = lowercase(command.args[0]);
                if (theme_name == "dark") {
                    theme_.setMode(ThemeMode::Dark);
                    setStatus(StatusType::Success, "Theme changed to dark.");
                } else if (theme_name == "light") {
                    theme_.setMode(ThemeMode::Light);
                    setStatus(StatusType::Success, "Theme changed to light.");
                } else {
                    setStatus(StatusType::Error, "Theme must be dark or light.");
                }
            }
            break;
        case CommandType::ExportFolder:
            if (command.args.empty()) {
                setStatus(StatusType::Error, "Usage: export-folder <path>");
            } else {
                export_folder_ = command.args[0];
                std::error_code ec;
                std::filesystem::create_directories(export_folder_, ec);
                if (ec) {
                    setStatus(StatusType::Error, "Could not create export folder: " + ec.message());
                } else {
                    last_export_path_ = exportDefaultPath();
                    setStatus(StatusType::Success, "Export folder updated.");
                }
            }
            break;
        case CommandType::Ai:
            handleAiCommand(command.args);
            break;
        case CommandType::Cancel:
            closeModal();
            break;
        case CommandType::Empty:
        case CommandType::Unknown:
        default:
            break;
    }
}

void TuiApp::executeCommand(const std::string& raw) {
    runCommand(CommandParser::parse(raw));
}

void TuiApp::handleAiCommand(const std::vector<std::string>& args) {
    if (!ai_enabled_) {
        appendOutput("AI assistant is disabled in settings.");
        setStatus(StatusType::Warning, "AI assistant is disabled in settings.");
        return;
    }

    if (args.empty()) {
        showAi();
        appendOutput("AI Assistant ready.");
        appendOutput("Use /ai ask <message>, /ai report, /ai student <id>, /ai code, or /ai status.");
        setStatus(StatusType::Info, "AI assistant ready.");
        return;
    }

    const auto subcommand = lowercase(args.front());
    if (subcommand == "clear") {
        ai_history_.clear();
        output_history_.clear();
        appendOutput("AI history cleared.");
        showAi();
        setStatus(StatusType::Success, "AI chat history cleared.");
        return;
    }

    if (subcommand == "status") {
        ai_online_ = ollama_.isServerRunning();
        showAi();
        if (ai_online_) {
            appendOutput("AI Status: Online");
            appendOutput("Model: " + ollama_.getModel());
        } else {
            appendOutput(ollama_.getLastError());
        }
        setStatus(
            ai_online_ ? StatusType::Success : StatusType::Warning,
            ai_online_ ? "Ollama is running." : ollama_.getLastError()
        );
        return;
    }

    if (subcommand == "model") {
        showAi();
        if (args.size() == 1) {
            appendOutput("Current AI model: " + ollama_.getModel());
            appendOutput("Available configured models:");
            appendOutput("- " + ai_default_model_);
            appendOutput("- " + ai_code_model_);
            setStatus(StatusType::Info, "Displayed AI model configuration.");
            return;
        }

        const auto model = joinArgs(args, 1);
        ollama_.setModel(model);
        ai_default_model_ = model;
        showAi();
        appendOutput("AI model changed to: " + model);
        setStatus(StatusType::Success, "AI model changed to " + model + ".");
        return;
    }

    ai_online_ = ollama_.isServerRunning();
    if (!ai_online_) {
        showAi();
        appendOutput(ollama_.getLastError());
        setStatus(StatusType::Warning, ollama_.getLastError());
        return;
    }

    if (subcommand == "ask") {
        if (args.size() < 2) {
            appendOutput("Usage: /ai ask <message>");
            setStatus(StatusType::Error, "Usage: /ai ask <message>");
            return;
        }
        const auto prompt = joinArgs(args, 1);
        ai_history_.push_back("You: " + prompt);
        appendOutput("AI is thinking...");
        startAiTask("General assistant", [this, prompt] {
            return ollama_.ask(prompt);
        });
        return;
    }

    if (subcommand == "report") {
        if (students_.allStudents().empty()) {
            appendOutput("No student data found. Please add students first.");
            setStatus(StatusType::Warning, "No student data found. Please add students first.");
            return;
        }
        ai_history_.push_back("You: Generate a class performance summary.");
        appendOutput("AI is generating class report...");
        const auto snapshot = students_.allStudents();
        startAiTask("Class report", [this, snapshot] {
            return ollama_.generateClassReport(snapshot);
        });
        return;
    }

    if (subcommand == "student") {
        if (args.size() != 2) {
            appendOutput("Usage: /ai student <id>");
            setStatus(StatusType::Error, "Usage: /ai student <id>");
            return;
        }
        const Student* student = students_.findById(args[1]);
        if (student == nullptr) {
            appendOutput("Student not found: " + args[1]);
            setStatus(StatusType::Error, "Student ID was not found.");
            return;
        }
        ai_history_.push_back("You: Analyze student " + student->id + ".");
        appendOutput("AI is analyzing student " + student->id + "...");
        startAiTask("Student summary", [this, student_copy = *student] {
            return ollama_.generateStudentSummary(student_copy);
        });
        return;
    }

    if (subcommand == "code") {
        if (args.size() < 2) {
            appendOutput("Usage: /ai code <message>");
            setStatus(StatusType::Error, "Usage: /ai code <message>");
            return;
        }
        const auto prompt = joinArgs(args, 1);
        ai_history_.push_back("You: " + prompt);
        appendOutput("CodeLlama is thinking...");
        startAiTask("Code assistant", [this, prompt] {
            return ollama_.explainCode(prompt);
        });
        return;
    }

    appendOutput("Unknown command: /ai " + joinArgs(args, 0));
    appendOutput("Type /help to see available commands.");
    setStatus(StatusType::Error, "Unknown AI command. Try /ai, /ai status, /ai ask, /ai report, /ai student, /ai code, /ai model, or /ai clear.");
}

void TuiApp::startAiTask(const std::string& modeLabel, std::function<std::string()> task) {
    if (ai_request_in_flight_) {
        setStatus(StatusType::Warning, "An AI request is already running. Please wait.");
        return;
    }

    showAi();
    ai_request_in_flight_ = true;
    ai_pending_label_ = modeLabel;
    setTask("AI thinking", modeLabel);
    setStatus(StatusType::Info, "Thinking...");
    ai_future_ = std::async(std::launch::async, [task = std::move(task)]() mutable {
        return task();
    });
}

void TuiApp::pollAiTask() {
    if (!ai_request_in_flight_) {
        return;
    }

    if (ai_future_.valid() &&
        ai_future_.wait_for(std::chrono::milliseconds(0)) == std::future_status::ready) {
        ai_request_in_flight_ = false;
        const auto response = ai_future_.get();
        ai_online_ = ollama_.getLastError().empty();
        if (!ollama_.getLastError().empty()) {
            ai_history_.push_back("Assistant: " + ollama_.getLastError());
            appendOutput(ollama_.getLastError());
            setStatus(StatusType::Error, ollama_.getLastError());
        } else if (trim(response).empty()) {
            ai_history_.push_back("Assistant: No response from Ollama.");
            appendOutput("No response from Ollama.");
            setStatus(StatusType::Warning, "No response from Ollama.");
        } else {
            ai_history_.push_back("Assistant:");
            std::istringstream stream(response);
            std::string line;
            while (std::getline(stream, line)) {
                ai_history_.push_back("  " + line);
                appendOutput(line);
            }
            setStatus(StatusType::Success, "AI response received from " + ollama_.getModel() + ".");
        }
        if (ai_history_.size() > 120) {
            ai_history_.erase(ai_history_.begin(), ai_history_.begin() + static_cast<long>(ai_history_.size() - 120));
        }
        ai_pending_label_.clear();
        setTask("AI ready", "Ask another question");
    }
}

void TuiApp::exitApp() {
    setStatus(StatusType::Info, "Exiting StudentTUI.");
    running_ = false;
    if (exit_loop_) {
        exit_loop_();
    }
}

void TuiApp::setScreen(Screen screen) {
    screen_ = screen;
}

void TuiApp::openModal(ModalType modal) {
    modal_ = modal;
    modal_error_.clear();
    modal_step_ = 0;
    input_text_.clear();
    closePalette();
}

void TuiApp::closeModal() {
    modal_ = ModalType::None;
    modal_error_.clear();
    modal_step_ = 0;
    input_text_.clear();
}

void TuiApp::openLoginModal() {
    openModal(ModalType::Login);
    login_username_.clear();
    login_password_.clear();
    setTask("Login", "Enter username");
    setStatus(StatusType::Info, "Login required.");
}

void TuiApp::openLogoutModal() {
    if (!users_.isLoggedIn()) {
        setStatus(StatusType::Warning, "You are already in guest mode.");
        return;
    }
    openModal(ModalType::LogoutConfirm);
    setTask("Logout", "Confirm logout");
}

void TuiApp::openAddModal() {
    if (!requireStudentManagement()) {
        return;
    }
    openModal(ModalType::AddStudent);
    draft_ = Student{};
    setTask("Add student", "Enter student ID");
}

void TuiApp::openEditModalForSelected() {
    if (!requireStudentManagement()) {
        return;
    }
    if (screen_ == Screen::Students && !current_view_.empty()) {
        const int index = current_page_ * page_size_ + selected_index_;
        if (index >= 0 && index < static_cast<int>(current_view_.size())) {
            openEditModalForId(current_view_[static_cast<std::size_t>(index)].id);
            return;
        }
    }
    openEditIdPrompt();
}

void TuiApp::openEditModalForId(const std::string& id) {
    if (!requireStudentManagement()) {
        return;
    }
    const Student* student = students_.findById(id);
    if (student == nullptr) {
        setStatus(StatusType::Error, "Student ID was not found.");
        return;
    }
    draft_ = *student;
    target_student_id_ = student->id;
    openModal(ModalType::EditStudent);
    setTask("Edit student", "Update name");
}

void TuiApp::openEditIdPrompt() {
    if (!requireStudentManagement()) {
        return;
    }
    openModal(ModalType::EditStudentId);
    setTask("Edit student", "Enter student ID");
}

void TuiApp::openDeleteModalForSelected() {
    if (!requireStudentManagement()) {
        return;
    }
    if (screen_ == Screen::Students && !current_view_.empty()) {
        const int index = current_page_ * page_size_ + selected_index_;
        if (index >= 0 && index < static_cast<int>(current_view_.size())) {
            openDeleteModalForId(current_view_[static_cast<std::size_t>(index)].id);
            return;
        }
    }
    setStatus(StatusType::Warning, "Select a student first.");
}

void TuiApp::openDeleteModalForId(const std::string& id) {
    if (!requireStudentManagement()) {
        return;
    }
    const Student* student = students_.findById(id);
    if (student == nullptr) {
        setStatus(StatusType::Error, "Student ID was not found.");
        return;
    }
    target_student_id_ = id;
    openModal(ModalType::DeleteConfirm);
    setTask("Delete student", "Confirm delete");
}

void TuiApp::openStudentDetails() {
    if (screen_ != Screen::Students || current_view_.empty()) {
        return;
    }
    openModal(ModalType::StudentDetails);
    setTask("Student details", "Press E or D");
}

void TuiApp::openExportModal() {
    if (!requireExport()) {
        return;
    }
    openModal(ModalType::ExportConfirm);
    pending_export_path_ = exportDefaultPath();
    pending_overwrite_check_ = false;
    setTask("Export CSV", "Choose default or custom path");
}

void TuiApp::handleModalSubmit(const std::string& value) {
    switch (modal_) {
        case ModalType::Login:
            handleLoginSubmit(value);
            break;
        case ModalType::AddStudent:
            handleAddSubmit(value);
            break;
        case ModalType::EditStudent:
            handleEditSubmit(value);
            break;
        case ModalType::EditStudentId:
            handleEditIdSubmit(value);
            break;
        case ModalType::DeleteConfirm:
            handleDeleteSubmit(value);
            break;
        case ModalType::LogoutConfirm:
            handleLogoutSubmit(value);
            break;
        case ModalType::ExportConfirm:
            handleExportConfirmSubmit(value);
            break;
        case ModalType::ExportCustomPath:
            handleExportPathSubmit(value);
            break;
        case ModalType::StudentDetails:
            setStatus(StatusType::Info, "Use E to edit, D to delete, or Esc to close.");
            break;
        case ModalType::None:
        default:
            break;
    }
}

void TuiApp::handleLoginSubmit(const std::string& value) {
    if (modal_step_ == 0) {
        login_username_ = trim(value);
        if (login_username_.empty()) {
            modal_error_ = "ERROR: Username cannot be empty.";
            return;
        }
        modal_step_ = 1;
        setTask("Login", "Enter password");
        return;
    }

    login_password_ = value;
    std::string message;
    if (!users_.login(login_username_, login_password_, message)) {
        modal_error_ = message;
        return;
    }

    closeModal();
    pushRecentActivity("Logged in as " + users_.currentUser().username);
    setStatus(StatusType::Success, message);
    showDashboard();
}

void TuiApp::handleAddSubmit(const std::string& value) {
    if (modal_step_ == 0) {
        draft_.id = trim(value);
        if (draft_.id.empty()) {
            modal_error_ = "ERROR: Student ID cannot be empty.";
            return;
        }
        if (students_.exists(draft_.id)) {
            modal_error_ = "ERROR: Student ID already exists.";
            return;
        }
        modal_step_ = 1;
        setTask("Add student", "Enter name");
        return;
    }
    if (modal_step_ == 1) {
        draft_.name = trim(value);
        if (draft_.name.empty()) {
            modal_error_ = "ERROR: Name cannot be empty.";
            return;
        }
        modal_step_ = 2;
        setTask("Add student", "Enter gender");
        return;
    }
    if (modal_step_ == 2) {
        draft_.gender = Student::normalizeGender(value);
        if (!Student::isValidGender(draft_.gender)) {
            modal_error_ = "ERROR: Gender must be Male, Female, or Other.";
            return;
        }
        modal_step_ = 3;
        setTask("Add student", "Enter average");
        return;
    }

    double average = 0.0;
    if (!parseAverage(value, average) || average < 0.0 || average > 100.0) {
        modal_error_ = "ERROR: Average must be a number from 0 to 100.";
        return;
    }
    draft_.average = average;
    draft_.grade = Student::calculateGrade(average);

    std::string message;
    if (!students_.addStudent(draft_, message)) {
        modal_error_ = message;
        return;
    }

    closeModal();
    syncStudentsView();
    selectStudentById(draft_.id);
    setScreen(Screen::Students);
    pushRecentActivity("Added student " + draft_.id + " " + draft_.name);
    setStatus(StatusType::Success, message);
}

void TuiApp::handleEditSubmit(const std::string& value) {
    if (modal_step_ == 0) {
        if (!trim(value).empty()) {
            draft_.name = trim(value);
        }
        if (draft_.name.empty()) {
            modal_error_ = "ERROR: Name cannot be empty.";
            return;
        }
        modal_step_ = 1;
        setTask("Edit student", "Update gender");
        return;
    }
    if (modal_step_ == 1) {
        if (!trim(value).empty()) {
            draft_.gender = Student::normalizeGender(value);
        }
        if (!Student::isValidGender(draft_.gender)) {
            modal_error_ = "ERROR: Gender must be Male, Female, or Other.";
            return;
        }
        modal_step_ = 2;
        setTask("Edit student", "Update average");
        return;
    }

    if (!trim(value).empty()) {
        double average = 0.0;
        if (!parseAverage(value, average) || average < 0.0 || average > 100.0) {
            modal_error_ = "ERROR: Average must be a number from 0 to 100.";
            return;
        }
        draft_.average = average;
    }
    draft_.grade = Student::calculateGrade(draft_.average);

    std::string message;
    if (!students_.updateStudent(draft_, message)) {
        modal_error_ = message;
        return;
    }

    closeModal();
    syncStudentsView();
    selectStudentById(draft_.id);
    setScreen(Screen::Students);
    pushRecentActivity("Edited student " + draft_.id);
    setStatus(StatusType::Success, message);
}

void TuiApp::handleEditIdSubmit(const std::string& value) {
    const auto id = trim(value);
    if (id.empty()) {
        modal_error_ = "ERROR: Student ID cannot be empty.";
        return;
    }
    openEditModalForId(id);
}

void TuiApp::handleDeleteSubmit(const std::string& value) {
    if (!isYes(value) && !isNo(value)) {
        modal_error_ = "Type Y/Yes or N/No.";
        return;
    }
    if (isNo(value)) {
        closeModal();
        setStatus(StatusType::Info, "Delete cancelled.");
        return;
    }

    std::string message;
    if (!students_.deleteStudent(target_student_id_, message)) {
        modal_error_ = message;
        return;
    }

    closeModal();
    syncStudentsView();
    setScreen(Screen::Students);
    pushRecentActivity("Deleted student " + target_student_id_);
    setStatus(StatusType::Success, message);
}

void TuiApp::handleLogoutSubmit(const std::string& value) {
    if (!isYes(value) && !isNo(value)) {
        modal_error_ = "Type Y/Yes or N/No.";
        return;
    }
    if (isNo(value)) {
        closeModal();
        setStatus(StatusType::Info, "Logout cancelled.");
        return;
    }

    users_.logout();
    closeModal();
    setScreen(Screen::Welcome);
    pushRecentActivity("Logged out");
    setTask("Guest", "Login to continue");
    setStatus(StatusType::Success, "SUCCESS: Logged out successfully.");
}

void TuiApp::handleExportConfirmSubmit(const std::string& value) {
    if (!isYes(value) && !isNo(value)) {
        modal_error_ = "Type Y/Yes for default or N/No for custom path.";
        return;
    }
    if (isNo(value)) {
        openModal(ModalType::ExportCustomPath);
        pending_export_path_.clear();
        setTask("Export CSV", "Enter custom path");
        return;
    }

    handleExportPathSubmit(pending_export_path_);
}

void TuiApp::handleExportPathSubmit(const std::string& value) {
    if (pending_overwrite_check_) {
        if (!isYes(value) && !isNo(value)) {
            modal_error_ = "File already exists. Type Y/Yes to overwrite or N/No to cancel.";
            return;
        }
        if (isNo(value)) {
            closeModal();
            setStatus(StatusType::Info, "Export cancelled.");
            return;
        }
    } else {
        pending_export_path_ = trim(value);
        if (pending_export_path_.empty()) {
            modal_error_ = "ERROR: Export file path cannot be empty.";
            return;
        }
    }

    std::filesystem::path path = pending_export_path_;
    std::error_code ec;
    if (!path.parent_path().empty()) {
        std::filesystem::create_directories(path.parent_path(), ec);
        if (ec) {
            modal_error_ = "ERROR: Could not create folder: " + ec.message();
            return;
        }
    }

    if (!pending_overwrite_check_ && std::filesystem::exists(path)) {
        pending_overwrite_check_ = true;
        modal_error_ = "File already exists. Type Y/Yes to overwrite or N/No to cancel.";
        return;
    }

    std::string error;
    const auto& source = current_view_.empty() ? students_.allStudents() : current_view_;
    if (!CsvManager::exportStudents(path, source, error)) {
        modal_error_ = "ERROR: " + error;
        return;
    }

    last_export_path_ = std::filesystem::absolute(path).string();
    closeModal();
    pushRecentActivity("Exported CSV");
    setStatus(StatusType::Success, "SUCCESS: Exported " + std::to_string(source.size()) + " students to " + last_export_path_);
}

void TuiApp::updateStudentsView(const std::vector<Student>& students, const std::string& title) {
    current_view_ = students;
    current_view_title_ = title;
    current_page_ = 0;
    selected_index_ = 0;
}

void TuiApp::syncStudentsView() {
    updateStudentsView(students_.allStudents(), "Students");
}

void TuiApp::changeStudentPage(int delta) {
    if (screen_ != Screen::Students) {
        return;
    }
    if (current_view_.empty()) {
        setStatus(StatusType::Warning, "No students to show.");
        return;
    }

    const int total_pages = static_cast<int>((current_view_.size() + page_size_ - 1) / page_size_);
    const int next_page = current_page_ + delta;
    if (next_page < 0) {
        setStatus(StatusType::Warning, "WARNING: Already on the first page.");
        return;
    }
    if (next_page >= total_pages) {
        setStatus(StatusType::Warning, "WARNING: Already on the last page.");
        return;
    }

    current_page_ = next_page;
    selected_index_ = 0;
    setStatus(StatusType::Info, "Viewing page " + std::to_string(current_page_ + 1) + ".");
}

void TuiApp::moveStudentSelection(int delta) {
    if (screen_ != Screen::Students || current_view_.empty()) {
        return;
    }
    const int page_start = current_page_ * page_size_;
    const int page_count = std::min(page_size_, static_cast<int>(current_view_.size()) - page_start);
    if (page_count <= 0) {
        selected_index_ = 0;
        return;
    }
    selected_index_ = std::max(0, std::min(selected_index_ + delta, page_count - 1));
}

void TuiApp::selectStudentById(const std::string& id) {
    for (int i = 0; i < static_cast<int>(current_view_.size()); ++i) {
        if (current_view_[static_cast<std::size_t>(i)].id == id) {
            current_page_ = i / page_size_;
            selected_index_ = i % page_size_;
            return;
        }
    }
}

bool TuiApp::requireLoggedIn() {
    if (!users_.isLoggedIn()) {
        setStatus(StatusType::Warning, "Please login first.");
        return false;
    }
    return true;
}

bool TuiApp::requireStudentView() {
    if (!users_.canViewStudents()) {
        setStatus(StatusType::Warning, "Please login first.");
        return false;
    }
    return true;
}

bool TuiApp::requireStudentManagement() {
    if (!users_.canManageStudents()) {
        setStatus(StatusType::Error, "This action requires Admin role.");
        return false;
    }
    return true;
}

bool TuiApp::requireExport() {
    if (!users_.canExport()) {
        setStatus(StatusType::Error, "Export requires Admin or Teacher role.");
        return false;
    }
    return true;
}

void TuiApp::showDashboard() {
    setScreen(Screen::Dashboard);
    setTask("Dashboard", "Use students, add, or export");
}

void TuiApp::showAi() {
    setScreen(Screen::Ai);
    setTask("AI assistant", ai_request_in_flight_ ? "Waiting for Ollama response" : "Use /ai ask or /ai report");
}

void TuiApp::showHelp() {
    setScreen(Screen::Help);
    setTask("Help", "Choose command or press Esc");
}

void TuiApp::showAbout() {
    setScreen(Screen::About);
    setTask("About", "Press Esc to return");
}

void TuiApp::showSettings() {
    setScreen(Screen::Settings);
    setTask("Settings", "Use theme dark or theme light");
}

void TuiApp::setStatus(StatusType type, const std::string& message) {
    status_type_ = type;
    status_message_ = message;
}

void TuiApp::setTask(const std::string& state, const std::string& next) {
    task_state_ = state;
    next_action_ = next;
}

void TuiApp::pushRecentActivity(const std::string& text) {
    recent_activity_.insert(recent_activity_.begin(), text);
    if (recent_activity_.size() > 6) {
        recent_activity_.resize(6);
    }
}

void TuiApp::appendOutput(const std::string& line) {
    output_history_.push_back(line);
    if (output_history_.size() > 80) {
        output_history_.erase(output_history_.begin(), output_history_.begin() + static_cast<long>(output_history_.size() - 80));
    }
}

void TuiApp::appendOutputBlock(const std::string& text) {
    std::istringstream stream(text);
    std::string line;
    while (std::getline(stream, line)) {
        appendOutput(line);
    }
}

std::string TuiApp::currentTime() const {
    const auto now = std::chrono::system_clock::now();
    const std::time_t time = std::chrono::system_clock::to_time_t(now);
    std::tm tm{};
#ifdef _WIN32
    localtime_s(&tm, &time);
#else
    localtime_r(&time, &tm);
#endif
    std::ostringstream stream;
    stream << std::put_time(&tm, "%H:%M:%S");
    return stream.str();
}

std::string TuiApp::promptHint() const {
    if (modal_ != ModalType::None) {
        return modalHint();
    }
    if (screen_ == Screen::Students) {
        return "Type a command or use arrows, Enter, A, E, D, X.";
    }
    if (screen_ == Screen::Ai) {
        return "Use /ai ask, /ai report, /ai student <id>, /ai code, or /ai status.";
    }
    return "Type command or press Tab for suggestions...";
}

std::string TuiApp::modalHint() const {
    switch (modal_) {
        case ModalType::Login:
            return modal_step_ == 0 ? "Enter username, then password." : "Enter password or Esc to cancel.";
        case ModalType::LogoutConfirm:
            return "Type Y or N.";
        case ModalType::AddStudent:
            return "Enter field value and press Enter.";
        case ModalType::EditStudent:
            return "Update current field and press Enter.";
        case ModalType::EditStudentId:
            return "Enter student ID to edit.";
        case ModalType::DeleteConfirm:
            return "Type Y or N.";
        case ModalType::ExportConfirm:
            return "Type Y for default path or N for custom path.";
        case ModalType::ExportCustomPath:
            return "Enter export file path.";
        case ModalType::StudentDetails:
            return "Press E to edit, D to delete, or Esc to close.";
        case ModalType::None:
        default:
            return "Type command or press Tab for suggestions...";
    }
}

std::string TuiApp::exportDefaultPath() const {
    return (export_folder_ / "students.csv").string();
}

void TuiApp::openPalette() {
    if (modal_ != ModalType::None) {
        return;
    }
    palette_open_ = true;
    palette_requested_ = true;
    updatePalette();
}

void TuiApp::closePalette() {
    palette_open_ = false;
    palette_requested_ = false;
    palette_matches_.clear();
    palette_selected_ = 0;
    palette_offset_ = 0;
}

void TuiApp::updatePalette() {
    palette_matches_.clear();
    std::string query = lowercase(trim(input_text_));
    if (!query.empty() && query.front() == '/') {
        query.erase(query.begin());
    }

    for (int i = 0; i < static_cast<int>(command_infos_.size()); ++i) {
        const auto& info = command_infos_[static_cast<std::size_t>(i)];
        const auto name = lowercase(info.command.substr(1));
        const auto alias = lowercase(info.alias);
        const auto description = lowercase(info.description);
        if (query.empty() || name.find(query) != std::string::npos || alias.find(query) != std::string::npos || description.find(query) != std::string::npos) {
            palette_matches_.push_back(i);
        }
    }

    if (palette_matches_.empty()) {
        palette_selected_ = 0;
        palette_offset_ = 0;
        return;
    }
    palette_selected_ = std::max(0, std::min(palette_selected_, static_cast<int>(palette_matches_.size()) - 1));
    if (palette_selected_ < palette_offset_) {
        palette_offset_ = palette_selected_;
    }
    if (palette_selected_ >= palette_offset_ + palette_page_size_) {
        palette_offset_ = palette_selected_ - palette_page_size_ + 1;
    }
}

void TuiApp::movePalette(int delta) {
    if (palette_matches_.empty()) {
        return;
    }
    palette_selected_ = std::max(0, std::min(palette_selected_ + delta, static_cast<int>(palette_matches_.size()) - 1));
    if (palette_selected_ < palette_offset_) {
        palette_offset_ = palette_selected_;
    }
    if (palette_selected_ >= palette_offset_ + palette_page_size_) {
        palette_offset_ = palette_selected_ - palette_page_size_ + 1;
    }
}

void TuiApp::fillPaletteSelection() {
    if (palette_matches_.empty()) {
        return;
    }
    const auto& info = command_infos_[static_cast<std::size_t>(palette_matches_[static_cast<std::size_t>(palette_selected_)])];
    input_text_ = info.command;
    if (info.command == "/edit" || info.command == "/delete" || info.command == "/search" || info.command == "/filter" || info.command == "/sort") {
        input_text_ += " ";
    }
    closePalette();
}

void TuiApp::runPaletteSelection() {
    if (palette_matches_.empty()) {
        return;
    }
    const auto& info = command_infos_[static_cast<std::size_t>(palette_matches_[static_cast<std::size_t>(palette_selected_)])];
    input_text_ = info.command;
    if (info.command == "/edit" || info.command == "/delete" || info.command == "/search" || info.command == "/filter" || info.command == "/sort") {
        input_text_ += " ";
        closePalette();
        return;
    }
    closePalette();
    submitInput();
}

Element TuiApp::renderLayout() {
    Element body = hbox({
        renderMainPanel() | flex,
        separator() | color(theme_.border()),
        renderSidebar() | size(WIDTH, EQUAL, 26),
    }) | flex;

    Element status = text(status_message_);
    if (status_type_ == StatusType::Success) {
        status = status | color(theme_.success()) | bold;
    } else if (status_type_ == StatusType::Warning) {
        status = status | color(theme_.warning()) | bold;
    } else if (status_type_ == StatusType::Error) {
        status = status | color(theme_.error()) | bold;
    } else {
        status = status | color(theme_.muted());
    }

    Element footer = vbox({
        hbox({
            text("> ") | bold | color(theme_.accent()),
            input_->Render() | flex,
        }),
        separator() | color(theme_.border()),
        status,
        text(promptHint()) | color(theme_.muted()) | dim,
    }) | border | color(theme_.border());

    Element layout = vbox({
        body,
        separator() | color(theme_.border()),
        footer,
    }) | color(theme_.text());

    if (palette_open_) {
        layout = dbox({
            layout,
            vbox({
                filler(),
                hbox({filler(), renderPalette(), filler()}),
                filler(),
            }),
        });
    }

    if (modal_ != ModalType::None) {
        layout = dbox({
            layout,
            vbox({
                filler(),
                hbox({filler(), renderModal(), filler()}),
                filler(),
            }),
        });
    }

    return layout;
}

Element TuiApp::renderMainPanel() const {
    Element content;
    switch (screen_) {
        case Screen::Dashboard:
            content = vbox({renderDashboard(), separator() | color(theme_.border()), renderOutputHistory()});
            break;
        case Screen::Students:
            content = vbox({renderStudents(), separator() | color(theme_.border()), renderOutputHistory()});
            break;
        case Screen::Ai:
            content = renderAi();
            break;
        case Screen::Help:
            content = vbox({renderHelp(), separator() | color(theme_.border()), renderOutputHistory()});
            break;
        case Screen::About:
            content = vbox({renderSimplePage("About", {
                "StudentTUI is a C++ terminal dashboard for student management.",
                "It supports command suggestions, keyboard navigation, modal forms, and CSV export.",
            }), separator() | color(theme_.border()), renderOutputHistory()});
            break;
        case Screen::Settings:
            content = vbox({renderSimplePage("Settings", {
                "Theme: " + theme_.name(),
                "Database: " + database_.status(),
                "Export folder: " + export_folder_.string(),
                "Mode: CLI bridge",
                "AI enabled: " + std::string(ai_enabled_ ? "true" : "false"),
                "AI default model: " + ai_default_model_,
                "AI code model: " + ai_code_model_,
                "AI Ollama URL: " + ai_base_url_,
                "AI timeout seconds: " + std::to_string(ai_timeout_seconds_),
            }), separator() | color(theme_.border()), renderOutputHistory()});
            break;
        case Screen::Welcome:
        default:
            content = vbox({renderWelcome(), separator() | color(theme_.border()), renderOutputHistory()});
            break;
    }

    return vbox({
        text(" Student Management TUI ") | bold | color(theme_.accent()),
        separator() | color(theme_.border()),
        content | flex,
    }) | border | color(theme_.border());
}

Element TuiApp::renderSidebar() const {
    const auto stats = students_.stats();
    const std::string status = users_.isLoggedIn() ? "Logged in" : "Guest";
    const auto user = users_.currentUser();
    const int passed = stats.total - stats.failed_count;

    auto section = [&](const std::string& title, const std::vector<std::pair<std::string, std::string>>& rows) {
        return vbox({
            text(" " + title + " ") | bold | color(theme_.accent()),
            renderStatusRows(rows),
        }) | border | color(theme_.border());
    };

    return vbox({
        section("Account", {
            {"Status", status},
            {"User", user.username},
            {"Role", roleToDisplayName(user.role)},
            {"Updated", currentTime()},
        }),
        section("Usage", {
            {"Students", std::to_string(stats.total)},
            {"Passed", std::to_string(passed)},
            {"Failed", std::to_string(stats.failed_count)},
            {"Grade A", std::to_string(stats.grade_a_count)},
        }),
        section("Tasks", {
            {"State", task_state_},
            {"Next", next_action_},
        }),
        section("System", {
            {"Mode", "CLI bridge"},
            {"DB", database_.status()},
            {"Theme", theme_.name()},
            {"Risk", "confirm"},
        }),
        section("AI", {
            {"Status", ai_online_ ? "Online" : "Offline"},
            {"Model", ollama_.getModel()},
            {"Mode", "Local Ollama"},
            {"Server", "localhost:11434"},
        }),
        section("Shortcuts", {
            {"F1", "Help"},
            {"F2", "Dashboard"},
            {"F3", "Students"},
            {"A", "Add"},
            {"X", "Export"},
        }),
    });
}

Element TuiApp::renderStatusRows(const std::vector<std::pair<std::string, std::string>>& rows) const {
    std::vector<Element> elements;
    for (const auto& [label, value] : rows) {
        elements.push_back(hbox({
            text(fit(label, 8)) | color(theme_.muted()),
            text(fit(value, 14)) | color(theme_.text()),
        }));
    }
    return vbox(elements);
}

Element TuiApp::renderFooter() const {
    return text("");
}

Element TuiApp::renderPalette() const {
    std::vector<Element> rows;
    rows.push_back(text(" Command Menu ") | bold | color(theme_.accent()));
    rows.push_back(separator() | color(theme_.border()));
    rows.push_back(hbox({
        text(fit("Command", 14)) | bold,
        text(fit("Type", 11)) | bold,
        text("Description") | bold,
    }));
    rows.push_back(separator() | color(theme_.border()));

    const int end = std::min(static_cast<int>(palette_matches_.size()), palette_offset_ + palette_page_size_);
    for (int i = palette_offset_; i < end; ++i) {
        const auto& info = command_infos_[static_cast<std::size_t>(palette_matches_[static_cast<std::size_t>(i)])];
        Element row = hbox({
            text(fit(info.command, 14)),
            text(fit(info.category, 11)) | color(theme_.muted()),
            text(info.description),
        });
        if (i == palette_selected_) {
            row = row | inverted | color(theme_.accent());
        }
        rows.push_back(row);
    }

    rows.push_back(separator() | color(theme_.border()));
    rows.push_back(text("Up/Down Move | Enter Run | Tab Fill | Esc Close") | color(theme_.muted()));
    return vbox(std::move(rows)) | border | color(theme_.border()) | size(WIDTH, EQUAL, 68);
}

Element TuiApp::renderModal() const {
    std::vector<Element> body;
    std::string title;

    switch (modal_) {
        case ModalType::Login:
            title = "Login";
            body = {
                text("Username: " + login_username_),
                text("Password: " + std::string(login_password_.size(), '*')),
                text(""),
                text("[ Enter Submit ] [ Esc Cancel ]") | color(theme_.muted()),
            };
            if (modal_step_ == 0) {
                body[0] = body[0] | inverted | color(theme_.accent());
            } else {
                body[1] = body[1] | inverted | color(theme_.accent());
            }
            break;
        case ModalType::LogoutConfirm:
            title = "Logout";
            body = {
                text("Are you sure you want to logout?"),
                text(""),
                text("[Y] Yes    [N] No") | color(theme_.muted()),
            };
            break;
        case ModalType::StudentDetails: {
            title = "Student Details";
            if (!current_view_.empty()) {
                const auto& student = current_view_[static_cast<std::size_t>(current_page_ * page_size_ + selected_index_)];
                body = {
                    text("ID:       " + student.id),
                    text("Name:     " + student.name),
                    text("Gender:   " + student.gender),
                    text("Average:  " + fixedOne(student.average)),
                    text("Grade:    " + student.grade),
                    text("Status:   " + statusText(student.average)),
                    text(""),
                    text("[E] Edit   [D] Delete   [Esc] Back") | color(theme_.muted()),
                };
            }
            break;
        }
        case ModalType::AddStudent:
            title = "Add Student";
            body = {
                text("Student ID: " + draft_.id),
                text("Name:       " + draft_.name),
                text("Gender:     " + draft_.gender),
                text("Average:    " + (draft_.average > 0.0 ? fixedOne(draft_.average) : "")),
                text(""),
                text("[Enter] Save   [Esc] Cancel") | color(theme_.muted()),
            };
            body[static_cast<std::size_t>(std::min(modal_step_, 3))] = body[static_cast<std::size_t>(std::min(modal_step_, 3))] | inverted | color(theme_.accent());
            break;
        case ModalType::EditStudent:
            title = "Edit Student";
            body = {
                text("Student ID: " + draft_.id),
                text("Name:       " + draft_.name),
                text("Gender:     " + draft_.gender),
                text("Average:    " + fixedOne(draft_.average)),
                text(""),
                text("[Enter] Save Changes   [Esc] Cancel") | color(theme_.muted()),
            };
            body[static_cast<std::size_t>(std::min(modal_step_ + 1, 3))] = body[static_cast<std::size_t>(std::min(modal_step_ + 1, 3))] | inverted | color(theme_.accent());
            break;
        case ModalType::EditStudentId:
            title = "Edit Student";
            body = {
                text("Enter Student ID to edit:"),
                text(""),
                text("[Enter] Continue   [Esc] Cancel") | color(theme_.muted()),
            };
            break;
        case ModalType::DeleteConfirm: {
            title = "Delete Student";
            const Student* student = students_.findById(target_student_id_);
            const std::string name = student ? student->name : "";
            body = {
                text("Delete student " + target_student_id_ + " - " + name + "?"),
                text("This action cannot be undone."),
                text(""),
                text("[Y] Yes, delete   [N] Cancel") | color(theme_.muted()),
            };
            break;
        }
        case ModalType::ExportConfirm:
            title = "Export CSV";
            body = {
                text("Default path: " + exportDefaultPath()),
                text(""),
                text("Use default path?"),
                text("[Y] Yes   [N] Custom Path   [Esc] Cancel") | color(theme_.muted()),
            };
            break;
        case ModalType::ExportCustomPath:
            title = "Export CSV";
            body = {
                text("Enter export file path:"),
                text(""),
                text("> " + pending_export_path_),
                text(""),
                text("[Enter] Export   [Esc] Cancel") | color(theme_.muted()),
            };
            break;
        case ModalType::None:
        default:
            title = "Modal";
            break;
    }

    if (!modal_error_.empty()) {
        body.push_back(separator() | color(theme_.border()));
        body.push_back(text(modal_error_) | color(theme_.error()) | bold);
    }

    std::vector<Element> rows;
    rows.push_back(text(" " + title + " ") | bold | color(theme_.accent()));
    rows.push_back(separator() | color(theme_.border()));
    rows.insert(rows.end(), body.begin(), body.end());

    return vbox(std::move(rows)) | border | color(theme_.border()) | size(WIDTH, EQUAL, 42);
}

Element TuiApp::renderDashboard() const {
    const auto stats = students_.stats();
    const int passed = stats.total - stats.failed_count;
    return vbox({
        vbox({
            text(" Dashboard ") | bold | color(theme_.accent()),
            separator() | color(theme_.border()),
            text("Total Students     " + std::to_string(stats.total)),
            text("Passed             " + std::to_string(passed)),
            text("Failed             " + std::to_string(stats.failed_count)),
            text("Grade A            " + std::to_string(stats.grade_a_count)),
            text("Average Score      " + fixedOne(stats.class_average)),
            text("Last Export        " + last_export_path_),
        }) | border | color(theme_.border()),
        text(""),
        vbox({
            text(" Quick Actions ") | bold | color(theme_.accent()),
            separator() | color(theme_.border()),
            text("[students] View Table   [add] Add Student   [export] CSV"),
            text("[ai] Open Assistant   [/ai report] Class Report") | color(theme_.muted()),
        }) | border | color(theme_.border()),
        text(""),
        vbox({
            text(" Recent Activity ") | bold | color(theme_.accent()),
            separator() | color(theme_.border()),
            recent_activity_.empty() ? text("No recent activity.") : vbox([&] {
                std::vector<Element> items;
                for (const auto& item : recent_activity_) {
                    items.push_back(text("- " + item) | color(theme_.muted()));
                }
                return items;
            }()),
        }) | border | color(theme_.border()),
    });
}

Element TuiApp::renderStudents() const {
    std::vector<Element> rows;
    rows.push_back(text(" Students ") | bold | color(theme_.accent()));
    rows.push_back(separator() | color(theme_.border()));

    if (current_view_.empty()) {
        rows.push_back(text("No students found."));
    } else {
        const int total_pages = static_cast<int>((current_view_.size() + page_size_ - 1) / page_size_);
        const int start = current_page_ * page_size_;
        const int end = std::min(start + page_size_, static_cast<int>(current_view_.size()));
        rows.push_back(text("Page " + std::to_string(current_page_ + 1) + "/" + std::to_string(total_pages) +
                           " | Rows " + std::to_string(start + 1) + "-" + std::to_string(end) +
                           " of " + std::to_string(current_view_.size())));
        rows.push_back(separator() | color(theme_.border()));
        rows.push_back(text("ID    Name            Gender    Average  Grade  Status") | bold);
        rows.push_back(text("-------------------------------------------------------") | color(theme_.border()));

        for (int i = start; i < end; ++i) {
            const auto& student = current_view_[static_cast<std::size_t>(i)];
            Element row = text(
                std::string(i == start + selected_index_ ? "> " : "  ") +
                fit(student.id, 4) + " " +
                fit(student.name, 15) + " " +
                fit(student.gender, 9) + " " +
                fit(fixedOne(student.average), 8) + " " +
                fit(student.grade, 6) + " " +
                statusText(student.average)
            );
            if (i == start + selected_index_) {
                row = row | inverted | color(theme_.accent());
            }
            rows.push_back(row);
        }
    }

    rows.push_back(separator() | color(theme_.border()));
    rows.push_back(text("Up/Down Select | Left/Right Page | A Add | E Edit | D Delete | X Export | Esc Back") | color(theme_.muted()));
    return vbox(std::move(rows));
}

Element TuiApp::renderHelp() const {
    std::vector<Element> rows;
    rows.push_back(text(" Help ") | bold | color(theme_.accent()));
    rows.push_back(separator() | color(theme_.border()));
    for (const auto& info : command_infos_) {
        rows.push_back(hbox({
            text(fit(info.command, 14)),
            text(fit(info.category, 10)) | color(theme_.muted()),
            text(info.description),
        }));
    }
    rows.push_back(separator() | color(theme_.border()));
    rows.push_back(text("AI Commands") | bold | color(theme_.accent()));
    rows.push_back(text("/ai                         Open AI assistant"));
    rows.push_back(text("/ai status                  Check Ollama status"));
    rows.push_back(text("/ai model                   Show current model"));
    rows.push_back(text("/ai model qwen3:30b-a3b     Use Qwen model"));
    rows.push_back(text("/ai model codellama:latest  Use CodeLlama model"));
    rows.push_back(text("/ai ask <message>           Ask local AI"));
    rows.push_back(text("/ai report                  Generate class report"));
    rows.push_back(text("/ai student <id>            Analyze one student"));
    rows.push_back(text("/ai code <message>          Ask coding assistant"));
    rows.push_back(text("/ai clear                   Clear AI output"));
    return vbox(std::move(rows));
}

Element TuiApp::renderAi() const {
    std::vector<Element> rows;
    rows.push_back(text(" AI Assistant ") | bold | color(theme_.accent()));
    rows.push_back(separator() | color(theme_.border()));
    rows.push_back(text("Status: " + std::string(ai_online_ ? "Online" : "Offline")));
    rows.push_back(text("Model: " + ollama_.getModel()));
    rows.push_back(text("Code Model: " + ollama_.getCodeModel()));
    rows.push_back(text("Server: " + ai_base_url_));
    rows.push_back(separator() | color(theme_.border()));

    rows.push_back(text("History") | bold | color(theme_.accent()));
    rows.push_back(separator() | color(theme_.border()));
    if (output_history_.empty()) {
        rows.push_back(text("No AI history yet. Try /ai ask hello or /ai report.") | color(theme_.muted()));
    } else {
        for (const auto& line : output_history_) {
            rows.push_back(text(line));
        }
    }

    if (ai_request_in_flight_) {
        rows.push_back(separator() | color(theme_.border()));
        rows.push_back(text("Thinking... " + ai_pending_label_) | color(theme_.warning()) | bold);
    }

    rows.push_back(separator() | color(theme_.border()));
    rows.push_back(text("/ai ask <message> | /ai report | /ai student <id> | /ai code <message> | /ai clear") | color(theme_.muted()));
    return vbox(std::move(rows));
}

Element TuiApp::renderOutputHistory() const {
    std::vector<Element> rows;
    rows.push_back(text(" Output ") | bold | color(theme_.accent()));
    rows.push_back(separator() | color(theme_.border()));
    if (output_history_.empty()) {
        rows.push_back(text("No command output yet.") | color(theme_.muted()));
    } else {
        const std::size_t start = output_history_.size() > 12 ? output_history_.size() - 12 : 0;
        for (std::size_t i = start; i < output_history_.size(); ++i) {
            rows.push_back(text(output_history_[i]));
        }
    }
    return vbox(std::move(rows));
}

Element TuiApp::renderWelcome() const {
    return vbox({
        text("Welcome to Student Management TUI.") | bold | color(theme_.accent()),
        text("This dashboard supports login, command suggestions, student tables, and modal forms."),
        text("Type login or press Tab to open the command menu.") | color(theme_.muted()),
    });
}

Element TuiApp::renderSimplePage(const std::string& title, const std::vector<std::string>& lines) const {
    std::vector<Element> elements;
    elements.push_back(text(" " + title + " ") | bold | color(theme_.accent()));
    elements.push_back(separator() | color(theme_.border()));
    for (const auto& line : lines) {
        elements.push_back(text(line));
    }
    return vbox(std::move(elements));
}
