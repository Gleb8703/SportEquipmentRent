#ifndef PDFREPORTGENERATOR_H
#define PDFREPORTGENERATOR_H

#include <string>
#include "IReportGenerator.h"

class PdfReportGenerator : public IReportGenerator {
private:
    static std::string currentTimestamp();

public:
    PdfReportGenerator() = default;
    ~PdfReportGenerator() override = default;

    std::string generateReport(const IEquipmentRepository& equipmentRepo,
                               const IRentalRepository& rentalRepo,
                               const OperationLogger& logger,
                               const std::string& outputFilePath) const override;
};

#endif // PDFREPORTGENERATOR_H