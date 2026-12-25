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

// Holds specific customer sheet data
struct CustomerTariff {
    QString customerName;   // "MTA Standard", "Expeditors"
    double defaultFuelRate = 0.0;
    QVector<int> weightBreaks;  // {100, 1000, 2000, 3000, 5000}
    QVector<ZoneRate> zones;
};

// Holds every line item returned by calculator
struct QuoteResult {
    double appliedCwtRate = 0.0;
    double baseFreightCharge = 0.0;
    double fuelSurcharge = 0.0;
    double accessorialTotal = 0.0;
    double grandTotal = 0.0;
    int billedWeightLbs = 0;
    bool hitMinCharge = false;
    bool hitCapCharge = false;
};