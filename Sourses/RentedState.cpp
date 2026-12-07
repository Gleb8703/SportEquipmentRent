#include "RentedState.h"
#include "SportEquipment.h"
#include "AvailableState.h"
//#include "RentalStateException.h"
#include "Exceptions.h"

RentedState::RentedState(const Client& client, std::time_t startTime)
    : currentClient(client), rentStartTime(startTime) {}

void RentedState::rentOut(SportEquipment&, const Client&, std::time_t) {
    throw RentalStateException("Инвентарь уже находится в прокате у клиента: " + currentClient.getFullName());
}

void RentedState::returnEquipment(SportEquipment& equipment) {
    equipment.setState(std::make_shared<AvailableState>());
}