#ifndef IEQUIPMENTREPOSITORY_H
#define IEQUIPMENTREPOSITORY_H

#include <vector>
#include <memory>
#include "SportEquipment.h"

class IEquipmentRepository {
public:
    virtual ~IEquipmentRepository() = default;

    virtual void add(const std::shared_ptr<SportEquipment>& item) = 0;
    virtual void remove(int id) = 0;
    virtual std::shared_ptr<SportEquipment> findById(int id) const = 0;
    virtual const std::vector<std::shared_ptr<SportEquipment>>& getAll() const = 0;
    virtual void replaceAll(const std::vector<std::shared_ptr<SportEquipment>>& items) = 0;
    virtual void sortByPrice(bool ascending) = 0;
    virtual void sortById() = 0;
    virtual int getNextId() const = 0;
};

#endif // IEQUIPMENTREPOSITORY_H