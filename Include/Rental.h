#ifndef RENTAL_H
#define RENTAL_H

#include <string>
#include <ctime>
#include "Client.h"
#include "Tariff.h"
#include "ReturnCalculation.h"

class Rental {
private:
    int equipmentId;
    std::string equipmentTitle;
    Client client;
    Tariff tariff;
    std::time_t startTimestamp;
    std::time_t endTimestamp;
    int hours;
    //double totalCost;
    bool completed;

    static std::string formatDateTime(std::time_t ts);

public:
double totalCost;
    Rental(int equipmentId,
           const std::string& equipmentTitle,
           const Client& client,
           const Tariff& tariff,
           std::time_t startTimestamp,
           int plannedHours);

    Rental(int equipmentId,
           const std::string& equipmentTitle,
           const Client& client,
           const Tariff& tariff,
           std::time_t startTimestamp,
           std::time_t endTimestamp,
           int hours,
           double totalCost,
           bool completed);

    int getEquipmentId() const { return equipmentId; }
    const std::string& getEquipmentTitle() const { return equipmentTitle; }
    const Client& getClient() const { return client; }
    const Tariff& getTariff() const { return tariff; }
    std::time_t getStartTimestamp() const { return startTimestamp; }
    std::time_t getEndTimestamp() const { return endTimestamp; }
    int getHours() const { return hours; }
    double getTotalCost() const { return totalCost; }
    bool isCompleted() const { return completed; }

    std::string getFormattedStart() const;
    std::string getFormattedEnd() const;

    ReturnCalculation completeRental(int actualHours, std::time_t actualEndTime);

    void setTotalCost(double cost) { totalCost = cost; }
};

#endif // RENTAL_H