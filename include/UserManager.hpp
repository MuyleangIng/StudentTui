#pragma once

#include "User.hpp"

#include <string>
#include <unordered_map>

class UserManager {
public:
    UserManager();

    bool login(const std::string& username, const std::string& password, std::string& message);
    void logout();

    const User& currentUser() const;
    bool isLoggedIn() const;

    bool canManageStudents() const;
    bool canImport() const;
    bool canExport() const;
    bool canEmail() const;
    bool canViewStudents() const;

private:
    struct Account {
        std::string password;
        Role role = Role::None;
    };

    std::unordered_map<std::string, Account> accounts_;
    User current_;
};

