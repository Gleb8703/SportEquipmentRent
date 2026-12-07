#include "Tariff.h"
//#include "InvalidDataException.h"
#include "Exceptions.h"

Tariff::Tariff(double hourlyRate, double deposit) {
    setHourlyRate(hourlyRate);
    setDeposit(deposit);
}

void Tariff::setHourlyRate(double rate) {
    if (rate <= 0.0) {
        throw InvalidDataException("Почасовой тариф должен быть больше нуля.");
    }
    hourlyRate = rate;
}

void Tariff::setDeposit(double depositAmount) {
    if (depositAmount < 0.0) {
        throw InvalidDataException("Залог не может быть отрицательным.");
    }
    deposit = depositAmount;
}

double Tariff::calculateCost(int hours, double categoryMultiplier) const {
    if (hours <= 0) {
        throw InvalidDataException("Количество часов аренды должно быть положительным.");
    }
    if (categoryMultiplier <= 0.0) {
        throw InvalidDataException("Коэффициент тарифа должен быть положительным.");
    }
    return hourlyRate * static_cast<double>(hours) * categoryMultiplier;
}

double Tariff::calculateDepositRefund(double rentalCost) const {
    return (deposit >= rentalCost) ? (deposit - rentalCost) : 0.0;
}

double Tariff::calculateExtraPayment(double rentalCost) const {
    return (rentalCost > deposit) ? (rentalCost - deposit) : 0.0;
}

bool Tariff::operator<(const Tariff& other) const {
    return hourlyRate < other.hourlyRate;
}