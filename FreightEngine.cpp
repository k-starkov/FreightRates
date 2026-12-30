#include "FreightEngine.h"
#include <algorithm>
#include <cmath>

double FreightEngine::roundCents(double value) {
    return std::round(value * 100.0) / 100.0;
}

int FreightEngine::roundMinutesToNearest15(int minutes) {
    //ex: 27 / 15.0 = 1.8 -> 2 * 15 = 30 minutes
    return static_cast<int>(std::round(minutes / 15.0)) * 15;
}

double FreightEngine::calculateAccessorialCharge(const AccessorialRule &rule, int weightLbs) {
    if (rule.perLbRate > 0.0) {
        return roundCents(std::max(rule.flatOrMinFee, weightLbs * rule.perLbRate));
    }
    return roundCents(rule.flatOrMinFee);
}

double FreightEngine::calculateWaitTimeCharge(const WaitTimeRule &rule, int totalMinutesOnSite) {
    totalMinutesOnSite = roundMinutesToNearest15(totalMinutesOnSite);
    int billableMinutes = totalMinutesOnSite - rule.freeGraceMinutes;

    if (billableMinutes > 0) {
        return roundCents((billableMinutes / 60.0) * rule.hourlyRate);
    }
    return 0.0;
}

CustomerTariff FreightEngine::sampleStandardTariff() {
    CustomerTariff carrierA;
    carrierA.customerName = "Regional LTL Carrier (Default)";
    carrierA.defaultFuelRate = 0.25;
    carrierA.weightBreaks = {100, 1000, 2000, 3000, 5000};
    // sanitized sample data for fallback/testing
    carrierA.zones = {
        {"A", 25.00, {6.00, 5.50, 5.00, 4.50, 4.00}, 250.00},
        {"B", 30.00, {7.00, 6.20, 5.90, 5.20, 4.60}, 300.00},
        {"C", 35.00, {7.50, 6.80, 6.40, 5.70, 5.00}, 330.00},
        {"D", 40.00, {8.00, 7.20, 6.75, 6.00, 5.20}, 360.00},
    };

    carrierA.availableAccessorials = {
        {"Hazmat (Non-Placard)", 20.00, 0.0},
        {"Hazmat (Placard)", 30.00, 0.0},
        {"Trailer", 50.00, 0.0},
        {"OverSize", 50.00, 0.0},
        {"Lift Gate", 50.00, 0.0},
        {"Residential", 20.00, 0.0},
        {"Inside Delivery", 15.00, 0.03}
    };

    return carrierA;
}

CustomerTariff FreightEngine::sampleMileageTariff() {
    CustomerTariff carrierB;
    carrierB.customerName = "Air Cartage Partner (Default)";
    carrierB.defaultFuelRate = 0.22;
    carrierB.weightBreaks = {200, 500, 1000, 2000, 5000};
    carrierB.zones = {
        {"0-25", 20.00, {6.50, 5.40, 5.10, 4.90, 4.10}, 270.00},
        {"26-50", 25.00, {7.80, 7.00, 6.75, 6.25, 4.80}, 325.00},
        {"51-75", 45.00, {10.80, 10.00, 9.60, 8.75, 7.90}, 390.00},
        {"76-100", 55.00, {17.50, 10.50, 10.00, 9.50, 9.00}, 410.00},
    };

    return carrierB;
}

QuoteResult FreightEngine::calculateQuote(
    const CustomerTariff &tariff,
    const ZoneRate &zone,
    int weightLbs,
    double fuelRate,
    double accessorialTotal,
    double waitTimeTotal) {
        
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
    double rawFreightCharge = weightLbs * (result.appliedCwtRate / 100);

    // check if bumping to next weight bracket is cheaper
    int nextIndex = bracketIndex + 1;
    if (nextIndex < tariff.weightBreaks.size() && nextIndex < zone.cwtRates.size()) {
        int nextMinWeight = tariff.weightBreaks[nextIndex];
        double nextBracketCharge = nextMinWeight * (zone.cwtRates[nextIndex] / 100.0);

        if (nextBracketCharge < rawFreightCharge) {
            rawFreightCharge = nextBracketCharge;
            result.billedWeightLbs = nextMinWeight;
            result.appliedCwtRate = zone.cwtRates[nextIndex];
        }
    }

    /*** STEP 3: ***
     * calculate charges (rounded to nearest penny)
     * [apply fuel surcharge to base freight only, then add accessorials] */
    if (rawFreightCharge <= zone.minCharge) {
        result.baseFreightCharge = roundCents(zone.minCharge);
        result.hitMinCharge = true;
    } else if (zone.capCharge > 0.0 && rawFreightCharge >= zone.capCharge) { //in case there's no cap set (<= 0.0)
        result.baseFreightCharge = roundCents(zone.capCharge);
        result.hitCapCharge = true;
    } else {
        result.baseFreightCharge = roundCents(rawFreightCharge);
    }
    result.fuelSurcharge = roundCents(result.baseFreightCharge * fuelRate);
    result.accessorialTotal = roundCents(accessorialTotal);
    result.waitTimeTotal = roundCents(waitTimeTotal);
    result.grandTotal = roundCents(
        result.baseFreightCharge + 
        result.fuelSurcharge + 
        result.accessorialTotal + 
        result.waitTimeTotal
    );

    return result;
}