#include "EquipmentState.h"
//#include "RentalStateException.h"
#include "Exceptions.h"

const Client& EquipmentState::getCurrentClient() const {
    static const Client emptyClient;
    return emptyClient;
}