#ifndef RENTALREPOSITORY_H
#define RENTALREPOSITORY_H

#include "IRentalRepository.h"

class RentalRepository : public IRentalRepository {
private:
    std::map<std::string, Client> clients;
    std::map<std::string, std::vector<Rental>> historyByClient;
    std::vector<Rental> allRentals;

public:
    RentalRepository() = default;
    ~RentalRepository() override = default;

    void saveClient(const Client& client) override;
    Client findClient(const std::string& fullName) const override;
    std::vector<std::string> getKnownClientNames() const override;
    const std::map<std::string, Client>& getClientsMap() const override { return clients; }

    void addRental(const Rental& rental) override;
    void completeActiveRental(int equipmentId,
                              const std::string& clientName,
                              int actualHours,
                              double finalCost,
                              std::time_t endTimestamp) override;

    std::vector<Rental> getClientHistory(const std::string& clientName) const override;
    const std::vector<Rental>& getAllRentals() const override { return allRentals; }
    void replaceData(const std::map<std::string, Client>& newClients,
                     const std::vector<Rental>& newRentals) override;
};

#endif // RENTALREPOSITORY_H