#include "AvailableState.h"
#include "SportEquipment.h"
#include "RentedState.h"
//#include "RentalStateException.h"
#include "Exceptions.h"

void AvailableState::rentOut(SportEquipment& equipment,
                             const Client& client,
                             std::time_t startTime) {
    if (client.isEmpty()) {
        throw RentalStateException("Нельзя выдать инвентарь без данных клиента.");
    }
    equipment.setState(std::make_shared<RentedState>(client, startTime));
}

void AvailableState::returnEquipment(SportEquipment&) {
    throw RentalStateException("Инвентарь уже свободен и не числится в прокате.");
}