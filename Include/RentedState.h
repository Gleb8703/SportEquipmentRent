#ifndef RENTEDSTATE_H
#define RENTEDSTATE_H

#include "EquipmentState.h"

class RentedState : public EquipmentState {
private:
    Client currentClient;
    std::time_t rentStartTime;

public:
    RentedState(const Client& client, std::time_t startTime);
    ~RentedState() override = default;

    std::string getStatusLabel() const override { return "В прокате"; }
    bool isRented() const override { return true; }
    bool canBeRemoved() const override { return false; }

    const Client& getCurrentClient() const override { return currentClient; }
    std::time_t getRentStartTime() const override { return rentStartTime; }

    void rentOut(SportEquipment& equipment,
                 const Client& client,
                 std::time_t startTime) override;
    void returnEquipment(SportEquipment& equipment) override;
};

#endif // RENTEDSTATE_H