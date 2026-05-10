from pathlib import Path

from pptx import Presentation
from pptx.dml.color import RGBColor
from pptx.enum.shapes import MSO_SHAPE
from pptx.enum.text import PP_ALIGN
from pptx.util import Inches, Pt


ROOT = Path(__file__).resolve().parents[1]
OUTPUT = ROOT / "docs" / "StudentTUI_Report.pptx"


BG = RGBColor(15, 23, 42)
PANEL = RGBColor(30, 41, 59)
ACCENT = RGBColor(56, 189, 248)
TEXT = RGBColor(226, 232, 240)
MUTED = RGBColor(148, 163, 184)
SUCCESS = RGBColor(74, 222, 128)
WARN = RGBColor(250, 204, 21)


def set_bg(slide):
    fill = slide.background.fill
    fill.solid()
    fill.fore_color.rgb = BG


def add_header(slide, title, subtitle=None):
    title_box = slide.shapes.add_textbox(Inches(0.55), Inches(0.35), Inches(12.2), Inches(0.6))
    p = title_box.text_frame.paragraphs[0]
    run = p.add_run()
    run.text = title
    run.font.size = Pt(26)
    run.font.bold = True
    run.font.color.rgb = ACCENT
    if subtitle:
        sub_box = slide.shapes.add_textbox(Inches(0.6), Inches(0.92), Inches(12.0), Inches(0.45))
        p = sub_box.text_frame.paragraphs[0]
        run = p.add_run()
        run.text = subtitle
        run.font.size = Pt(11)
        run.font.color.rgb = MUTED


def add_panel(slide, left, top, width, height, title=None):
    shape = slide.shapes.add_shape(MSO_SHAPE.ROUNDED_RECTANGLE, left, top, width, height)
    shape.fill.solid()
    shape.fill.fore_color.rgb = PANEL
    shape.line.color.rgb = ACCENT
    shape.line.width = Pt(1.2)
    if title:
        title_box = slide.shapes.add_textbox(left + Inches(0.18), top + Inches(0.08), width - Inches(0.3), Inches(0.3))
        p = title_box.text_frame.paragraphs[0]
        run = p.add_run()
        run.text = title
        run.font.size = Pt(14)
        run.font.bold = True
        run.font.color.rgb = ACCENT
    return shape


def add_bullets(slide, items, left=0.8, top=1.5, width=11.4, height=5.2, title=None, font_size=18):
    if title:
        add_panel(slide, Inches(left - 0.15), Inches(top - 0.2), Inches(width + 0.3), Inches(height + 0.35), title)
    box = slide.shapes.add_textbox(Inches(left), Inches(top), Inches(width), Inches(height))
    tf = box.text_frame
    tf.word_wrap = True
    first = True
    for item in items:
        p = tf.paragraphs[0] if first else tf.add_paragraph()
        first = False
        p.text = item
        p.level = 0
        p.font.size = Pt(font_size)
        p.font.color.rgb = TEXT
        p.space_after = Pt(6)
        p.bullet = True


def add_two_column(slide, left_title, left_items, right_title, right_items):
    add_panel(slide, Inches(0.45), Inches(1.35), Inches(5.8), Inches(5.6), left_title)
    add_panel(slide, Inches(6.45), Inches(1.35), Inches(5.9), Inches(5.6), right_title)
    add_bullets(slide, left_items, left=0.75, top=1.8, width=5.2, height=5.0, font_size=16)
    add_bullets(slide, right_items, left=6.75, top=1.8, width=5.2, height=5.0, font_size=16)


def add_code_block(slide, title, lines, left=0.7, top=1.5, width=11.7, height=5.4):
    add_panel(slide, Inches(left - 0.12), Inches(top - 0.15), Inches(width + 0.24), Inches(height + 0.3), title)
    box = slide.shapes.add_textbox(Inches(left), Inches(top), Inches(width), Inches(height))
    tf = box.text_frame
    tf.word_wrap = True
    tf.margin_left = Pt(10)
    tf.margin_right = Pt(10)
    first = True
    for line in lines:
        p = tf.paragraphs[0] if first else tf.add_paragraph()
        first = False
        p.text = line
        p.font.name = "Menlo"
        p.font.size = Pt(15)
        p.font.color.rgb = TEXT
        p.space_after = Pt(2)


