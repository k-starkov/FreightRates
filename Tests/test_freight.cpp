#include <QtTest>
#include "../FreightEngine.h"

class FreightTests : public QObject {
    Q_OBJECT

private slots:
    void testMinimumCharge() {
        CustomerTariff mta = FreightEngine::sampleMtaTariff();
        // Area A (index 0): 50 lbs * $0.0587 = $2.94 -> should clamp up to $25.00 min
        QuoteResult res = FreightEngine::calculateQuote(mta, mta.zones[0], 50, 0.28);

        QCOMPARE(res.baseFreightCharge, 25.00);
        QCOMPARE(res.fuelSurcharge, 7.00);   // 25.00 * 0.28
        QCOMPARE(res.grandTotal, 32.00);
    }

    void testDeficitWeightAreaB() {
        CustomerTariff mta = FreightEngine::sampleMtaTariff();
        // Area B (index 1): 1,950 lbs should bump to 2,000 lbs @ $5.94 = $118.80
        QuoteResult res = FreightEngine::calculateQuote(mta, mta.zones[1], 1950, 0.28);

        QCOMPARE(res.billedWeightLbs, 2000);
        QCOMPARE(res.baseFreightCharge, 118.80);
    }

    void testCapChargeAreaC() {
        CustomerTariff mta = FreightEngine::sampleMtaTariff();
        // Area C (index 2): 6,641 lbs * $0.0500 = $332.05 should clamp down to $332.00 cap rate
        QuoteResult res = FreightEngine::calculateQuote(mta, mta.zones[2], 6641, 0.28);

        QCOMPARE(res.baseFreightCharge, 332.00);
        QCOMPARE(res.fuelSurcharge, 92.96);     // 332.00 * 0.28
        QCOMPARE(res.grandTotal, 424.96);
    }

    void testExactSpreadsheetCaseAreaD() {
        CustomerTariff mta = FreightEngine::sampleMtaTariff();
        // Area D (index 3): 5,000 lbs @ $5.15 = $257.50, Fuel (28%) = $72.10, Total = $329.60
        QuoteResult res = FreightEngine::calculateQuote(mta, mta.zones[3], 5000, 0.28);

        QCOMPARE(res.baseFreightCharge, 257.50);
        QCOMPARE(res.fuelSurcharge, 72.10);
        QCOMPARE(res.grandTotal, 329.60);
    }

    void testAlternateCustomer() {
        CustomerTariff exp = FreightEngine::sampleExpeditorsTariff();
        // Area 26-50 (index 1): 5,136 lbs @ $4.83 = $248.07, Fuel (24%) = $59.54, Total = $307.61
        QuoteResult res = FreightEngine::calculateQuote(exp, exp.zones[1], 5136, 0.24);

        QCOMPARE(res.baseFreightCharge, 248.07);
        QCOMPARE(res.fuelSurcharge, 59.54);
        QCOMPARE(res.grandTotal, 307.61);
    }

    void testInsideDeliveryPerLb() {
    AccessorialRule inside = {"Inside Delivery", 15.00, 0.03};
    // 200 lbs * $0.03 = $6.00 -> clamps up to $15.00 min
    QCOMPARE(FreightEngine::calculateAccessorialCharge(inside, 200), 15.00);
    // 1000 lbs * $0.03 = $30.00 -> exceeds $15.00 min
    QCOMPARE(FreightEngine::calculateAccessorialCharge(inside, 1000), 30.00);
    }

    void testWaitTimeWithGraceAndRounding() {
        WaitTimeRule mtaWait = {15, 40.00}; // 15 min free, $40/hr
        // 27 mins rounds to 30 mins -> minus 15 free = 15 billable mins -> $10.00
        QCOMPARE(FreightEngine::calculateWaitTimeCharge(mtaWait, 27), 10.00);
        // 10 mins rounds to 15 mins -> minus 15 free = 0 billable mins -> $0.00
        QCOMPARE(FreightEngine::calculateWaitTimeCharge(mtaWait, 10), 0.00);
    }

};

// Generates a standalone main() that runs all private slots above
QTEST_APPLESS_MAIN(FreightTests)
#include "test_freight.moc"