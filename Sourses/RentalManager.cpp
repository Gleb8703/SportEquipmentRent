#include "RentalManager.h"
#include <algorithm>
#include <cstdio>
#include <cmath>
#include <sstream>
#include <iomanip>

std::string RentalManager::formatTimestamp(std::time_t ts) {
    if (ts == 0) return "-";
    std::tm tmBuf{};
#if defined(_WIN32) || defined(_WIN64)
    localtime_s(&tmBuf, &ts);
#else
    localtime_r(&ts, &tmBuf);
#endif
    char buf[32];
    std::strftime(buf, sizeof(buf), "%d.%m.%Y %H:%M:%S", &tmBuf);
    return std::string(buf);
}

void RentalManager::addEquipment(std::shared_ptr<SportEquipment> item) {
    if (!item) {
        throw InvalidDataException("Передан пустой указатель на инвентарь.");
    }
    if (idIndex.find(item->getId()) != idIndex.end()) {
        throw InvalidDataException("Инвентарь с ID " + std::to_string(item->getId()) + " уже существует.");
    }
    inventory.push_back(item);
    idIndex[item->getId()] = item;
    if (item->getId() >= nextId) {
        nextId = item->getId() + 1;
    }
    operationLog.addRecord(QString("Добавлен инвентарь: %1 %2 (ID: %3, залог: %4 Br)")
                           .arg(QString::fromStdString(item->getManufacturer()))
                           .arg(QString::fromStdString(item->getName()))
                           .arg(item->getId())
                           .arg(item->getDeposit(), 0, 'f', 2));
}

void RentalManager::updateEquipment(int id, const std::string& manufacturer, const std::string& name,
                                    double rate, double depositAmount, const std::string& specificStr) {
    auto item = findById(id);
    if (!item) {
        throw InvalidDataException("Инвентарь не найден.");
    }

    item->setManufacturer(manufacturer);
    item->setName(name);
    item->setHourlyRate(rate);
    item->setDeposit(depositAmount);
    item->applySpecificFromString(specificStr);

    operationLog.addRecord(QString("Обновлён инвентарь ID #%1: %2 %3 (%4 Br/ч, залог %5 Br)")
                           .arg(id)
                           .arg(QString::fromStdString(item->getManufacturer()))
                           .arg(QString::fromStdString(item->getName()))
                           .arg(item->getHourlyRate(), 0, 'f', 2)
                           .arg(item->getDeposit(), 0, 'f', 2));
}

void RentalManager::removeEquipment(int id) {
    auto it = std::find_if(inventory.begin(), inventory.end(),
                           [id](const std::shared_ptr<SportEquipment>& eq) {
                               return eq->getId() == id;
                           });

    if (it == inventory.end()) {
        throw InvalidDataException("Инвентарь с указанным ID не найден.");
    }
    if ((*it)->getIsRented()) {
        throw RentalStateException("Нельзя удалить инвентарь, находящийся в прокате.");
    }

    QString fullTitle = QString("%1 %2")
                            .arg(QString::fromStdString((*it)->getManufacturer()))
                            .arg(QString::fromStdString((*it)->getName()));
    inventory.erase(it);
    idIndex.erase(id);

    operationLog.addRecord(QString("Списан инвентарь: %1 (ID: %2)").arg(fullTitle).arg(id));
}

std::shared_ptr<SportEquipment> RentalManager::findById(int id) const {
    auto it = idIndex.find(id);
    if (it != idIndex.end()) {
        return it->second;
    }
    return nullptr;
}

int RentalManager::estimateElapsedHours(int id) const {
    auto item = findById(id);
    if (!item || !item->getIsRented() || item->getRentStartTime() == 0) {
        return 1;
    }
    std::time_t now = std::time(nullptr);
    double diffSeconds = std::difftime(now, item->getRentStartTime());
    if (diffSeconds <= 0.0) return 1;
    int hours = static_cast<int>(std::ceil(diffSeconds / 3600.0));
    return std::max(1, hours);
}

void RentalManager::rentEquipment(int id, const std::string& clientName,
                                  const std::string& clientPhone, const std::string& clientEmail,
                                  int plannedHours) {
    auto item = findById(id);
    if (!item) {
        throw InvalidDataException("Инвентарь не найден.");
    }
    if (plannedHours <= 0) {
        throw InvalidDataException("Планируемый срок аренды должен быть больше нуля.");
    }

    std::time_t now = std::time(nullptr);
    std::time_t estEnd = now + static_cast<std::time_t>(plannedHours) * 3600;
    item->rentOut(clientName, clientPhone, clientEmail, now);
    double estCost = item->calculateRentalCost(plannedHours);

    clientsDirectory[clientName] = ClientInfo{clientName, clientPhone, clientEmail};

    std::string fullTitle = item->getManufacturer() + " " + item->getName();
    RentalRecord rec{
        item->getId(),
        fullTitle,
        clientName,
        clientPhone,
        clientEmail,
        now,
        estEnd,
        formatTimestamp(now),
        "В процессе",
        plannedHours,
        item->getDeposit(),
        estCost,
        false
    };
    clientHistory[clientName].push_back(rec);
    allTimelineRecords.push_back(rec);

    operationLog.addRecord(QString("Выдан в прокат: %1 -> Клиент: %2 (тел: %3, email: %4, залог %5 Br, план %6 ч. / ~%7 Br)")
                           .arg(QString::fromStdString(fullTitle))
                           .arg(QString::fromStdString(clientName))
                           .arg(QString::fromStdString(clientPhone))
                           .arg(QString::fromStdString(clientEmail))
                           .arg(item->getDeposit(), 0, 'f', 2)
                           .arg(plannedHours)
                           .arg(estCost, 0, 'f', 2));
}