def add_title_slide(prs):
    slide = prs.slides.add_slide(prs.slide_layouts[6])
    set_bg(slide)
    title_box = slide.shapes.add_textbox(Inches(0.7), Inches(1.0), Inches(11.5), Inches(1.2))
    p = title_box.text_frame.paragraphs[0]
    p.alignment = PP_ALIGN.LEFT
    run = p.add_run()
    run.text = "StudentTUI"
    run.font.size = Pt(30)
    run.font.bold = True
    run.font.color.rgb = ACCENT

    sub = slide.shapes.add_textbox(Inches(0.72), Inches(2.0), Inches(10.8), Inches(0.8))
    p = sub.text_frame.paragraphs[0]
    run = p.add_run()
    run.text = "Architecture report, code walkthrough, end-to-end flow, and run guide"
    run.font.size = Pt(18)
    run.font.color.rgb = TEXT

    add_panel(slide, Inches(0.7), Inches(3.0), Inches(11.0), Inches(2.7), "Presentation scope")
    add_bullets(
        slide,
        [
            "What the project does: modern FTXUI-based Student Management terminal dashboard",
            "How the code is organized: models, services, parser, persistence, UI state machine",
            "How requests move end-to-end: command input -> app state -> CRUD -> SQLite -> redraw",
            "How to build and run the app on macOS, Linux, and Windows",
        ],
        left=1.0,
        top=3.45,
        width=10.4,
        height=2.0,
        font_size=18,
    )
    return slide


