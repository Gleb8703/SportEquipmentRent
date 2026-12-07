#ifndef EQUIPMENTREPOSITORY_H
#define EQUIPMENTREPOSITORY_H

#include <map>
#include "IEquipmentRepository.h"

class EquipmentRepository : public IEquipmentRepository {
private:
    std::vector<std::shared_ptr<SportEquipment>> items;
    std::map<int, std::shared_ptr<SportEquipment>> indexById;
    int nextId = 1;

public:
    EquipmentRepository() = default;
    ~EquipmentRepository() override = default;

    void add(const std::shared_ptr<SportEquipment>& item) override;
    void remove(int id) override;
    std::shared_ptr<SportEquipment> findById(int id) const override;
    const std::vector<std::shared_ptr<SportEquipment>>& getAll() const override { return items; }
    void replaceAll(const std::vector<std::shared_ptr<SportEquipment>>& newItems) override;
    void sortByPrice(bool ascending) override;
    void sortById() override;
    int getNextId() const override { return nextId; }
};

#endif // EQUIPMENTREPOSITORY_H