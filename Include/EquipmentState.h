#ifndef EQUIPMENTSTATE_H
#define EQUIPMENTSTATE_H

#include <string>
#include <ctime>
#include "Client.h"

class SportEquipment;

class EquipmentState {
public:
    virtual ~EquipmentState() = default;

    virtual std::string getStatusLabel() const = 0;
    virtual bool isRented() const = 0;
    virtual bool canBeRemoved() const = 0;

    virtual const Client& getCurrentClient() const;
    virtual std::time_t getRentStartTime() const { return 0; }

    virtual void rentOut(SportEquipment& equipment,
                         const Client& client,
                         std::time_t startTime) = 0;
    virtual void returnEquipment(SportEquipment& equipment) = 0;
};

#endif // EQUIPMENTSTATE_H