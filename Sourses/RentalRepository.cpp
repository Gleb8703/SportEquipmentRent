#include "RentalRepository.h"

void RentalRepository::saveClient(const Client& client) {
    if (client.isEmpty()) return;
    auto it = clients.find(client.getFullName());
    if (it == clients.end()) {
        clients[client.getFullName()] = client;
    } else {
        it->second.updateContacts(client.getPhone(), client.getEmail());
    }
}

Client RentalRepository::findClient(const std::string& fullName) const {
    auto it = clients.find(fullName);
    if (it != clients.end()) {
        return it->second;
    }
    return Client();
}

std::vector<std::string> RentalRepository::getKnownClientNames() const {
    std::vector<std::string> names;
    names.reserve(historyByClient.size());
    for (const auto& kv : historyByClient) {
        names.push_back(kv.first);
    }
    return names;
}

void RentalRepository::addRental(const Rental& rental) {
    saveClient(rental.getClient());
    historyByClient[rental.getClient().getFullName()].push_back(rental);
    allRentals.push_back(rental);
}

void RentalRepository::completeActiveRental(int equipmentId,
                                            const std::string& clientName,
                                            int actualHours,
                                            double finalCost,
                                            std::time_t endTimestamp) {
    auto& clientVec = historyByClient[clientName];
    for (auto it = clientVec.rbegin(); it != clientVec.rend(); ++it) {
        if (!it->isCompleted() && it->getEquipmentId() == equipmentId) {
            it->completeRental(actualHours, endTimestamp);
            it->setTotalCost(finalCost);
            break;
        }
    }

    for (auto it = allRentals.rbegin(); it != allRentals.rend(); ++it) {
        if (!it->isCompleted() && it->getEquipmentId() == equipmentId && it->getClient().getFullName() == clientName) {
            it->completeRental(actualHours, endTimestamp);
            it->setTotalCost(finalCost);
            break;
        }
    }
}

std::vector<Rental> RentalRepository::getClientHistory(const std::string& clientName) const {
    auto it = historyByClient.find(clientName);
    if (it == historyByClient.end()) {
        return {};
    }
    return it->second;
}

void RentalRepository::replaceData(const std::map<std::string, Client>& newClients,
                                   const std::vector<Rental>& newRentals) {
    clients = newClients;
    historyByClient.clear();
    allRentals.clear();

    for (const auto& r : newRentals) {
        if (!r.getClient().isEmpty()) {
            historyByClient[r.getClient().getFullName()].push_back(r);
            if (clients.find(r.getClient().getFullName()) == clients.end()) {
                clients[r.getClient().getFullName()] = r.getClient();
            }
        }
        allRentals.push_back(r);
    }
}