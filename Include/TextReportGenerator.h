#ifndef TEXTREPORTGENERATOR_H
#define TEXTREPORTGENERATOR_H

#include "IReportGenerator.h"

class TextReportGenerator : public IReportGenerator {
private:
    static std::string currentTimestamp();

public:
    TextReportGenerator() = default;
    ~TextReportGenerator() override = default;

    std::string generateReport(const IEquipmentRepository& equipmentRepo,
                               const IRentalRepository& rentalRepo,
                               const OperationLogger& logger,
                               const std::string& outputFilePath) const override;
};

#endif // TEXTREPORTGENERATOR_H