#include "AuthService.h"
#include "Exceptions.h"
#include <QCryptographicHash>
#include <QRandomGenerator>
#include <QByteArray>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cstring>
#include <vector>

AuthService::AuthService(const std::string& filePath)
    : storagePath(filePath) {
    if (storagePath.empty()) {
        throw InvalidDataException("Путь к файлу пользователей не может быть пустым.");
    }
    loadFromFile();
}

std::string AuthService::generateSaltHex(int byteLength) {
    if (byteLength <= 0) {
        return {};
    }

    const std::size_t len = static_cast<std::size_t>(byteLength);
    const std::size_t wordCount = (len + sizeof(quint32) - 1) / sizeof(quint32);

    std::vector<quint32> words(wordCount);
    QRandomGenerator::system()->fillRange(words.data(), static_cast<qsizetype>(words.size()));

    QByteArray raw(static_cast<qsizetype>(len), Qt::Uninitialized);
    std::memcpy(raw.data(), words.data(), len);

    return raw.toHex().toStdString();
}

std::string AuthService::hashPasswordHex(const std::string& saltHex, const std::string& plainPassword) {
    QByteArray payload;
    payload.append(QByteArray::fromStdString(saltHex));
    payload.append(':');
    payload.append(QByteArray::fromStdString(plainPassword));
    QByteArray digest = QCryptographicHash::hash(payload, QCryptographicHash::Sha256);
    return digest.toHex().toStdString();
}

std::string AuthService::escape(const std::string& value) {
    std::string out;
    out.reserve(value.size());
    for (char ch : value) {
        if (ch == '\\')      out += "\\\\";
        else if (ch == '\t') out += "\\t";
        else if (ch == '\n') out += "\\n";
        else if (ch == '\r') out += "\\r";
        else                 out += ch;
    }
    return out;
}

std::string AuthService::unescape(const std::string& value) {
    std::string out;
    out.reserve(value.size());
    for (std::size_t i = 0; i < value.size(); ++i) {
        if (value[i] == '\\' && i + 1 < value.size()) {
            char next = value[i + 1];
            if (next == '\\')      { out += '\\'; ++i; }
            else if (next == 't') { out += '\t'; ++i; }
            else if (next == 'n') { out += '\n'; ++i; }
            else if (next == 'r') { out += '\r'; ++i; }
            else                  { out += value[i]; }
        } else {
            out += value[i];
        }
    }
    return out;
}

void AuthService::seedDefaultUsers() {
    users.clear();

    auto makeUser = [](const std::string& u, const std::string& name, UserRole r, const std::string& pass) {
        std::string salt = generateSaltHex(16);
        std::string hash = hashPasswordHex(salt, pass);
        return User(u, name, r, salt, hash);
    };

    users.push_back(makeUser("admin", "Администратор", UserRole::Admin, "admin"));
    users.push_back(makeUser("manager", "Менеджер смены", UserRole::Manager, "manager"));
    users.push_back(makeUser("employee", "Сотрудник проката", UserRole::Employee, "employee"));

    saveToFile();
}

void AuthService::loadFromFile() {
    std::ifstream in(storagePath, std::ios::in);
    if (!in.good()) {
        seedDefaultUsers();
        return;
    }

    std::vector<User> loaded;
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (line.empty() || line == "USERS_V1") continue;

        std::vector<std::string> cols;
        std::string token;
        std::istringstream iss(line);
        while (std::getline(iss, token, '\t')) {
            cols.push_back(unescape(token));
        }
        if (!line.empty() && line.back() == '\t') {
            cols.emplace_back();
        }

        if (cols.size() >= 6 && cols[0] == "USER") {
            loaded.emplace_back(
                cols[1],
                cols[2],
                userRoleFromKey(cols[3]),
                cols[4],
                cols[5]
            );
        }
    }

    if (loaded.empty()) {
        seedDefaultUsers();
        return;
    }

    users = std::move(loaded);
}

void AuthService::saveToFile() const {
    std::ofstream out(storagePath, std::ios::out | std::ios::trunc);
    if (!out.is_open()) {
        throw FileIOException("Не удалось сохранить файл пользователей: " + storagePath);
    }

    out << "USERS_V1\n";
    for (const auto& u : users) {
        out << "USER\t"
            << escape(u.getUsername()) << "\t"
            << escape(u.getDisplayName()) << "\t"
            << escape(userRoleToKey(u.getRole())) << "\t"
            << escape(u.getSaltHex()) << "\t"
            << escape(u.getPasswordHashHex()) << "\n";
    }

    if (!out.good()) {
        throw FileIOException("Ошибка записи в файл пользователей: " + storagePath);
    }
}

bool AuthService::login(const std::string& username, const std::string& password) {
    for (const auto& u : users) {
        if (u.getUsername() == username) {
            std::string candidateHash = hashPasswordHex(u.getSaltHex(), password);
            if (candidateHash == u.getPasswordHashHex()) {
                currentUser = u;
                return true;
            }
            return false;
        }
    }
    return false;
}

void AuthService::logout() {
    currentUser.reset();
}

bool AuthService::hasPermission(Permission perm) const {
    if (!currentUser) return false;
    return currentUser->hasPermission(perm);
}

void AuthService::upsertUser(const std::string& username,
                             const std::string& displayName,
                             UserRole role,
                             const std::string& plainPassword) {
    if (username.empty()) {
        throw InvalidDataException("Укажите логин пользователя.");
    }

    auto it = std::find_if(users.begin(), users.end(), [&username](const User& u) {
        return u.getUsername() == username;
    });

    if (it != users.end()) {
        if (!displayName.empty()) {
            it->setDisplayName(displayName);
        }
        it->setRole(role);
        if (!plainPassword.empty()) {
            std::string salt = generateSaltHex(16);
            it->setCredentialsHash(salt, hashPasswordHex(salt, plainPassword));
        }
    } else {
        if (plainPassword.empty()) {
            throw InvalidDataException("Для нового пользователя необходимо задать пароль.");
        }
        std::string salt = generateSaltHex(16);
        std::string hash = hashPasswordHex(salt, plainPassword);
        users.emplace_back(username, displayName.empty() ? username : displayName, role, salt, hash);
    }

    saveToFile();

    if (currentUser && currentUser->getUsername() == username) {
        auto updated = std::find_if(users.begin(), users.end(), [&username](const User& u) {
            return u.getUsername() == username;
        });
        if (updated != users.end()) {
            currentUser = *updated;
        }
    }
}