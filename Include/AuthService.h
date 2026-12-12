#ifndef AUTHSERVICE_H
#define AUTHSERVICE_H

#include <string>
#include <vector>
#include <optional>
#include "User.h"

class AuthService {
private:
    std::string storagePath;
    std::vector<User> users;
    std::optional<User> currentUser;

    static std::string generateSaltHex(int byteLength = 16);
    static std::string hashPasswordHex(const std::string& saltHex, const std::string& plainPassword);
    static std::string escape(const std::string& value);
    static std::string unescape(const std::string& value);

    void seedDefaultUsers();
    void loadFromFile();
    void saveToFile() const;

public:
    explicit AuthService(const std::string& filePath);

    bool login(const std::string& username, const std::string& password);
    void logout();

    bool isAuthenticated() const { return currentUser.has_value(); }
    const User* getCurrentUser() const { return currentUser ? &(*currentUser) : nullptr; }
    bool hasPermission(Permission perm) const;

    const std::vector<User>& getAllUsers() const { return users; }
    void upsertUser(const std::string& username,
                    const std::string& displayName,
                    UserRole role,
                    const std::string& plainPassword);
};

#endif // AUTHSERVICE_H