#include "OperationLogger.h"
#include <ctime>

std::string OperationLogger::nowTimestamp() {
    std::time_t now = std::time(nullptr);
    std::tm tmBuf{};
#if defined(_WIN32) || defined(_WIN64)
    localtime_s(&tmBuf, &now);
#else
    localtime_r(&now, &tmBuf);
#endif
    char buf[32];
    std::strftime(buf, sizeof(buf), "%H:%M:%S", &tmBuf);
    return std::string(buf);
}

void OperationLogger::log(const std::string& message) {
    entries.emplace_back(nowTimestamp(), message);
}

void OperationLogger::clear() {
    entries.clear();
}