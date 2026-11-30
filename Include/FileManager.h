#ifndef FILEMANAGER_H
#define FILEMANAGER_H

#include <string>
#include <vector>
#include <map>
#include <memory>
#include <ctime>
#include <QString>
#include "SportEquipment.h"

struct ClientInfo {
    std::string name;
    std::string phone;
    std::string email;
};

struct RentalRecord {
    int equipmentId;
    std::string equipmentTitle;
    std::string clientName;
    std::string clientPhone;
    std::string clientEmail;
    std::time_t startTimestamp = 0;
    std::time_t endTimestamp = 0;
    std::string startTimeStr;
    std::string endTimeStr;
    int hours;
    double deposit;
    double rentalCost;
    bool completed;
};

struct PersistedState {
    std::vector<std::shared_ptr<SportEquipment>> inventory;
    std::map<std::string, ClientInfo> clientsDirectory;
    std::map<std::string, std::vector<RentalRecord>> clientHistory;
    std::vector<RentalRecord> timelineRecords;
};

class RentalManager;

class FileManager {
private:
    std::string stateFilePath;
    std::string logFilePath;

    static std::string currentTimestampStr();
    static std::string sanitizeTab(const std::string& s);

public:
    explicit FileManager(const std::string& statePath = "sportsEq_state.txt",
                         const std::string& logPath = "sportsEq_log.txt");

    const std::string& getStateFilePath() const { return stateFilePath; }
    const std::string& getLogFilePath() const { return logFilePath; }

    bool stateFileExists() const;

    void saveState(const PersistedState& state) const;
    PersistedState loadState() const;

    void appendLog(const QString& message) const;

    std::string generateTextReport(const RentalManager& manager,
                                   const std::string& outputFilePath = "") const;
};

#endif // FILEMANAGER_H