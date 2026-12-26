#pragma once

#include <QString>
#include <QVector>

// Represents one row from tariff sheet (e.g., Area A or Area D)
struct ZoneRate {
    QString zoneName;       // "A", "D", "0-25"
    double minCharge = 0.0;
    QVector<double> cwtRates;   // cwt = centum weight (rates per 100 lbs)
    double capCharge = 0.0;
};

// Holds accessorial charges
struct AccessorialRule {
    QString name;       // name of accessorial (liftgate/inside/residential)
    double flatOrMinFee = 0.0;  //flat fee
    double perLbRate = 0.0;   // 0.0 for flat-rate, 0.03 for inside
};

// Holds Wait Time charges
struct WaitTimeRule {
    int freeGraceMinutes = 15;
    double hourlyRate = 40.00;
};

// Holds specific customer sheet data
struct CustomerTariff {
    QString customerName;   // "MTA Standard", "Expeditors"
    double defaultFuelRate = 0.0;
    QVector<int> weightBreaks;  // {100, 1000, 2000, 3000, 5000}
    QVector<ZoneRate> zones;
    QVector<AccessorialRule> availableAccessorials;
    WaitTimeRule waitTimeRule;
};

// Holds every line item returned by calculator
struct QuoteResult {
    double appliedCwtRate = 0.0;
    double baseFreightCharge = 0.0;
    double fuelSurcharge = 0.0;
    double accessorialTotal = 0.0;
    double waitTimeTotal = 0.0;
    double grandTotal = 0.0;
    int billedWeightLbs = 0;
    bool hitMinCharge = false;
    bool hitCapCharge = false;
};