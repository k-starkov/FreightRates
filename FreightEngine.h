#pragma once

#include "FreightTypes.h"

class FreightEngine {
public:
    static CustomerTariff sampleMtaTariff();

    // quote: takes a (Customer, Zone, weight, fuel s/c, accessorial charges)
    static QuoteResult calculateQuote(
        const CustomerTariff &tariff,
        const ZoneRate &zone,
        int weightLbs,
        double fuelRate,
        double accessorialTotal = 0.0
    );
};