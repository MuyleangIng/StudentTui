#include "Theme.hpp"

using ftxui::Color;

void Theme::setMode(ThemeMode mode) {
    mode_ = mode;
}

void Theme::toggle() {
    mode_ = mode_ == ThemeMode::Dark ? ThemeMode::Light : ThemeMode::Dark;
}

ThemeMode Theme::mode() const {
    return mode_;
}

std::string Theme::name() const {
    return mode_ == ThemeMode::Dark ? "Dark" : "Light";
}

Color Theme::text() const {
    return mode_ == ThemeMode::Dark ? Color::RGB(226, 232, 240) : Color::RGB(15, 23, 42);
}

Color Theme::muted() const {
    return mode_ == ThemeMode::Dark ? Color::RGB(148, 163, 184) : Color::RGB(71, 85, 105);
}

Color Theme::border() const {
    return mode_ == ThemeMode::Dark ? Color::RGB(71, 85, 105) : Color::RGB(148, 163, 184);
}

Color Theme::accent() const {
    return mode_ == ThemeMode::Dark ? Color::RGB(56, 189, 248) : Color::RGB(2, 132, 199);
}

Color Theme::success() const {
    return mode_ == ThemeMode::Dark ? Color::RGB(74, 222, 128) : Color::RGB(22, 163, 74);
}

Color Theme::warning() const {
    return mode_ == ThemeMode::Dark ? Color::RGB(250, 204, 21) : Color::RGB(202, 138, 4);
}

Color Theme::error() const {
    return mode_ == ThemeMode::Dark ? Color::RGB(248, 113, 113) : Color::RGB(220, 38, 38);
}

Color Theme::panel() const {
    return mode_ == ThemeMode::Dark ? Color::RGB(15, 23, 42) : Color::RGB(248, 250, 252);
}

Color Theme::background() const {
    return mode_ == ThemeMode::Dark ? Color::RGB(2, 6, 23) : Color::RGB(255, 255, 255);
}

