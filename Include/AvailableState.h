#ifndef AVAILABLESTATE_H
#define AVAILABLESTATE_H

#include "EquipmentState.h"

class AvailableState : public EquipmentState {
public:
    AvailableState() = default;
    ~AvailableState() override = default;

    std::string getStatusLabel() const override { return "Свободен"; }
    bool isRented() const override { return false; }
    bool canBeRemoved() const override { return true; }

    void rentOut(SportEquipment& equipment,
                 const Client& client,
                 std::time_t startTime) override;
    void returnEquipment(SportEquipment& equipment) override;
};

#endif // AVAILABLESTATE_H