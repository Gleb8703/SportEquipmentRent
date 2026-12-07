#include "ReturnCalculation.h"

ReturnCalculation::ReturnCalculation(double rentalCost,
                                     double deposit,
                                     double depositRefund,
                                     double extraPayment,
                                     int actualHours)
    : rentalCost(rentalCost),
      deposit(deposit),
      depositRefund(depositRefund),
      extraPayment(extraPayment),
      actualHours(actualHours) {}