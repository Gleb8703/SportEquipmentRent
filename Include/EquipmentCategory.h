#ifndef EQUIPMENTCATEGORY_H
#define EQUIPMENTCATEGORY_H

#include <string>
#include <memory>

class EquipmentCategory {
protected:
    std::string categoryName;

public:
    explicit EquipmentCategory(const std::string& name);
    virtual ~EquipmentCategory() = default;

    const std::string& getCategoryName() const { return categoryName; }

    virtual double getRateMultiplier() const { return 1.0; }
    virtual std::string getSpecsDescription() const = 0;
    virtual void updateSpecsFromString(const std::string& rawSpecs) = 0;
    virtual std::shared_ptr<EquipmentCategory> clone() const = 0;
};

#endif // EQUIPMENTCATEGORY_H