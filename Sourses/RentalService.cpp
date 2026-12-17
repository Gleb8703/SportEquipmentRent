#include "RentalService.h"
#include "Exceptions.h"
//#include "InvalidDataException.h"
#include "WinterCategory.h"
#include "CyclingCategory.h"
#include "WaterCategory.h"
#include <cmath>
#include <algorithm>
#include <ctime>
#include <iomanip>
#include <sstream>

static std::string fmtNum(double val) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2) << val;
    return oss.str();
}

RentalService::RentalService(std::shared_ptr<IEquipmentRepository> eqRepo,
                             std::shared_ptr<IRentalRepository> rRepo,
                             std::shared_ptr<IStateStorage> storage,
                             std::shared_ptr<IReportGenerator> repGen,
                             std::shared_ptr<FileLogWriter> logWriter)
    : equipmentRepo(std::move(eqRepo)),
      rentalRepo(std::move(rRepo)),
      stateStorage(std::move(storage)),
      reportGenerator(std::move(repGen)),
      fileLogWriter(std::move(logWriter)) {
    if (!equipmentRepo || !rentalRepo) {
        throw InvalidDataException("Репозитории не могут быть пустыми.");
    }
}

void RentalService::flushLogs() {
    if (!fileLogWriter) return;
    const auto& entries = logger.getEntries();
    while (flushedLogIndex < entries.size()) {
        fileLogWriter->append(entries[flushedLogIndex].second);
        ++flushedLogIndex;
    }
}

int RentalService::getNextEquipmentId() const {
    return equipmentRepo->getNextId();
}

std::shared_ptr<SportEquipment> RentalService::findEquipment(int id) const {
    return equipmentRepo->findById(id);
}

const std::vector<std::shared_ptr<SportEquipment>>& RentalService::getAllEquipment() const {
    return equipmentRepo->getAll();
}

void RentalService::addEquipment(const std::shared_ptr<SportEquipment>& item) {
    equipmentRepo->add(item);
    logger.log("Добавлен инвентарь: " + item->getFullTitle() +
               " (ID: " + std::to_string(item->getId()) +
               ", залог: " + fmtNum(item->getDeposit()) + " Br)");
    flushLogs();
}

void RentalService::updateEquipment(int id,
                                    const std::string& manufacturer,
                                    const std::string& name,
                                    double hourlyRate,
                                    double deposit,
                                    const std::string& specsStr) {
    auto item = equipmentRepo->findById(id);
    if (!item) {
        throw InvalidDataException("Инвентарь не найден.");
    }

    item->setManufacturer(manufacturer);
    item->setName(name);
    item->setTariff(Tariff(hourlyRate, deposit));
    item->updateSpecs(specsStr);

    logger.log("Обновлён инвентарь ID #" + std::to_string(id) +
               ": " + item->getFullTitle() +
               " (" + fmtNum(item->getHourlyRate()) + " Br/ч, залог " + fmtNum(item->getDeposit()) + " Br)");
    flushLogs();
}

void RentalService::removeEquipment(int id) {
    auto item = equipmentRepo->findById(id);
    if (!item) {
        throw InvalidDataException("Инвентарь с указанным ID не найден.");
    }
    std::string title = item->getFullTitle();
    equipmentRepo->remove(id);

    logger.log("Списан инвентарь: " + title + " (ID: " + std::to_string(id) + ")");
    flushLogs();
}

void RentalService::sortEquipmentByPrice(bool ascending) {
    equipmentRepo->sortByPrice(ascending);
}

int RentalService::estimateElapsedHours(int equipmentId) const {
    auto item = equipmentRepo->findById(equipmentId);
    if (!item || !item->isRented() || item->getRentStartTime() == 0) {
        return 1;
    }
    double diffSec = std::difftime(std::time(nullptr), item->getRentStartTime());
    if (diffSec <= 0.0) return 1;
    return std::max(1, static_cast<int>(std::ceil(diffSec / 3600.0)));
}

