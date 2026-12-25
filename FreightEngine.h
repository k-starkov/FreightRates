#pragma once

#include "FreightTypes.h"

class FreightEngine {
private:
    static double roundCents(double value);

public:
    static CustomerTariff sampleMtaTariff();
    static CustomerTariff sampleExpeditorsTariff();

    // quote: takes a (Customer, Zone/Area, weight, fuel s/c, accessorial charges)
    static QuoteResult calculateQuote(
        const CustomerTariff &tariff,
        const ZoneRate &zone,
        int weightLbs,
        double fuelRate,
        double accessorialTotal = 0.0
    );
};