#ifndef EXCEPTIONS_H
#define EXCEPTIONS_H

#include <exception>
#include <string>

class RentalException : public std::exception {
protected:
    std::string message;
public:
    explicit RentalException(const std::string& msg) : message(msg) {}
    const char* what() const noexcept override {
        return message.c_str();
    }
};

class InvalidDataException : public RentalException {
public:
    explicit InvalidDataException(const std::string& msg)
        : RentalException("Ошибка валидации данных: " + msg) {}
};

class RentalStateException : public RentalException {
public:
    explicit RentalStateException(const std::string& msg)
        : RentalException("Ошибка статуса проката: " + msg) {}
};

class FileIOException : public RentalException {
public:
    explicit FileIOException(const std::string& msg)
        : RentalException("Ошибка работы с файлом: " + msg) {}
};

#endif // EXCEPTIONS_H