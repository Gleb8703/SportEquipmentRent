#ifndef USER_H
#define USER_H

#include <string>
#include "UserRole.h"

class User {
private:
    std::string username;
    std::string displayName;
    UserRole role = UserRole::Employee;
    std::string saltHex;
    std::string passwordHashHex;

public:
    User() = default;
    User(std::string username,
         std::string displayName,
         UserRole role,
         std::string saltHex,
         std::string passwordHashHex);

    const std::string& getUsername() const { return username; }
    const std::string& getDisplayName() const { return displayName; }
    UserRole getRole() const { return role; }
    const std::string& getSaltHex() const { return saltHex; }
    const std::string& getPasswordHashHex() const { return passwordHashHex; }

    void setDisplayName(const std::string& name);
    void setRole(UserRole newRole);
    void setCredentialsHash(const std::string& newSaltHex, const std::string& newHashHex);

    bool hasPermission(Permission perm) const { return roleHasPermission(role, perm); }
    std::string getFormattedLabel() const;
};

#endif // USER_H