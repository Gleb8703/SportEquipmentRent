#ifndef ISTATESTORAGE_H
#define ISTATESTORAGE_H

#include <string>
#include "IEquipmentRepository.h"
#include "IRentalRepository.h"

class IStateStorage {
public:
    virtual ~IStateStorage() = default;

    virtual bool exists() const = 0;
    virtual void save(const IEquipmentRepository& equipmentRepo,
                      const IRentalRepository& rentalRepo) const = 0;
    virtual void load(IEquipmentRepository& equipmentRepo,
                      IRentalRepository& rentalRepo) const = 0;
    virtual std::string getStoragePath() const = 0;
};

#endif // ISTATESTORAGE_H