ReturnSummary RentalManager::returnEquipment(int id, int actualHours) {
    auto item = findById(id);
    if (!item) {
        throw InvalidDataException("Инвентарь не найден.");
    }
    if (!item->getIsRented()) {
        throw RentalStateException("Инвентарь не числится в прокате.");
    }
    if (actualHours <= 0) {
        throw InvalidDataException("Фактическое время аренды должно быть больше нуля.");
    }

    std::string client = item->getRenterName();
    std::string phone = item->getRenterPhone();
    std::string email = item->getRenterEmail();
    std::string fullTitle = item->getManufacturer() + " " + item->getName();
    double depositAmount = item->getDeposit();
    double finalCost = item->calculateRentalCost(actualHours);
    std::time_t startTs = item->getRentStartTime();
    std::time_t endTs = (startTs > 0) ? (startTs + static_cast<std::time_t>(actualHours) * 3600) : std::time(nullptr);

    auto& historyVec = clientHistory[client];
    bool updatedExisting = false;
    for (auto it = historyVec.rbegin(); it != historyVec.rend(); ++it) {
        if (!it->completed && it->equipmentId == id) {
            it->endTimestamp = endTs;
            it->endTimeStr = formatTimestamp(endTs);
            it->hours = actualHours;
            it->rentalCost = finalCost;
            it->completed = true;
            updatedExisting = true;
            break;
        }
    }

    for (auto it = allTimelineRecords.rbegin(); it != allTimelineRecords.rend(); ++it) {
        if (!it->completed && it->equipmentId == id && it->clientName == client) {
            it->endTimestamp = endTs;
            it->endTimeStr = formatTimestamp(endTs);
            it->hours = actualHours;
            it->rentalCost = finalCost;
            it->completed = true;
            break;
        }
    }

    if (!updatedExisting) {
        RentalRecord doneRec{
            item->getId(),
            fullTitle,
            client,
            phone,
            email,
            startTs,
            endTs,
            formatTimestamp(startTs),
            formatTimestamp(endTs),
            actualHours,
            depositAmount,
            finalCost,
            true
        };
        historyVec.push_back(doneRec);
        allTimelineRecords.push_back(doneRec);
    }

    item->returnItem();

    double refund = (depositAmount >= finalCost) ? (depositAmount - finalCost) : 0.0;
    double extra = (finalCost > depositAmount) ? (finalCost - depositAmount) : 0.0;

    operationLog.addRecord(QString("Возврат: %1 от %2 (факт: %3 ч., аренда: %4 Br, залог: %5 Br, к возврату: %6 Br, доплата: %7 Br)")
                           .arg(QString::fromStdString(fullTitle))
                           .arg(QString::fromStdString(client))
                           .arg(actualHours)
                           .arg(finalCost, 0, 'f', 2)
                           .arg(depositAmount, 0, 'f', 2)
                           .arg(refund, 0, 'f', 2)
                           .arg(extra, 0, 'f', 2));

    return ReturnSummary{finalCost, depositAmount, refund, extra, actualHours};
}

void RentalManager::sortByPrice(bool ascending) {
    std::sort(inventory.begin(), inventory.end(),
              [ascending](const std::shared_ptr<SportEquipment>& a, const std::shared_ptr<SportEquipment>& b) {
                  return ascending ? (*a < *b) : (*b < *a);
              });
}

void RentalManager::sortById() {
    std::sort(inventory.begin(), inventory.end(),
              [](const std::shared_ptr<SportEquipment>& a, const std::shared_ptr<SportEquipment>& b) {
                  return a->getId() < b->getId();
              });
}

PersistedState RentalManager::exportState() const {
    PersistedState st;
    st.inventory = inventory;
    st.clientsDirectory = clientsDirectory;
    st.clientHistory = clientHistory;
    st.timelineRecords = allTimelineRecords;
    return st;
}

void RentalManager::restoreState(const PersistedState& state) {
    std::vector<std::shared_ptr<SportEquipment>> newInv;
    std::map<int, std::shared_ptr<SportEquipment>> newIdx;
    int maxId = 0;

    for (const auto& item : state.inventory) {
        if (!item) continue;
        if (newIdx.find(item->getId()) != newIdx.end()) {
            throw FileIOException("Дублирующийся ID инвентаря при восстановлении состояния.");
        }
        newInv.push_back(item);
        newIdx[item->getId()] = item;
        if (item->getId() > maxId) {
            maxId = item->getId();
        }
    }

    inventory.swap(newInv);
    idIndex.swap(newIdx);
    clientsDirectory = state.clientsDirectory;
    clientHistory = state.clientHistory;
    allTimelineRecords = state.timelineRecords;
    nextId = maxId + 1;
}

std::vector<RentalRecord> RentalManager::getClientHistory(const std::string& clientName) const {
    auto it = clientHistory.find(clientName);
    if (it == clientHistory.end()) {
        return {};
    }
    return it->second;
}

std::vector<std::string> RentalManager::getKnownClients() const {
    std::vector<std::string> clients;
    clients.reserve(clientHistory.size());
    for (auto it = clientHistory.cbegin(); it != clientHistory.cend(); ++it) {
        clients.push_back(it->first);
    }
    return clients;
}

ClientInfo RentalManager::getClientInfo(const std::string& clientName) const {
    auto it = clientsDirectory.find(clientName);
    if (it != clientsDirectory.end()) {
        return it->second;
    }
    return ClientInfo{clientName, "", ""};
}

int RentalManager::getRentedCount() const {
    return countMatchingItems(inventory.begin(), inventory.end(),
                              [](const std::shared_ptr<SportEquipment>& eq) {
                                  return eq->getIsRented();
                              });
}