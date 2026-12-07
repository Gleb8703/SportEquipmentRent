#ifndef WINTERCATEGORY_H
#define WINTERCATEGORY_H

#include "EquipmentCategory.h"

class WinterCategory : public EquipmentCategory {
private:
    int sizeCm;
    std::string terrainType;

public:
    explicit WinterCategory(int sizeCm = 170, const std::string& terrainType = "Трасса");
    ~WinterCategory() override = default;

    int getSizeCm() const { return sizeCm; }
    const std::string& getTerrainType() const { return terrainType; }

    void setSizeCm(int value);
    void setTerrainType(const std::string& value);

    double getRateMultiplier() const override { return 1.0; }
    std::string getSpecsDescription() const override;
    void updateSpecsFromString(const std::string& rawSpecs) override;
    std::shared_ptr<EquipmentCategory> clone() const override;
};

#endif // WINTERCATEGORY_H