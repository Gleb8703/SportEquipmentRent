#ifndef IRENTALREPOSITORY_H
#define IRENTALREPOSITORY_H

#include <string>
#include <vector>
#include <map>
#include <ctime>
#include "Client.h"
#include "Rental.h"

class IRentalRepository {
public:
    virtual ~IRentalRepository() = default;

    virtual void saveClient(const Client& client) = 0;
    virtual Client findClient(const std::string& fullName) const = 0;
    virtual std::vector<std::string> getKnownClientNames() const = 0;
    virtual const std::map<std::string, Client>& getClientsMap() const = 0;

    virtual void addRental(const Rental& rental) = 0;
    virtual void completeActiveRental(int equipmentId,
                                      const std::string& clientName,
                                      int actualHours,
                                      double finalCost,
                                      std::time_t endTimestamp) = 0;

    virtual std::vector<Rental> getClientHistory(const std::string& clientName) const = 0;
    virtual const std::vector<Rental>& getAllRentals() const = 0;
    virtual void replaceData(const std::map<std::string, Client>& clients,
                             const std::vector<Rental>& rentals) = 0;
};

#endif // IRENTALREPOSITORY_H