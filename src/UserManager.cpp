#include "UserManager.hpp"

UserManager::UserManager() {
    accounts_.emplace("admin", Account{"123", Role::Admin});
    accounts_.emplace("teacher", Account{"123", Role::Teacher});
    accounts_.emplace("student", Account{"123", Role::Student});
}

bool UserManager::login(const std::string& username, const std::string& password, std::string& message) {
    const auto found = accounts_.find(username);
    if (found == accounts_.end() || found->second.password != password) {
        current_ = User{};
        message = "ERROR: Invalid username or password.";
        return false;
    }

    current_.username = username;
    current_.role = found->second.role;
    message = "SUCCESS: Logged in as " + username + ".";
    return true;
}

void UserManager::logout() {
    current_ = User{};
}

const User& UserManager::currentUser() const {
    return current_;
}

bool UserManager::isLoggedIn() const {
    return current_.role != Role::None;
}

bool UserManager::canManageStudents() const {
    return current_.role == Role::Admin;
}

bool UserManager::canImport() const {
    return current_.role == Role::Admin;
}

bool UserManager::canExport() const {
    return current_.role == Role::Admin || current_.role == Role::Teacher;
}

bool UserManager::canEmail() const {
    return current_.role == Role::Admin || current_.role == Role::Teacher;
}

bool UserManager::canViewStudents() const {
    return current_.role == Role::Admin || current_.role == Role::Teacher || current_.role == Role::Student;
}
