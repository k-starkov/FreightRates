#pragma once

#include "FreightTypes.h"

class FreightEngine {
private:
    static double roundCents(double value);
    static int roundMinutesToNearest15(int minutes);

public:
    static CustomerTariff sampleStandardTariff();
    static CustomerTariff sampleMileageTariff();

    static double calculateAccessorialCharge(const AccessorialRule &rule, int weightLbs);
    static double calculateWaitTimeCharge(const WaitTimeRule &rule, int totalMinutesOnSite);

    // quote: takes a (Customer, Zone/Area, weight, fuel s/c, accessorial charges)
    static QuoteResult calculateQuote(
        const CustomerTariff &tariff,
        const ZoneRate &zone,
        int weightLbs,
        double fuelRate,
        double accessorialTotal = 0.0,
        double waitTimeTotal = 0.0
    );
};