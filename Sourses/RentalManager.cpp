#include "RentalManager.h"
#include <algorithm>
#include <fstream>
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
    operationLog.addRecord(QString("Добавлен инвентарь: %1 %2 (ID: %3, залог: %4 ₽)")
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

    operationLog.addRecord(QString("Обновлён инвентарь ID #%1: %2 %3 (%4 ₽/ч, залог %5 ₽)")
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

    operationLog.addRecord(QString("Выдан в прокат: %1 -> Клиент: %2 (тел: %3, email: %4, залог %5 ₽, план %6 ч. / ~%7 ₽)")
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

    operationLog.addRecord(QString("Возврат: %1 от %2 (факт: %3 ч., аренда: %4 ₽, залог: %5 ₽, к возврату: %6 ₽, доплата: %7 ₽)")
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

void RentalManager::saveToFile(const std::string& filename) const {
    if (filename.empty()) {
        throw FileIOException("Не указан путь к файлу.");
    }

    std::string tempFilename = filename + ".tmp";
    {
        std::ofstream outFile(tempFilename, std::ios::out | std::ios::trunc);
        if (!outFile.is_open()) {
            throw FileIOException("Не удалось создать временный файл для записи: " + tempFilename);
        }

        for (auto it = inventory.cbegin(); it != inventory.cend(); ++it) {
            outFile << **it;
            if (!outFile.good()) {
                outFile.close();
                std::remove(tempFilename.c_str());
                throw FileIOException("Ошибка записи данных во временный файл.");
            }
        }
        outFile.flush();
        if (!outFile.good()) {
            outFile.close();
            std::remove(tempFilename.c_str());
            throw FileIOException("Ошибка завершения записи файла.");
        }
    }

    std::remove(filename.c_str());
    if (std::rename(tempFilename.c_str(), filename.c_str()) != 0) {
        std::remove(tempFilename.c_str());
        throw FileIOException("Не удалось заменить целевой файл после записи: " + filename);
    }

    operationLog.addRecord(QString("База безопасно сохранена в файл: %1").arg(QString::fromStdString(filename)));
}

void RentalManager::loadFromFile(const std::string& filename) {
    if (filename.empty()) {
        throw FileIOException("Не указан путь к файлу.");
    }

    std::ifstream inFile(filename, std::ios::in);
    if (!inFile.is_open()) {
        throw FileIOException("Не удалось открыть файл для чтения: " + filename);
    }

    std::vector<std::shared_ptr<SportEquipment>> tempInventory;
    std::map<int, std::shared_ptr<SportEquipment>> tempIndex;
    int tempNextId = 1;

    std::shared_ptr<SportEquipment> item;
    while (inFile >> item) {
        if (item) {
            if (tempIndex.find(item->getId()) != tempIndex.end()) {
                throw FileIOException("Дублирующийся ID инвентаря в файле: " + std::to_string(item->getId()));
            }
            tempInventory.push_back(item);
            tempIndex[item->getId()] = item;
            if (item->getId() >= tempNextId) {
                tempNextId = item->getId() + 1;
            }
            if (item->getIsRented()) {
                clientsDirectory[item->getRenterName()] = ClientInfo{
                    item->getRenterName(),
                    item->getRenterPhone(),
                    item->getRenterEmail()
                };
            }
        }
    }

    if (inFile.bad()) {
        throw FileIOException("Системная ошибка чтения потока из файла: " + filename);
    }

    inventory.swap(tempInventory);
    idIndex.swap(tempIndex);
    nextId = tempNextId;

    operationLog.addRecord(QString("База успешно загружена с проверкой целостности: %1 (позиций: %2)")
                           .arg(QString::fromStdString(filename))
                           .arg(inventory.size()));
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