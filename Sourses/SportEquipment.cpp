#include "SportEquipment.h"
#include "AvailableState.h"
// #include "InvalidDataException.h"
#include "Exceptions.h"
#include <cctype>
#include <ctime>

std::string SportEquipment::trim(const std::string& value) {
    size_t start = 0;
    while (start < value.size() && std::isspace(static_cast<unsigned char>(value[start]))) {
        ++start;
    }
    size_t end = value.size();
    while (end > start && std::isspace(static_cast<unsigned char>(value[end - 1]))) {
        --end;
    }
    return value.substr(start, end - start);
}

SportEquipment::SportEquipment(int id,
                               const std::string& manufacturer,
                               const std::string& name,
                               const Tariff& tariff,
                               std::shared_ptr<EquipmentCategory> category,
                               const std::string& imagePath,
                               double costPrice)
    : id(id), tariff(tariff), category(category), state(std::make_shared<AvailableState>()) {
    if (id <= 0) {
        throw InvalidDataException("ID инвентаря должен быть положительным числом.");
    }
    if (!category) {
        throw InvalidDataException("Категория инвентаря не задана.");
    }
    setManufacturer(manufacturer);
    setName(name);
    setImagePath(imagePath);
    setCostPrice(costPrice);
}

void SportEquipment::setCostPrice(double price) {
    if (price < 0.0) {
        throw InvalidDataException("Себестоимость не может быть отрицательной.");
    }
    costPrice = price;
}

void SportEquipment::setImagePath(const std::string& path) {
    imagePath = trim(path);
}

std::string SportEquipment::getCategoryName() const {
    return category ? category->getCategoryName() : "";
}

std::string SportEquipment::getSpecsDescription() const {
    return category ? category->getSpecsDescription() : "";
}

void SportEquipment::setState(std::shared_ptr<EquipmentState> newState) {
    if (!newState) {
        throw InvalidDataException("Состояние инвентаря не может быть пустым.");
    }
    state = newState;
}

bool SportEquipment::isRented() const {
    return state ? state->isRented() : false;
}

bool SportEquipment::canBeRemoved() const {
    return state ? state->canBeRemoved() : true;
}

std::string SportEquipment::getStatusLabel() const {
    return state ? state->getStatusLabel() : "Свободен";
}

const Client& SportEquipment::getCurrentClient() const {
    static const Client empty;
    return state ? state->getCurrentClient() : empty;
}

std::time_t SportEquipment::getRentStartTime() const {
    return state ? state->getRentStartTime() : 0;
}

std::string SportEquipment::getFormattedRentStart() const {
    std::time_t ts = getRentStartTime();
    if (ts == 0) return "-";
    std::tm tmBuf{};
#if defined(_WIN32) || defined(_WIN64)
    localtime_s(&tmBuf, &ts);
#else
    localtime_r(&ts, &tmBuf);
#endif
    char buf[32];
    std::strftime(buf, sizeof(buf), "%d.%m.%Y %H:%M", &tmBuf);
    return std::string(buf);
}

void SportEquipment::setManufacturer(const std::string& value) {
    std::string cleaned = trim(value);
    if (cleaned.empty()) {
        throw InvalidDataException("Производитель инвентаря не может быть пустым.");
    }
    manufacturer = cleaned;
}

void SportEquipment::setName(const std::string& value) {
    std::string cleaned = trim(value);
    if (cleaned.empty()) {
        throw InvalidDataException("Наименование инвентаря не может быть пустым.");
    }
    name = cleaned;
}

void SportEquipment::setTariff(const Tariff& newTariff) {
    tariff = newTariff;
}

void SportEquipment::updateSpecs(const std::string& rawSpecs) {
    if (!category) {
        throw InvalidDataException("Категория инвентаря не задана.");
    }
    category->updateSpecsFromString(rawSpecs);
}

void SportEquipment::rentOut(const Client& client, std::time_t startTime) {
    if (!state) {
        throw InvalidDataException("Состояние инвентаря не задано.");
    }
    state->rentOut(*this, client, startTime);
}

void SportEquipment::returnItem() {
    if (!state) {
        throw InvalidDataException("Состояние инвентаря не задано.");
    }
    state->returnEquipment(*this);
}

double SportEquipment::calculateCost(int hours) const {
    double mult = category ? category->getRateMultiplier() : 1.0;
    return tariff.calculateCost(hours, mult);
}

bool SportEquipment::operator<(const SportEquipment& other) const {
    return tariff < other.tariff;
}