void RentalService::rentEquipment(int equipmentId,
                                  const Client& client,
                                  int plannedHours,
                                  double priceMultiplier) {
    auto item = equipmentRepo->findById(equipmentId);
    if (!item) {
        throw InvalidDataException("Инвентарь не найден.");
    }
    if (plannedHours <= 0) {
        throw InvalidDataException("Планируемый срок аренды должен быть больше нуля.");
    }
    if (priceMultiplier <= 0.0) {
        throw InvalidDataException("Коэффициент стоимости должен быть положительным.");
    }

    std::time_t now = std::time(nullptr);
    item->rentOut(client, now);

    double estCost = item->calculateCost(plannedHours) * priceMultiplier;
    Rental rental(equipmentId, item->getFullTitle(), client, item->getTariff(), now, plannedHours);
    rental.setTotalCost(estCost);
    rentalRepo->addRental(rental);

    logger.log("Выдан в прокат: " + item->getFullTitle() +
               " -> Клиент: " + client.getFullName() +
               " (коэфф.: x" + fmtNum(priceMultiplier) +
               ", план " + std::to_string(plannedHours) + " ч. / " + fmtNum(estCost) + " Br)");
    flushLogs();
}

ReturnCalculation RentalService::returnEquipment(int equipmentId,
                                                 int actualHours,
                                                 double priceMultiplier) {
    auto item = equipmentRepo->findById(equipmentId);
    if (!item) {
        throw InvalidDataException("Инвентарь не найден.");
    }
    if (!item->isRented()) {
        throw InvalidDataException("Инвентарь не числится в прокате.");
    }
    if (actualHours <= 0) {
        throw InvalidDataException("Фактическое время аренды должно быть больше нуля.");
    }
    if (priceMultiplier <= 0.0) {
        throw InvalidDataException("Коэффициент стоимости должен быть положительным.");
    }

    Client client = item->getCurrentClient();
    std::string title = item->getFullTitle();
    double cost = item->calculateCost(actualHours) * priceMultiplier;
    double deposit = item->getDeposit();
    double refund = item->getTariff().calculateDepositRefund(cost);
    double extra = item->getTariff().calculateExtraPayment(cost);

    std::time_t startTs = item->getRentStartTime();
    std::time_t endTs = (startTs > 0) ? (startTs + static_cast<std::time_t>(actualHours) * 3600) : std::time(nullptr);

    item->returnItem();
    rentalRepo->completeActiveRental(equipmentId, client.getFullName(), actualHours, cost, endTs);

    logger.log("Возврат: " + title +
               " от " + client.getFullName() +
               " (коэфф.: x" + fmtNum(priceMultiplier) +
               ", факт: " + std::to_string(actualHours) + " ч., аренда: " + fmtNum(cost) +
               " Br, залог: " + fmtNum(deposit) + " Br, к возврату: " + fmtNum(refund) +
               " Br, доплата: " + fmtNum(extra) + " Br)");
    flushLogs();

    return ReturnCalculation(cost, deposit, refund, extra, actualHours);
}

std::vector<std::string> RentalService::getKnownClientNames() const {
    return rentalRepo->getKnownClientNames();
}

Client RentalService::findClient(const std::string& fullName) const {
    return rentalRepo->findClient(fullName);
}

std::vector<Rental> RentalService::getClientHistory(const std::string& clientName) const {
    return rentalRepo->getClientHistory(clientName);
}

const std::vector<Rental>& RentalService::getAllRentals() const {
    return rentalRepo->getAllRentals();
}

void RentalService::recordSystemMessage(const std::string& message) {
    logger.log(message);
    flushLogs();
}

