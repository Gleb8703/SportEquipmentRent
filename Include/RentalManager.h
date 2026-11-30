#ifndef RENTALMANAGER_H
#define RENTALMANAGER_H

#include <vector>
#include <map>
#include <memory>
#include <string>
#include <ctime>
#include "SportEquipment.h"
#include "TemplatesAndUtils.h"

struct ClientInfo {
    std::string name;
    std::string phone;
    std::string email;
};

struct RentalRecord {
    int equipmentId;
    std::string equipmentTitle; // Производитель + наименование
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

struct ReturnSummary {
    double rentalCost;
    double deposit;
    double depositRefund;   // Сколько вернуть клиенту (если >= 0)
    double extraPayment;    // Сколько доплатить сверх залога (если аренда дороже залога)
    int calculatedHours;
};

class RentalManager {
private:
    std::vector<std::shared_ptr<SportEquipment>> inventory;
    std::map<int, std::shared_ptr<SportEquipment>> idIndex;
    std::map<std::string, ClientInfo> clientsDirectory;
    std::map<std::string, std::vector<RentalRecord>> clientHistory;
    std::vector<RentalRecord> allTimelineRecords;
    mutable HistoryLogger<QString> operationLog;

    int nextId = 1;

    static std::string formatTimestamp(std::time_t ts);

public:
    RentalManager() = default;

    void addEquipment(std::shared_ptr<SportEquipment> item);
    void updateEquipment(int id, const std::string& manufacturer, const std::string& name,
                         double rate, double depositAmount, const std::string& specificStr);
    void removeEquipment(int id);
    std::shared_ptr<SportEquipment> findById(int id) const;

    int estimateElapsedHours(int id) const;
    void rentEquipment(int id, const std::string& clientName,
                       const std::string& clientPhone, const std::string& clientEmail,
                       int plannedHours);
    ReturnSummary returnEquipment(int id, int actualHours);

    void sortByPrice(bool ascending = true);
    void sortById();

    // Безопасная работа с файлами (атомарное сохранение и загрузка с откатом)
    void saveToFile(const std::string& filename) const;
    void loadFromFile(const std::string& filename);

    const std::vector<std::shared_ptr<SportEquipment>>& getAll() const { return inventory; }
    const HistoryLogger<QString>& getLogger() const { return operationLog; }
    const std::map<std::string, std::vector<RentalRecord>>& getClientHistoryMap() const { return clientHistory; }
    const std::vector<RentalRecord>& getTimelineRecords() const { return allTimelineRecords; }
    std::vector<RentalRecord> getClientHistory(const std::string& clientName) const;
    std::vector<std::string> getKnownClients() const;
    ClientInfo getClientInfo(const std::string& clientName) const;

    int getNextId() const { return nextId; }
    int getTotalCount() const { return static_cast<int>(inventory.size()); }
    int getRentedCount() const;
};

#endif // RENTALMANAGER_H