#ifndef IREPORTGENERATOR_H
#define IREPORTGENERATOR_H

#include <string>
#include "IEquipmentRepository.h"
#include "IRentalRepository.h"
#include "OperationLogger.h"

class IReportGenerator {
public:
    virtual ~IReportGenerator() = default;

    virtual std::string generateReport(const IEquipmentRepository& equipmentRepo,
                                       const IRentalRepository& rentalRepo,
                                       const OperationLogger& logger,
                                       const std::string& outputFilePath) const = 0;
};

#endif // IREPORTGENERATOR_H