#ifndef SPORTEQUIPMENT_H
#define SPORTEQUIPMENT_H

#include <string>
#include <iostream>
#include <fstream>
#include <memory>
#include <ctime>
#include "Exceptions.h"

// Вспомогательные функции экранирования для текстовой сериализации
std::string escapeField(const std::string& raw);
std::string unescapeField(const std::string& escaped);

// АБСТРАКТНЫЙ БАЗОВЫЙ КЛАСС
class SportEquipment {
protected:
    int id;
    std::string manufacturer;
    std::string name;
    double hourlyRate;
    double deposit;
    bool isRented;
    std::string renterName;
    std::string renterPhone;
    std::string renterEmail;
    std::time_t rentStartTime;

public:
    SportEquipment(int id, const std::string& manufacturer, const std::string& name,
                   double rate, double depositAmount,
                   bool rented = false, const std::string& renter = "-",
                   std::time_t startTime = 0,
                   const std::string& phone = "-", const std::string& email = "-");
    virtual ~SportEquipment() = default;

    // Чисто виртуальные функции
    virtual std::string getCategory() const = 0;
    virtual std::string getSpecificInfo() const = 0;
    virtual void applySpecificFromString(const std::string& value) = 0;
    virtual double calculateRentalCost(int hours) const = 0;
    virtual void serialize(std::ostream& os) const = 0;

    virtual std::string getFullDescription() const;

    int getId() const { return id; }
    std::string getManufacturer() const { return manufacturer; }
    std::string getName() const { return name; }
    double getHourlyRate() const { return hourlyRate; }
    double getDeposit() const { return deposit; }
    bool getIsRented() const { return isRented; }
    std::string getRenterName() const { return renterName; }
    std::string getRenterPhone() const { return renterPhone; }
    std::string getRenterEmail() const { return renterEmail; }
    std::time_t getRentStartTime() const { return rentStartTime; }
    std::string getFormattedRentStart() const;

    void setManufacturer(const std::string& value);
    void setName(const std::string& value);
    void setHourlyRate(double rate);
    void setDeposit(double depositAmount);

    void rentOut(const std::string& client, const std::string& phone = "-",
                 const std::string& email = "-", std::time_t startTime = 0);
    void returnItem();

    // ПЕРЕГРУЗКА ОПЕРАТОРОВ
    bool operator==(const SportEquipment& other) const;
    bool operator<(const SportEquipment& other) const;

    // ДРУЖЕСТВЕННЫЕ ФУНКЦИИ потокового ввода/вывода
    friend std::ostream& operator<<(std::ostream& os, const SportEquipment& item);
    friend std::istream& operator>>(std::istream& is, std::shared_ptr<SportEquipment>& item);
};

// НАСЛЕДНИК 1: Зимний инвентарь
class WinterEquipment : public SportEquipment {
private:
    int sizeCm;

public:
    WinterEquipment(int id, const std::string& manufacturer, const std::string& name,
                    double rate, double depositAmount, int sizeCm,
                    bool rented = false, const std::string& renter = "-",
                    std::time_t startTime = 0,
                    const std::string& phone = "-", const std::string& email = "-");

    int getSizeCm() const { return sizeCm; }
    void setSizeCm(int value);

    std::string getCategory() const override { return "Зимний инвентарь"; }
    std::string getSpecificInfo() const override;
    void applySpecificFromString(const std::string& value) override;
    double calculateRentalCost(int hours) const override;
    void serialize(std::ostream& os) const override;
};

// НАСЛЕДНИК 2: Велоспорт
class CyclingEquipment : public SportEquipment {
private:
    std::string frameMaterial;

public:
    CyclingEquipment(int id, const std::string& manufacturer, const std::string& name,
                     double rate, double depositAmount, const std::string& material,
                     bool rented = false, const std::string& renter = "-",
                     std::time_t startTime = 0,
                     const std::string& phone = "-", const std::string& email = "-");

    std::string getFrameMaterial() const { return frameMaterial; }
    void setFrameMaterial(const std::string& material);

    std::string getCategory() const override { return "Велоспорт"; }
    std::string getSpecificInfo() const override;
    void applySpecificFromString(const std::string& value) override;
    double calculateRentalCost(int hours) const override;
    void serialize(std::ostream& os) const override;
};

// НАСЛЕДНИК 3: Водный инвентарь
class WaterEquipment : public SportEquipment {
private:
    bool includesLifeJacket;

public:
    WaterEquipment(int id, const std::string& manufacturer, const std::string& name,
                   double rate, double depositAmount, bool hasJacket,
                   bool rented = false, const std::string& renter = "-",
                   std::time_t startTime = 0,
                   const std::string& phone = "-", const std::string& email = "-");

    bool getIncludesLifeJacket() const { return includesLifeJacket; }
    void setIncludesLifeJacket(bool hasJacket) { includesLifeJacket = hasJacket; }

    std::string getCategory() const override { return "Водный инвентарь"; }
    std::string getSpecificInfo() const override;
    void applySpecificFromString(const std::string& value) override;
    double calculateRentalCost(int hours) const override;
    void serialize(std::ostream& os) const override;
};

#endif // SPORTEQUIPMENT_H