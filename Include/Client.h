#ifndef CLIENT_H
#define CLIENT_H

#include <string>

class Client {
private:
    std::string fullName;
    std::string phone;
    std::string email;

    static std::string trim(const std::string& value);

public:
    Client() = default;
    Client(const std::string& fullName,
           const std::string& phone,
           const std::string& email);

    const std::string& getFullName() const { return fullName; }
    const std::string& getPhone() const { return phone; }
    const std::string& getEmail() const { return email; }

    void setFullName(const std::string& value);
    void setPhone(const std::string& value);
    void setEmail(const std::string& value);

    void updateContacts(const std::string& newPhone, const std::string& newEmail);
    bool isEmpty() const;
    std::string getFormattedSummary() const;
};

#endif // CLIENT_H