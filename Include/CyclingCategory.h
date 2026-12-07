#ifndef CYCLINGCATEGORY_H
#define CYCLINGCATEGORY_H

#include "EquipmentCategory.h"

class CyclingCategory : public EquipmentCategory {
private:
    std::string frameMaterial;
    int wheelDiameterInch;

public:
    explicit CyclingCategory(const std::string& frameMaterial = "Алюминий",
                             int wheelDiameterInch = 29);
    ~CyclingCategory() override = default;

    const std::string& getFrameMaterial() const { return frameMaterial; }
    int getWheelDiameterInch() const { return wheelDiameterInch; }

    void setFrameMaterial(const std::string& value);
    void setWheelDiameterInch(int value);

    double getRateMultiplier() const override { return 1.0; }
    std::string getSpecsDescription() const override;
    void updateSpecsFromString(const std::string& rawSpecs) override;
    std::shared_ptr<EquipmentCategory> clone() const override;
};

#endif // CYCLINGCATEGORY_H