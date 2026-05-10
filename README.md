# StudentTUI

StudentTUI is a modern C++20 terminal user interface for managing students in a dashboard-style CLI control panel. It uses FTXUI for the terminal UI, SQLite for persistent storage, CSV import/export, and `std::filesystem` for cross-platform file paths.

The app targets Windows Terminal, macOS Terminal, and Linux terminals without `windows.h`, `system("cls")`, `Sleep()`, or cursor-positioning APIs.

## Features

- FTXUI terminal dashboard with large output panel, right status sidebar, and bottom command input bar
- Welcome screen and command history
- Role-based login for Admin, Teacher, Student, and guest/None
- SQLite persistence at `data/students.db`
- Full student CRUD for Admin users
- Search by ID or name
- Sort by average score
- Filter by grade or gender
- 10-row table pagination with `/next` and `/prev`
- CSV export to `exports/students.csv`
- CSV import with summary counts for imported, skipped, duplicate, and invalid rows
- Delete confirmation with yes/no validation
- Email report page that generates a report and mailto link
- Local AI assistant through Ollama using libcurl and the local Ollama HTTP API
- Dark/light terminal theme command
- Clean terminal borders, colors, shortcut keys, and validation messages

## Screenshot

```text
┌───────────────────────────────────────────────────────────────┬──────────────────────┐
│ Output                                                        │ Account              │
│ Welcome to Student Management TUI                             │ Status   Logged in   │
│ Manage students, grades, reports, import/export.              │ User     admin       │
│                                                               │ Role     Admin       │
│ Use /help for commands.                                       │ Updated  10:20:30    │
└───────────────────────────────────────────────────────────────┴──────────────────────┘
> Type command or press Tab for suggestions...
```

## Commands

| Command | Description |
| --- | --- |
| `/help` | Show all commands |
| `/login` | Start login flow |
| `/logout` | Logout current user |
| `/dashboard` | Show dashboard summary |
| `/students` | Show student table |
| `/add` | Add student step by step |
| `/edit <id>` | Edit student by ID |
| `/delete <id>` | Ask confirmation before deleting |
| `/search <keyword>` | Search by ID or name |
| `/sort score-desc` | Sort by highest average |
| `/sort score-asc` | Sort by lowest average |
| `/filter grade A` | Filter by grade |
| `/filter gender Male` | Filter by gender |
| `/export` | Export current view to CSV |
| `/import [path]` | Import CSV file |
| `/email` | Generate report email content and mailto link |
| `/settings` | Show settings |
| `/about` | Show app info |
| `/clear` | Clear output panel |
| `/next` | Next student table page |
| `/prev` | Previous student table page |
| `/theme dark` | Use dark theme |
| `/theme light` | Use light theme |
| `/export-folder <path>` | Change export folder |
| `/ai` | Open AI assistant page |
| `/ai status` | Check Ollama server status |
| `/ai model` | Show current and configured AI models |
| `/ai model qwen3:30b-a3b` | Switch general AI model |
| `/ai model codellama:latest` | Switch general AI model |
| `/ai ask <message>` | Ask the local AI assistant |
| `/ai report` | Generate AI class performance report |
| `/ai student <id>` | Generate AI summary for one student |
| `/ai code <message>` | Ask CodeLlama for code help |
| `/ai clear` | Clear AI chat history |
| `/cancel` | Cancel active flow |
| `/exit` | Exit app |

## Keyboard Shortcuts

| Shortcut | Action |
| --- | --- |
| `F1` | Help |
| `F2` | Dashboard |
| `F3` | Student table |
| `PageDown` | Next page |
| `PageUp` | Previous page |
| `Esc` | Cancel active flow |
| `Ctrl+L` | Clear output |
| `Ctrl+C` | Exit |

## Default Accounts

| Username | Password | Role |
| --- | --- | --- |
| `admin` | `123` | Admin |
| `teacher` | `123` | Teacher |
| `student` | `123` | Student |

## Role Permissions

| Feature | Admin | Teacher | Student | None |
| --- | --- | --- | --- | --- |
| Login/logout | Yes | Yes | Yes | Yes |
| Dashboard | Yes | Yes | Yes | No |
| View/search/sort/filter students | Yes | Yes | Yes | No |
| Add/edit/delete students | Yes | No | No | No |
| Import CSV | Yes | No | No | No |
| Export CSV | Yes | Yes | No | No |
| Email report | Yes | Yes | No | No |
| Settings/theme | Yes | Yes | Yes | Yes |
| About/help/clear/exit | Yes | Yes | Yes | Yes |

## Build Instructions

### Dependencies

- CMake 3.20+
- C++20 compiler
- SQLite development library
- libcurl development library
- Git, because CMake FetchContent downloads FTXUI

### Windows

Install a C++ compiler and SQLite development package. With Visual Studio Developer PowerShell:

```powershell
cmake -S . -B build
cmake --build build --config Release
.\build\Release\StudentTUI.exe
```

If CMake cannot find SQLite, install SQLite through vcpkg or your package manager and pass the toolchain file, for example:

```powershell
cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE=C:\vcpkg\scripts\buildsystems\vcpkg.cmake
cmake --build build --config Release
```

### macOS

```bash
brew install cmake sqlite curl
cmake -S . -B build
cmake --build build
./build/StudentTUI
```

### Linux

Ubuntu/Debian:

```bash
sudo apt update
sudo apt install -y cmake g++ libsqlite3-dev libcurl4-openssl-dev
cmake -S . -B build
cmake --build build
./build/StudentTUI
```

## Local AI Assistant with Ollama

This app supports local AI through Ollama.

Required:

```bash
ollama serve
```

Check models:

```bash
ollama list
```

Supported default models:

- `qwen3:30b-a3b` for reports and general assistant
- `codellama:latest` for programming help

Example commands:

```text
/ai
/ai status
/ai model
/ai model qwen3:30b-a3b
/ai ask how many students are failing?
/ai report
/ai student S0001
/ai code how to fix SQLite error?
/ai clear
```

## Project Structure

```text
StudentTUI/
├── CMakeLists.txt
├── README.md
├── include/
│   ├── Student.hpp
│   ├── User.hpp
│   ├── UserManager.hpp
│   ├── StudentManager.hpp
│   ├── DatabaseManager.hpp
│   ├── CsvManager.hpp
│   ├── CommandParser.hpp
│   ├── OllamaManager.hpp
│   ├── TuiApp.hpp
│   └── Theme.hpp
├── src/
│   ├── main.cpp
│   ├── Student.cpp
│   ├── User.cpp
│   ├── UserManager.cpp
│   ├── StudentManager.cpp
│   ├── DatabaseManager.cpp
│   ├── CsvManager.cpp
│   ├── CommandParser.cpp
│   ├── OllamaManager.cpp
│   ├── TuiApp.cpp
│   └── Theme.cpp
├── data/
│   ├── .gitkeep
│   └── students.csv
├── exports/
│   └── .gitkeep
├── docs/
│   └── StudentTUI_Report.pptx
├── tools/
│   └── generate_report_pptx.py
└── resources/
    └── banner.txt
```

`data/students.db` is created automatically on first run.

## CSV Format

Import files should use:

```csv
ID,Name,Gender,Average
S001,Dara,Male,91
S002,Sophea,Female,84
```

The grade is calculated automatically from the average score.

## Future Improvements

- Qt GUI version
- Excel export
- PDF report
- SMTP email
- User account management
- Password hashing
- Attendance system
- Course management
