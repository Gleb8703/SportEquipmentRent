#ifndef TARIFF_H
#define TARIFF_H

class Tariff {
private:
    double hourlyRate;
    double deposit;

public:
    explicit Tariff(double hourlyRate = 10.0, double deposit = 0.0);

    double getHourlyRate() const { return hourlyRate; }
    double getDeposit() const { return deposit; }

    void setHourlyRate(double rate);
    void setDeposit(double depositAmount);

    double calculateCost(int hours, double categoryMultiplier = 1.0) const;
    double calculateDepositRefund(double rentalCost) const;
    double calculateExtraPayment(double rentalCost) const;

    bool operator<(const Tariff& other) const;
};

#endif // TARIFF_H