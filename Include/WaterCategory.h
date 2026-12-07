#ifndef WATERCATEGORY_H
#define WATERCATEGORY_H

#include "EquipmentCategory.h"

class WaterCategory : public EquipmentCategory {
private:
    bool lifeVestIncluded;
    int maxLoadKg;

public:
    explicit WaterCategory(bool lifeVestIncluded = true, int maxLoadKg = 120);
    ~WaterCategory() override = default;

    bool hasLifeVest() const { return lifeVestIncluded; }
    int getMaxLoadKg() const { return maxLoadKg; }

    void setLifeVestIncluded(bool included);
    void setMaxLoadKg(int kg);

    double getRateMultiplier() const override { return 1.0; }
    std::string getSpecsDescription() const override;
    void updateSpecsFromString(const std::string& rawSpecs) override;
    std::shared_ptr<EquipmentCategory> clone() const override;
};

#endif // WATERCATEGORY_H