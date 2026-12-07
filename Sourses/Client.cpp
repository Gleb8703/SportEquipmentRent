#include "Client.h"
//#include "InvalidDataException.h"
#include "Exceptions.h"

#include <cctype>

std::string Client::trim(const std::string& value) {
    size_t start = 0;
    while (start < value.size() && std::isspace(static_cast<unsigned char>(value[start]))) {
        ++start;
    }
    size_t end = value.size();
    while (end > start && std::isspace(static_cast<unsigned char>(value[end - 1]))) {
        --end;
    }
    return value.substr(start, end - start);
}

Client::Client(const std::string& fullName,
               const std::string& phone,
               const std::string& email) {
    setFullName(fullName);
    setPhone(phone);
    setEmail(email);
}

void Client::setFullName(const std::string& value) {
    std::string cleaned = trim(value);
    if (cleaned.empty()) {
        throw InvalidDataException("ФИО клиента не может быть пустым.");
    }
    fullName = cleaned;
}

void Client::setPhone(const std::string& value) {
    phone = trim(value);
}

void Client::setEmail(const std::string& value) {
    email = trim(value);
}

void Client::updateContacts(const std::string& newPhone, const std::string& newEmail) {
    std::string cleanedPhone = trim(newPhone);
    std::string cleanedEmail = trim(newEmail);
    if (!cleanedPhone.empty()) {
        phone = cleanedPhone;
    }
    if (!cleanedEmail.empty()) {
        email = cleanedEmail;
    }
}

bool Client::isEmpty() const {
    return fullName.empty();
}

std::string Client::getFormattedSummary() const {
    std::string result = fullName;
    if (!phone.empty() || !email.empty()) {
        result += " (";
        result += phone.empty() ? "-" : phone;
        result += ", ";
        result += email.empty() ? "-" : email;
        result += ")";
    }
    return result;
}