#include "WinterCategory.h"
//#include "InvalidDataException.h"
#include "Exceptions.h"
#include <sstream>
#include <cctype>

WinterCategory::WinterCategory(int sizeCm, const std::string& terrainType)
    : EquipmentCategory("Зимний инвентарь") {
    setSizeCm(sizeCm);
    setTerrainType(terrainType);
}

void WinterCategory::setSizeCm(int value) {
    if (value < 50 || value > 250) {
        throw InvalidDataException("Размер зимнего инвентаря должен быть в диапазоне от 50 до 250 см.");
    }
    sizeCm = value;
}

void WinterCategory::setTerrainType(const std::string& value) {
    if (value.empty()) {
        terrainType = "Трасса";
    } else {
        terrainType = value;
    }
}

std::string WinterCategory::getSpecsDescription() const {
    return "Размер: " + std::to_string(sizeCm) + " см, тип: " + terrainType;
}

void WinterCategory::updateSpecsFromString(const std::string& rawSpecs) {
    std::string digits;
    for (char c : rawSpecs) {
        if (std::isdigit(static_cast<unsigned char>(c))) {
            digits += c;
        } else if (!digits.empty()) {
            break;
        }
    }
    if (!digits.empty()) {
        setSizeCm(std::stoi(digits));
    }

    auto pos = rawSpecs.find("тип:");
    if (pos != std::string::npos) {
        std::string t = rawSpecs.substr(pos + 4);
        while (!t.empty() && std::isspace(static_cast<unsigned char>(t.front()))) t.erase(t.begin());
        while (!t.empty() && std::isspace(static_cast<unsigned char>(t.back()))) t.pop_back();
        if (!t.empty()) {
            setTerrainType(t);
        }
    }
}

std::shared_ptr<EquipmentCategory> WinterCategory::clone() const {
    return std::make_shared<WinterCategory>(sizeCm, terrainType);
}