#ifndef SPORTEQUIPMENT_H
#define SPORTEQUIPMENT_H

#include <string>
#include <memory>
#include <ctime>
#include "Tariff.h"
#include "EquipmentCategory.h"
#include "EquipmentState.h"
#include "Client.h"

class SportEquipment {
private:
    int id;
    std::string manufacturer;
    std::string name;
    std::string imagePath;
    Tariff tariff;
    double costPrice = 0.0;
    std::shared_ptr<EquipmentCategory> category;
    std::shared_ptr<EquipmentState> state;

    static std::string trim(const std::string& value);

public:
    SportEquipment(int id,
                   const std::string& manufacturer,
                   const std::string& name,
                   const Tariff& tariff,
                   std::shared_ptr<EquipmentCategory> category,
                   const std::string& imagePath = "",
                   double costPrice = 0.0);

    double getCostPrice() const { return costPrice; }
    void setCostPrice(double price);

    int getId() const { return id; }
    const std::string& getManufacturer() const { return manufacturer; }
    const std::string& getName() const { return name; }
    std::string getFullTitle() const { return manufacturer + " " + name; }

    const std::string& getImagePath() const { return imagePath; }
    bool hasImage() const { return !imagePath.empty(); }
    void setImagePath(const std::string& path);

    const Tariff& getTariff() const { return tariff; }
    double getHourlyRate() const { return tariff.getHourlyRate(); }
    double getDeposit() const { return tariff.getDeposit(); }

    std::shared_ptr<EquipmentCategory> getCategory() const { return category; }
    std::string getCategoryName() const;
    std::string getSpecsDescription() const;

    std::shared_ptr<EquipmentState> getState() const { return state; }
    void setState(std::shared_ptr<EquipmentState> newState);

    bool isRented() const;
    bool canBeRemoved() const;
    std::string getStatusLabel() const;
    const Client& getCurrentClient() const;
    std::time_t getRentStartTime() const;
    std::string getFormattedRentStart() const;

    void setManufacturer(const std::string& value);
    void setName(const std::string& value);
    void setTariff(const Tariff& newTariff);
    void updateSpecs(const std::string& rawSpecs);

    void rentOut(const Client& client, std::time_t startTime);
    void returnItem();
    double calculateCost(int hours) const;

    bool operator<(const SportEquipment& other) const;
};

#endif // SPORTEQUIPMENT_H