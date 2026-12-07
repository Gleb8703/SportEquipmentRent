#ifndef RETURNCALCULATION_H
#define RETURNCALCULATION_H

class ReturnCalculation {
private:
    double rentalCost;
    double deposit;
    double depositRefund;
    double extraPayment;
    int actualHours;

public:
    ReturnCalculation(double rentalCost,
                      double deposit,
                      double depositRefund,
                      double extraPayment,
                      int actualHours);

    double getRentalCost() const { return rentalCost; }
    double getDeposit() const { return deposit; }
    double getDepositRefund() const { return depositRefund; }
    double getExtraPayment() const { return extraPayment; }
    int getActualHours() const { return actualHours; }

    bool requiresExtraPayment() const { return extraPayment > 0.0; }
};

#endif // RETURNCALCULATION_H