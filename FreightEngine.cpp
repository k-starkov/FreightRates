#include "FreightEngine.h"
#include <algorithm>

CustomerTariff FreightEngine::sampleMtaTariff() {
    CustomerTariff mta;
    mta.customerName = "MTA Standard";
    mta.defaultFuelRate = 0.28;
    mta.weightBreaks = {100, 1000, 2000, 3000, 5000};

    // some real, hardcoded data from spreadsheet for testing
    mta.zones = {
        {"A", 25.00, {5.87, 5.53, 5.35, 4.70, 4.18}, 285.00},
        {"B", 30.00, {6.70, 6.22, 5.94, 5.17, 4.54}, 310.00},
        {"C", 35.00, {7.38, 6.94, 6.63, 5.70, 5.00}, 332.00},
        {"D", 40.00, {7.64, 7.20, 6.75, 6.09, 5.15}, 354.00},
    };

    return mta;
}

QuoteResult FreightEngine::calculateQuote(
    const CustomerTariff &tariff,
    const ZoneRate &zone,
    int weightLbs,
    double fuelRate,
    double accessorialTotal) {
        
    QuoteResult result;

    // safety check: in case a zone has no rates loaded yet
    if (tariff.weightBreaks.isEmpty() || zone.cwtRates.isEmpty()) {
        return result;
    }

    /*** STEP 1: find the right weight bracket index (default to 0 for < 100 lbs) ***/
    int bracketIndex = 0;
    for (int i = 0; i < tariff.weightBreaks.size(); ++i){
        if (weightLbs >= tariff.weightBreaks[i]) {
            bracketIndex = i;
        }
    }

    // don't read past end of cwtRates (out of bounds check)
    if (bracketIndex >= zone.cwtRates.size()) {
        bracketIndex = zone.cwtRates.size() - 1;
    }

    /*** STEP 2: deficit weight check & clamping ***/
    result.billedWeightLbs = weightLbs;
    result.appliedCwtRate = zone.cwtRates[bracketIndex];
    double rawFreight = weightLbs * (result.appliedCwtRate / 100);

    // check if bumping to next weight bracket is cheaper
    int nextIndex = bracketIndex + 1;
    if (nextIndex < tariff.weightBreaks.size() && nextIndex < zone.cwtRates.size()) {
        int nextMinWeight = tariff.weightBreaks[nextIndex];
        double nextBracketCharge = nextMinWeight * (zone.cwtRates[nextIndex] / 100.0);

        if (nextBracketCharge < rawFreight) {
            rawFreight = nextBracketCharge;
            result.billedWeightLbs = nextMinWeight;
            result.appliedCwtRate = zone.cwtRates[nextIndex];
        }
    }

    result.baseFreightCharge = std::clamp(rawFreight, zone.minCharge, zone.capCharge);

    /*** STEP 3: apply fuel surcharge to base freight only, then add accessorials ***/
    result.fuelSurcharge = result.baseFreightCharge * fuelRate;
    result.accessorialTotal = accessorialTotal;
    result.grandTotal = result.baseFreightCharge + result.fuelSurcharge + result.accessorialTotal;

    return result;
}