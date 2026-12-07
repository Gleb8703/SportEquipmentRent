#include "WaterCategory.h"
// #include "InvalidDataException.h"
#include "Exceptions.h"
#include <algorithm>
#include <cctype>

WaterCategory::WaterCategory(bool lifeVestIncluded, int maxLoadKg)
    : EquipmentCategory("Водный инвентарь") {
    setLifeVestIncluded(lifeVestIncluded);
    setMaxLoadKg(maxLoadKg);
}

void WaterCategory::setLifeVestIncluded(bool included) {
    lifeVestIncluded = included;
}

void WaterCategory::setMaxLoadKg(int kg) {
    if (kg < 20 || kg > 600) {
        throw InvalidDataException("Допустимая нагрузка должна быть в диапазоне от 20 до 600 кг.");
    }
    maxLoadKg = kg;
}

std::string WaterCategory::getSpecsDescription() const {
    std::string vest = lifeVestIncluded ? "Спасжилет: да" : "Спасжилет: нет";
    return vest + ", нагрузка: " + std::to_string(maxLoadKg) + " кг";
}

void WaterCategory::updateSpecsFromString(const std::string& rawSpecs) {
    std::string lower = rawSpecs;
    std::transform(lower.begin(), lower.end(), lower.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });

    if (lower.find("без спасжилета") != std::string::npos ||
        lower.find("спасжилет: нет") != std::string::npos ||
        lower.find("нет") != std::string::npos) {
        setLifeVestIncluded(false);
    } else if (lower.find("спасжилет") != std::string::npos ||
               lower.find("да") != std::string::npos) {
        setLifeVestIncluded(true);
    }

    auto loadPos = lower.find("нагрузка:");
    if (loadPos != std::string::npos) {
        std::string digits;
        for (size_t i = loadPos + 9; i < lower.size(); ++i) {
            if (std::isdigit(static_cast<unsigned char>(lower[i]))) {
                digits += lower[i];
            } else if (!digits.empty()) {
                break;
            }
        }
        if (!digits.empty()) {
            setMaxLoadKg(std::stoi(digits));
        }
    }
}

std::shared_ptr<EquipmentCategory> WaterCategory::clone() const {
    return std::make_shared<WaterCategory>(lifeVestIncluded, maxLoadKg);
}