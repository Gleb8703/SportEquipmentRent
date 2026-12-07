#include "EquipmentRepository.h"
// #include "InvalidDataException.h"
// #include "RentalStateException.h"
#include "Exceptions.h"

#include <algorithm>

void EquipmentRepository::add(const std::shared_ptr<SportEquipment>& item) {
    if (!item) {
        throw InvalidDataException("Передан пустой указатель на инвентарь.");
    }
    if (indexById.find(item->getId()) != indexById.end()) {
        throw InvalidDataException("Инвентарь с ID " + std::to_string(item->getId()) + " уже существует.");
    }
    items.push_back(item);
    indexById[item->getId()] = item;
    if (item->getId() >= nextId) {
        nextId = item->getId() + 1;
    }
}

void EquipmentRepository::remove(int id) {
    auto it = std::find_if(items.begin(), items.end(),
                           [id](const std::shared_ptr<SportEquipment>& eq) {
                               return eq && eq->getId() == id;
                           });
    if (it == items.end()) {
        throw InvalidDataException("Инвентарь с указанным ID не найден.");
    }
    if (!(*it)->canBeRemoved()) {
        throw RentalStateException("Нельзя списать инвентарь, находящийся в прокате.");
    }
    items.erase(it);
    indexById.erase(id);
}

std::shared_ptr<SportEquipment> EquipmentRepository::findById(int id) const {
    auto it = indexById.find(id);
    if (it != indexById.end()) {
        return it->second;
    }
    return nullptr;
}

void EquipmentRepository::replaceAll(const std::vector<std::shared_ptr<SportEquipment>>& newItems) {
    std::vector<std::shared_ptr<SportEquipment>> rebuilt;
    std::map<int, std::shared_ptr<SportEquipment>> rebuiltIndex;
    int maxId = 0;

    for (const auto& item : newItems) {
        if (!item) continue;
        if (rebuiltIndex.find(item->getId()) != rebuiltIndex.end()) {
            throw InvalidDataException("Дублирующийся ID инвентаря при замене каталога.");
        }
        rebuilt.push_back(item);
        rebuiltIndex[item->getId()] = item;
        if (item->getId() > maxId) {
            maxId = item->getId();
        }
    }

    items.swap(rebuilt);
    indexById.swap(rebuiltIndex);
    nextId = maxId + 1;
}

void EquipmentRepository::sortByPrice(bool ascending) {
    std::sort(items.begin(), items.end(),
              [ascending](const std::shared_ptr<SportEquipment>& a, const std::shared_ptr<SportEquipment>& b) {
                  return ascending ? (*a < *b) : (*b < *a);
              });
}

void EquipmentRepository::sortById() {
    std::sort(items.begin(), items.end(),
              [](const std::shared_ptr<SportEquipment>& a, const std::shared_ptr<SportEquipment>& b) {
                  return a->getId() < b->getId();
              });
}