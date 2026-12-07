#include "CyclingCategory.h"
//#include "InvalidDataException.h"
#include "Exceptions.h"
#include <cctype>

CyclingCategory::CyclingCategory(const std::string& frameMaterial, int wheelDiameterInch)
    : EquipmentCategory("Велоспорт") {
    setFrameMaterial(frameMaterial);
    setWheelDiameterInch(wheelDiameterInch);
}

void CyclingCategory::setFrameMaterial(const std::string& value) {
    if (value.empty()) {
        throw InvalidDataException("Материал рамы не может быть пустым.");
    }
    frameMaterial = value;
}

void CyclingCategory::setWheelDiameterInch(int value) {
    if (value < 12 || value > 36) {
        throw InvalidDataException("Диаметр колёс должен быть в диапазоне от 12 до 36 дюймов.");
    }
    wheelDiameterInch = value;
}

std::string CyclingCategory::getSpecsDescription() const {
    return "Рама: " + frameMaterial + ", колёса: " + std::to_string(wheelDiameterInch) + "\"";
}

void CyclingCategory::updateSpecsFromString(const std::string& rawSpecs) {
    if (rawSpecs.empty()) {
        throw InvalidDataException("Характеристики велосипеда не могут быть пустыми.");
    }

    std::string candidateMat = rawSpecs;
    auto commaPos = candidateMat.find(',');
    if (commaPos != std::string::npos) {
        candidateMat = candidateMat.substr(0, commaPos);
    }
    auto prefixPos = candidateMat.find("Рама:");
    if (prefixPos != std::string::npos) {
        candidateMat = candidateMat.substr(prefixPos + 5);
    }
    while (!candidateMat.empty() && std::isspace(static_cast<unsigned char>(candidateMat.front()))) {
        candidateMat.erase(candidateMat.begin());
    }
    while (!candidateMat.empty() && std::isspace(static_cast<unsigned char>(candidateMat.back()))) {
        candidateMat.pop_back();
    }
    if (!candidateMat.empty()) {
        setFrameMaterial(candidateMat);
    }

    auto wheelPos = rawSpecs.find("колёса:");
    if (wheelPos != std::string::npos) {
        std::string digits;
        for (size_t i = wheelPos + 7; i < rawSpecs.size(); ++i) {
            if (std::isdigit(static_cast<unsigned char>(rawSpecs[i]))) {
                digits += rawSpecs[i];
            } else if (!digits.empty()) {
                break;
            }
        }
        if (!digits.empty()) {
            setWheelDiameterInch(std::stoi(digits));
        }
    }
}

std::shared_ptr<EquipmentCategory> CyclingCategory::clone() const {
    return std::make_shared<CyclingCategory>(frameMaterial, wheelDiameterInch);
}