void RentalService::initializeOrLoad() {
    if (!stateStorage) return;

    if (!stateStorage->exists()) {
        equipmentRepo->add(std::make_shared<SportEquipment>(
            1, "Burton", "Сноуборд Custom", Tariff(18.0, 100.0),
            std::make_shared<WinterCategory>(158, "Трасса")));
        equipmentRepo->add(std::make_shared<SportEquipment>(
            2, "Fischer", "Горные лыжи RC4", Tariff(20.0, 120.0),
            std::make_shared<WinterCategory>(175, "Универсал")));
        equipmentRepo->add(std::make_shared<SportEquipment>(
            3, "Merida", "Горный велосипед Big.Seven", Tariff(12.0, 150.0),
            std::make_shared<CyclingCategory>("Алюминий", 29)));
        equipmentRepo->add(std::make_shared<SportEquipment>(
            4, "Gladiator", "SUP-борд Origin 10.6", Tariff(22.0, 140.0),
            std::make_shared<WaterCategory>(true, 120)));

        logger.log("Первый запуск программы: создан стартовый каталог инвентаря.");
        flushLogs();
        stateStorage->save(*equipmentRepo, *rentalRepo);
        return;
    }

    try {
        stateStorage->load(*equipmentRepo, *rentalRepo);
        logger.log("Состояние программы загружено при запуске.");
        flushLogs();
    } catch (const std::exception& e) {
        equipmentRepo->replaceAll({});
        rentalRepo->replaceData({}, {});
        equipmentRepo->add(std::make_shared<SportEquipment>(
            1, "Burton", "Сноуборд Custom", Tariff(18.0, 100.0),
            std::make_shared<WinterCategory>(158, "Трасса")));
        equipmentRepo->add(std::make_shared<SportEquipment>(
            2, "Fischer", "Горные лыжи RC4", Tariff(20.0, 120.0),
            std::make_shared<WinterCategory>(175, "Универсал")));
        equipmentRepo->add(std::make_shared<SportEquipment>(
            3, "Merida", "Горный велосипед Big.Seven", Tariff(12.0, 150.0),
            std::make_shared<CyclingCategory>("Алюминий", 29)));
        equipmentRepo->add(std::make_shared<SportEquipment>(
            4, "Gladiator", "SUP-борд Origin 10.6", Tariff(22.0, 140.0),
            std::make_shared<WaterCategory>(true, 120)));

        logger.log(std::string("Ошибка загрузки состояния, использован стартовый каталог: ") + e.what());
        flushLogs();
    }
}

void RentalService::saveState() {
    if (!stateStorage) return;
    stateStorage->save(*equipmentRepo, *rentalRepo);
    flushLogs();
}

std::string RentalService::createTextReport(const std::string& outputFilePath) {
    if (!reportGenerator) {
        throw InvalidDataException("Генератор отчётов не задан.");
    }
    flushLogs();
    std::string saved = reportGenerator->generateReport(*equipmentRepo, *rentalRepo, logger, outputFilePath);
    logger.log("Сформирован текстовый отчёт: " + saved);
    flushLogs();
    return saved;
}

void RentalService::setEquipmentImage(int id, const std::string& imagePath) {
    auto item = equipmentRepo->findById(id);
    if (!item) {
        throw InvalidDataException("Инвентарь не найден.");
    }
    item->setImagePath(imagePath);
    logger.log("Обновлено фото инвентаря ID #" + std::to_string(id) +
               " (" + item->getFullTitle() + ")");
    flushLogs();
}

void RentalService::updateClient(const std::string& originalFullName,
                               const std::string& newFullName,
                               const std::string& newPhone,
                               const std::string& newEmail) {
    if (!rentalRepo) {
        throw InvalidDataException("Репозиторий аренды не задан.");
    }
    if (newFullName.empty()) {
        throw InvalidDataException("Имя клиента не может быть пустым.");
    }

    Client updated(newFullName, newPhone, newEmail);
    rentalRepo->saveClient(updated);

    logger.log("Обновлены данные клиента: " + updated.getFormattedSummary() +
               (originalFullName != newFullName ? " (было: " + originalFullName + ")" : ""));
    flushLogs();
}