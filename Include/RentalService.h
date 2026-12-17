#ifndef RENTALSERVICE_H
#define RENTALSERVICE_H

#include <memory>
#include <string>
#include <vector>
#include "IEquipmentRepository.h"
#include "IRentalRepository.h"
#include "IStateStorage.h"
#include "IReportGenerator.h"
#include "FileLogWriter.h"
#include "OperationLogger.h"
#include "ReturnCalculation.h"

class RentalService {
private:
    std::shared_ptr<IEquipmentRepository> equipmentRepo;
    std::shared_ptr<IRentalRepository> rentalRepo;
    std::shared_ptr<IStateStorage> stateStorage;
    std::shared_ptr<IReportGenerator> reportGenerator;
    std::shared_ptr<FileLogWriter> fileLogWriter;
    OperationLogger logger;
    size_t flushedLogIndex = 0;

    void flushLogs();

public:
    RentalService(std::shared_ptr<IEquipmentRepository> equipmentRepo,
                  std::shared_ptr<IRentalRepository> rentalRepo,
                  std::shared_ptr<IStateStorage> stateStorage,
                  std::shared_ptr<IReportGenerator> reportGenerator,
                  std::shared_ptr<FileLogWriter> fileLogWriter);

    int getNextEquipmentId() const;
    std::shared_ptr<SportEquipment> findEquipment(int id) const;
    const std::vector<std::shared_ptr<SportEquipment>>& getAllEquipment() const;
    const IEquipmentRepository& getEquipmentRepo() const { return *equipmentRepo; }
    const IRentalRepository& getRentalRepo() const { return *rentalRepo; }
    void addEquipment(const std::shared_ptr<SportEquipment>& item);
    void updateEquipment(int id,
                         const std::string& manufacturer,
                         const std::string& name,
                         double hourlyRate,
                         double deposit,
                         const std::string& specsStr);
    void removeEquipment(int id);
    void sortEquipmentByPrice(bool ascending);

    int estimateElapsedHours(int equipmentId) const;
    void rentEquipment(int equipmentId,
                       const Client& client,
                       int plannedHours,
                       double priceMultiplier = 1.0);
    ReturnCalculation returnEquipment(int equipmentId,
                                      int actualHours,
                                      double priceMultiplier = 1.0);

    std::vector<std::string> getKnownClientNames() const;
    Client findClient(const std::string& fullName) const;
    std::vector<Rental> getClientHistory(const std::string& clientName) const;
    const std::vector<Rental>& getAllRentals() const;

    const OperationLogger& getLogger() const { return logger; }
    void recordSystemMessage(const std::string& message);

    void initializeOrLoad();
    void saveState();
    std::string createTextReport(const std::string& outputFilePath);
    void setEquipmentImage(int id, const std::string& imagePath);
    void updateClient(const std::string& originalFullName,
                      const std::string& newFullName,
                      const std::string& newPhone,
                      const std::string& newEmail);
};

#endif // RENTALSERVICE_H