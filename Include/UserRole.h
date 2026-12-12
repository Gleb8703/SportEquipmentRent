#ifndef USERROLE_H
#define USERROLE_H

#include <string>

enum class UserRole {
    Admin,
    Manager,
    Employee
};

enum class Permission {
    ViewCatalog,
    ViewRental,
    ViewCalendar,
    RentAndReturn,
    EditEquipment,
    RemoveEquipment,
    ViewFinance,
    ExportReport,
    ManageUsers
};

inline std::string userRoleToKey(UserRole role) {
    switch (role) {
    case UserRole::Admin:    return "ADMIN";
    case UserRole::Manager:  return "MANAGER";
    case UserRole::Employee:
    default:                 return "EMPLOYEE";
    }
}

inline UserRole userRoleFromKey(const std::string& key) {
    if (key == "ADMIN")   return UserRole::Admin;
    if (key == "MANAGER") return UserRole::Manager;
    return UserRole::Employee;
}

inline std::string userRoleDisplayName(UserRole role) {
    switch (role) {
    case UserRole::Admin:    return "Администратор";
    case UserRole::Manager:  return "Менеджер";
    case UserRole::Employee:
    default:                 return "Сотрудник";
    }
}

inline bool roleHasPermission(UserRole role, Permission perm) {
    switch (role) {
    case UserRole::Admin:
        return true;

    case UserRole::Manager:
        switch (perm) {
        case Permission::ViewCatalog:
        case Permission::RentAndReturn:
        case Permission::EditEquipment:
        case Permission::ViewFinance:
            return true;
        case Permission::RemoveEquipment:
        case Permission::ExportReport:
        case Permission::ManageUsers:
        default:
            return false;
        }

    case UserRole::Employee:
    default:
        switch (perm) {
        case Permission::ViewCatalog:
        case Permission::ViewRental:
        case Permission::ViewCalendar:
        case Permission::RentAndReturn:
            return true;
        case Permission::EditEquipment:
        case Permission::RemoveEquipment:
        case Permission::ViewFinance:
        case Permission::ExportReport:
        case Permission::ManageUsers:
        default:
            return false;
        }
    }
}

#endif // USERROLE_H