def build_deck():
    prs = Presentation()
    prs.slide_width = Inches(13.333)
    prs.slide_height = Inches(7.5)

    add_title_slide(prs)

    slide = prs.slides.add_slide(prs.slide_layouts[6])
    set_bg(slide)
    add_header(slide, "1. Project Overview", "High-level goals and main runtime stack")
    add_two_column(
        slide,
        "Goal",
        [
            "Replace a plain console workflow with a dashboard-like interactive terminal UI.",
            "Support login, dashboard, student table, CRUD modals, command palette, and CSV export.",
            "Keep the app cross-platform with C++20, CMake, FTXUI, SQLite, and std::filesystem.",
        ],
        "Stack",
        [
            "UI: FTXUI components and DOM rendering",
            "Persistence: SQLite through sqlite3",
            "Data exchange: CSV import/export",
            "Core language: C++20",
            "Build system: CMake with FetchContent for FTXUI",
        ],
    )

    slide = prs.slides.add_slide(prs.slide_layouts[6])
    set_bg(slide)
    add_header(slide, "2. Project Structure", "Folder layout and responsibility split")
    add_two_column(
        slide,
        "Top-level folders",
        [
            "include/: public class and type declarations",
            "src/: implementation of models, services, parser, renderer, and app state",
            "data/: SQLite database and CSV sample dataset",
            "exports/: generated CSV reports",
            "tools/: helper scripts such as this PPTX generator",
        ],
        "Key build files",
        [
            "CMakeLists.txt: target definition, C++20 settings, FTXUI fetch, SQLite link",
            "README.md: overview, commands, accounts, build instructions",
            "resources/banner.txt: simple app branding asset",
        ],
    )

    slide = prs.slides.add_slide(prs.slide_layouts[6])
    set_bg(slide)
    add_header(slide, "3. Header Files", "What each main interface file is responsible for")
    add_bullets(
        slide,
        [
            "Student.hpp: student model with ID, name, gender, average, grade, and grade helper methods.",
            "User.hpp and UserManager.hpp: user role model plus default test accounts and permission checks.",
            "DatabaseManager.hpp: SQLite open/load/insert/update/delete interface.",
            "StudentManager.hpp: business logic, validation, search, sort, filter, and summary stats.",
            "CsvManager.hpp: CSV export and import summary contract.",
            "CommandParser.hpp: command metadata, parsing, alias handling, and fuzzy suggestions.",
            "Theme.hpp: dark/light terminal color palette helpers.",
            "TuiApp.hpp: app state machine, screens, modals, selection state, palette state, and rendering entry points.",
        ],
        left=0.75,
        top=1.45,
        width=11.7,
        height=5.6,
        title="Interface layer",
        font_size=16,
    )

    slide = prs.slides.add_slide(prs.slide_layouts[6])
    set_bg(slide)
    add_header(slide, "4. Source Files", "What each implementation file actually does")
    add_bullets(
        slide,
        [
            "Student.cpp: normalizes gender values and calculates grades from averages.",
            "User.cpp and UserManager.cpp: maps roles to display names and validates admin/teacher/student login.",
            "DatabaseManager.cpp: creates the students table and runs prepared SQLite statements safely.",
            "StudentManager.cpp: enforces validation, syncs vector state, and computes dashboard metrics.",
            "CsvManager.cpp: writes deduplicated CSV output and imports CSV rows with summary reporting.",
            "CommandParser.cpp: normalizes commands with and without '/', tokenizes arguments, and suggests closest commands.",
            "Theme.cpp: centralizes terminal colors for text, borders, success, warning, and error states.",
            "TuiApp.cpp: orchestrates the full interactive loop, keyboard handling, modal workflows, and screen redraw.",
            "main.cpp: boots the application and catches top-level exceptions.",
        ],
        left=0.75,
        top=1.45,
        width=11.7,
        height=5.6,
        title="Implementation layer",
        font_size=16,
    )

    slide = prs.slides.add_slide(prs.slide_layouts[6])
    set_bg(slide)
    add_header(slide, "5. Command System", "How commands are normalized, parsed, and suggested")
    add_code_block(
        slide,
        "Command flow",
        [
            "Raw input",
            "  -> trim()",
            "  -> lowercase()",
            "  -> normalizeCommand()  // adds leading '/' when missing",
            "  -> tokenize()          // keeps quoted args together",
            "  -> commandMap lookup",
            "  -> fuzzy suggestCommand() on misses",
            "",
            "Examples:",
            "  students   -> /students",
            "  /students  -> /students",
            "  Login      -> /login",
            "  cancel     -> /cancel",
        ],
    )

    slide = prs.slides.add_slide(prs.slide_layouts[6])
    set_bg(slide)
    add_header(slide, "6. Data and Persistence Flow", "How student data moves between UI, service layer, and SQLite")
    add_bullets(
        slide,
        [
            "TuiApp collects user input and modal field values.",
            "StudentManager validates ID, name, gender, and score ranges before any write.",
            "DatabaseManager persists each accepted add/edit/delete operation immediately to data/students.db.",
            "StudentManager mirrors successful database writes back into the in-memory vector<Student> cache.",
            "Dashboard, sidebar metrics, and students table all read from that in-memory view.",
            "CsvManager exports current data to exports/students.csv and can also import rows back in.",
        ],
        left=0.8,
        top=1.5,
        width=11.5,
        height=5.5,
        title="Service pipeline",
        font_size=18,
    )

    slide = prs.slides.add_slide(prs.slide_layouts[6])
    set_bg(slide)
    add_header(slide, "7. UI State Machine", "Why the app now feels like an interactive dashboard instead of a log")
    add_two_column(
        slide,
        "Screen states",
        [
            "Welcome",
            "Dashboard",
            "Students",
            "Help",
            "About",
            "Settings",
        ],
        "Modal overlays",
        [
            "Login",
            "LogoutConfirm",
            "StudentDetails",
            "AddStudent",
            "EditStudent / EditStudentId",
            "DeleteConfirm",
            "ExportConfirm / ExportCustomPath",
        ],
    )

    slide = prs.slides.add_slide(prs.slide_layouts[6])
    set_bg(slide)
    add_header(slide, "8. End-to-End User Flow", "From app launch to a saved student record")
    add_bullets(
        slide,
        [
            "1. main.cpp creates TuiApp and starts run().",
            "2. TuiApp initializes SQLite, loads students, opens the login modal, and starts the FTXUI render loop.",
            "3. The user logs in with admin / 123. UserManager validates credentials and role.",
            "4. Dashboard view renders summary metrics and recent activity.",
            "5. The user opens Students, navigates rows with arrows, and launches Add or Edit modals.",
            "6. Modal input is validated step by step; invalid data stays inside the modal with inline error text.",
            "7. StudentManager writes accepted changes to SQLite, refreshes the vector cache, and reselects the student row.",
            "8. The screen redraws with updated table data, sidebar metrics, and a single latest status message.",
        ],
        left=0.75,
        top=1.5,
        width=11.7,
        height=5.5,
        title="Runtime sequence",
        font_size=16,
    )

    slide = prs.slides.add_slide(prs.slide_layouts[6])
    set_bg(slide)
    add_header(slide, "9. Feature Walkthrough", "What each major workflow does")
    add_two_column(
        slide,
        "Student workflows",
        [
            "Students table with pagination and selected-row highlight",
            "Add modal with step-based validation",
            "Edit modal with read-only ID and recalculated grade",
            "Delete confirmation before removal",
            "Student details modal from the selected row",
        ],
        "Command and export workflows",
        [
            "Palette opens automatically on '/' and also on Tab",
            "Commands work with or without slash",
            "Unknown commands suggest the nearest valid command",
            "Export confirms default path or asks for a custom path",
            "Export path creation and overwrite confirmation are handled before writing CSV",
        ],
    )

    slide = prs.slides.add_slide(prs.slide_layouts[6])
    set_bg(slide)
    add_header(slide, "10. Build and Run", "Exact steps for local development and demo")
    add_code_block(
        slide,
        "Commands",
        [
            "macOS / Linux",
            "  cd StudentTUI",
            "  cmake -S . -B build",
            "  cmake --build build",
            "  ./build/StudentTUI",
            "",
            "Windows",
            "  cd StudentTUI",
            "  cmake -S . -B build",
            "  cmake --build build --config Release",
            "  .\\build\\Release\\StudentTUI.exe",
            "",
            "First login",
            "  Username: admin",
            "  Password: 123",
        ],
    )

    slide = prs.slides.add_slide(prs.slide_layouts[6])
    set_bg(slide)
    add_header(slide, "11. Current Gaps and Next Improvements", "What is solid now and what should come next")
    add_bullets(
        slide,
        [
            "Implemented well: dashboard rendering, modal CRUD, command normalization, command palette, SQLite persistence, CSV export, and seeded data.",
            "Partially carried over into the new UI: import and email are still placeholders in the screen-driven flow.",
            "Good next steps: wire import and email into dedicated modals, add tests for parser and validation, and split TuiApp.cpp into smaller renderer/state modules.",
            "Future extension: convert repeated render sections into separate classes such as AppState, ModalRenderer, and StudentsTableRenderer.",
        ],
        left=0.8,
        top=1.5,
        width=11.5,
        height=5.5,
        title="Engineering summary",
        font_size=18,
    )

    slide = prs.slides.add_slide(prs.slide_layouts[6])
    set_bg(slide)
    add_header(slide, "12. Conclusion", "What this codebase delivers end to end")
    add_panel(slide, Inches(0.8), Inches(1.7), Inches(11.5), Inches(4.6), "Key outcome")
    add_bullets(
        slide,
        [
            "StudentTUI is now an interactive terminal application, not just a text command stream.",
            "The codebase is organized around clear layers: model, service, parser, persistence, and stateful UI rendering.",
            "The core path from command -> validation -> persistence -> redraw is already in place and demonstrable.",
            "The generated report can be reused when presenting the project, explaining the code, or onboarding another developer.",
        ],
        left=1.05,
        top=2.2,
        width=10.9,
        height=3.5,
        font_size=19,
    )

    OUTPUT.parent.mkdir(parents=True, exist_ok=True)
    prs.save(OUTPUT)
    print(OUTPUT)


if __name__ == "__main__":
    build_deck()
