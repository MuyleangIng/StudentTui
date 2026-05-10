#pragma once

#include <string>

enum class Role {
    None,
    Admin,
    Teacher,
    Student
};

struct User {
    std::string username = "guest";
    Role role = Role::None;
};

std::string roleToString(Role role);
std::string roleToDisplayName(Role role);

