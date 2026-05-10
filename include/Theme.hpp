#pragma once

#include <ftxui/screen/color.hpp>

#include <string>

enum class ThemeMode {
    Light,
    Dark
};

class Theme {
public:
    void setMode(ThemeMode mode);
    void toggle();
    ThemeMode mode() const;
    std::string name() const;

    ftxui::Color text() const;
    ftxui::Color muted() const;
    ftxui::Color border() const;
    ftxui::Color accent() const;
    ftxui::Color success() const;
    ftxui::Color warning() const;
    ftxui::Color error() const;
    ftxui::Color panel() const;
    ftxui::Color background() const;

private:
    ThemeMode mode_ = ThemeMode::Dark;
};

