#include "FileLogWriter.h"
#include <fstream>
#include <ctime>

std::string FileLogWriter::currentDateTime() {
    std::time_t now = std::time(nullptr);
    std::tm tmBuf{};
#if defined(_WIN32) || defined(_WIN64)
    localtime_s(&tmBuf, &now);
#else
    localtime_r(&now, &tmBuf);
#endif
    char buf[32];
    std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &tmBuf);
    return std::string(buf);
}

FileLogWriter::FileLogWriter(const std::string& path)
    : logFilePath(path) {}

void FileLogWriter::append(const std::string& message) const {
    if (logFilePath.empty()) return;
    std::ofstream out(logFilePath, std::ios::out | std::ios::app);
    if (!out.is_open()) return;
    out << "[" << currentDateTime() << "] " << message << "\n";
}