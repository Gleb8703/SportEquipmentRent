#include "Rental.h"
//#include "InvalidDataException.h"
#include "Exceptions.h"
#include <ctime>

std::string Rental::formatDateTime(std::time_t ts) {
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

Rental::Rental(int equipmentId,
               const std::string& equipmentTitle,
               const Client& client,
               const Tariff& tariff,
               std::time_t startTimestamp,
               int plannedHours)
    : equipmentId(equipmentId),
      equipmentTitle(equipmentTitle),
      client(client),
      tariff(tariff),
      startTimestamp(startTimestamp),
      endTimestamp(0),
      hours(plannedHours),
      totalCost(tariff.calculateCost(plannedHours, 1.0)),
      completed(false) {
    if (plannedHours <= 0) {
        throw InvalidDataException("Планируемый срок аренды должен быть больше нуля.");
    }
}

Rental::Rental(int equipmentId,
               const std::string& equipmentTitle,
               const Client& client,
               const Tariff& tariff,
               std::time_t startTimestamp,
               std::time_t endTimestamp,
               int hours,
               double totalCost,
               bool completed)
    : equipmentId(equipmentId),
      equipmentTitle(equipmentTitle),
      client(client),
      tariff(tariff),
      startTimestamp(startTimestamp),
      endTimestamp(endTimestamp),
      hours(hours),
      totalCost(totalCost),
      completed(completed) {}

std::string Rental::getFormattedStart() const {
    return formatDateTime(startTimestamp);
}

std::string Rental::getFormattedEnd() const {
    if (!completed) return "В процессе";
    return formatDateTime(endTimestamp);
}

ReturnCalculation Rental::completeRental(int actualHours, std::time_t actualEndTime) {
    if (actualHours <= 0) {
        throw InvalidDataException("Фактическое время аренды должно быть больше нуля.");
    }
    double cost = tariff.calculateCost(actualHours, 1.0);
    double refund = tariff.calculateDepositRefund(cost);
    double extra = tariff.calculateExtraPayment(cost);

    hours = actualHours;
    totalCost = cost;
    endTimestamp = (actualEndTime > 0) ? actualEndTime : std::time(nullptr);
    completed = true;

    return ReturnCalculation(cost, tariff.getDeposit(), refund, extra, actualHours);
}