#include "User.hpp"

std::string roleToString(Role role) {
    switch (role) {
        case Role::Admin:
            return "Admin";
        case Role::Teacher:
            return "Teacher";
        case Role::Student:
            return "Student";
        case Role::None:
        default:
            return "None";
    }
}

std::string roleToDisplayName(Role role) {
    return roleToString(role);
}

