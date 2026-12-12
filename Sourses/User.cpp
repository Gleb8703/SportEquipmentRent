#include "User.h"
#include "Exceptions.h"

User::User(std::string username,
           std::string displayName,
           UserRole role,
           std::string saltHex,
           std::string passwordHashHex)
    : username(std::move(username)),
      displayName(std::move(displayName)),
      role(role),
      saltHex(std::move(saltHex)),
      passwordHashHex(std::move(passwordHashHex)) {
    if (this->username.empty()) {
        throw InvalidDataException("Логин пользователя не может быть пустым.");
    }
    if (this->displayName.empty()) {
        this->displayName = this->username;
    }
}

void User::setDisplayName(const std::string& name) {
    if (!name.empty()) {
        displayName = name;
    }
}

void User::setRole(UserRole newRole) {
    role = newRole;
}

void User::setCredentialsHash(const std::string& newSaltHex, const std::string& newHashHex) {
    if (newSaltHex.empty() || newHashHex.empty()) {
        throw InvalidDataException("Хэш пароля и соль не могут быть пустыми.");
    }
    saltHex = newSaltHex;
    passwordHashHex = newHashHex;
}

std::string User::getFormattedLabel() const {
    return displayName + " (" + userRoleDisplayName(role) + ")";
}