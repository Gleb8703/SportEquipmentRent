#ifndef OPERATIONLOGGER_H
#define OPERATIONLOGGER_H

#include <string>
#include <vector>
#include <utility>

class OperationLogger {
private:
    std::vector<std::pair<std::string, std::string>> entries;

    static std::string nowTimestamp();

public:
    OperationLogger() = default;

    void log(const std::string& message);
    const std::vector<std::pair<std::string, std::string>>& getEntries() const { return entries; }
    void clear();
};

#endif // OPERATIONLOGGER_H