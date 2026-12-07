#ifndef FILELOGWRITER_H
#define FILELOGWRITER_H

#include <string>

class FileLogWriter {
private:
    std::string logFilePath;

    static std::string currentDateTime();

public:
    explicit FileLogWriter(const std::string& path = "sportsEq_log.txt");

    const std::string& getLogFilePath() const { return logFilePath; }
    void append(const std::string& message) const;
};

#endif // FILELOGWRITER_H