#include <QtTest>
#include "../FreightEngine.h"
#include "../TariffLoader.h"
#include <QTemporaryDir>
#include <QFile>

class FreightTests : public QObject {
    Q_OBJECT

private slots:
    void testMinimumCharge() {
        CustomerTariff carrierA = FreightEngine::sampleStandardTariff();
        // Area A (index 0): 50 lbs * $0.0600 = $3.00 -> should clamp up to $25.00 min
        QuoteResult res = FreightEngine::calculateQuote(carrierA, carrierA.zones[0], 50, 0.25);

        QCOMPARE(res.baseFreightCharge, 25.00);
        QCOMPARE(res.fuelSurcharge, 6.25);   // 25.00 * 0.25
        QCOMPARE(res.grandTotal, 31.25);
    }

    void testDeficitWeightAreaB() {
        CustomerTariff carrierA = FreightEngine::sampleStandardTariff();
        // Area B (index 1): 1,950 lbs should bump to 2,000 lbs @ $5.90 = $118.00
        QuoteResult res = FreightEngine::calculateQuote(carrierA, carrierA.zones[1], 1950, 0.25);

        QCOMPARE(res.billedWeightLbs, 2000);
        QCOMPARE(res.baseFreightCharge, 118.00);
    }

    void testCapChargeAreaC() {
        CustomerTariff carrierA = FreightEngine::sampleStandardTariff();
        // Area C (index 2): 6,641 lbs * $0.0500 = $332.05 should clamp down to $330.00 cap rate
        QuoteResult res = FreightEngine::calculateQuote(carrierA, carrierA.zones[2], 6641, 0.25);

        QCOMPARE(res.baseFreightCharge, 330.00);
        QCOMPARE(res.fuelSurcharge, 82.50);     // 330.00 * 0.25
        QCOMPARE(res.grandTotal, 412.50);
    }

    void testExactSpreadsheetCaseAreaD() {
        CustomerTariff carrierA = FreightEngine::sampleStandardTariff();
        // Area D (index 3): 5,000 lbs @ $5.20 = $260.00, Fuel (25%) = $65.00, Total = $325.00
        QuoteResult res = FreightEngine::calculateQuote(carrierA, carrierA.zones[3], 5000, 0.25);

        QCOMPARE(res.baseFreightCharge, 260.00);
        QCOMPARE(res.fuelSurcharge, 65.00);
        QCOMPARE(res.grandTotal, 325.00);
    }

    void testAlternateCustomer() {
        CustomerTariff carrierB = FreightEngine::sampleMileageTariff();
        // Area 26-50 (index 1): 5,136 lbs @ $4.80 = $246.53, Fuel (22%) = $54.24, Total = $300.77
        QuoteResult res = FreightEngine::calculateQuote(carrierB, carrierB.zones[1], 5136, 0.22);

        QCOMPARE(res.baseFreightCharge, 246.53);
        QCOMPARE(res.fuelSurcharge, 54.24);
        QCOMPARE(res.grandTotal, 300.77);
    }

    void testInsideDeliveryPerLb() {
        AccessorialRule inside = {"Inside Delivery", 15.00, 0.03};
        // 200 lbs * $0.03 = $6.00 -> clamps up to $15.00 min
        QCOMPARE(FreightEngine::calculateAccessorialCharge(inside, 200), 15.00);
        // 1000 lbs * $0.03 = $30.00 -> exceeds $15.00 min
        QCOMPARE(FreightEngine::calculateAccessorialCharge(inside, 1000), 30.00);
    }

    void testWaitTimeWithGraceAndRounding() {
        WaitTimeRule carrierAWait = {15, 40.00}; // 15 min free, $40/hr
        // 27 mins rounds to 30 mins -> minus 15 free = 15 billable mins -> $10.00
        QCOMPARE(FreightEngine::calculateWaitTimeCharge(carrierAWait, 27), 10.00);
        // 10 mins rounds to 15 mins -> minus 15 free = 0 billable mins -> $0.00
        QCOMPARE(FreightEngine::calculateWaitTimeCharge(carrierAWait, 10), 0.00);
    }

    
    /********************************************
    *           Testing JSON Parsing
    *********************************************/
    void testLoadValidTariffJson() {
        QTemporaryDir tempDir;
        QVERIFY(tempDir.isValid());

        QString jsonPath = tempDir.filePath("valid_customer.json");
        QFile file(jsonPath);
        QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Text));
        
        // NOTE:    (R"({...})")     means Raw String Literal
        // Allows you to write multi-line JSON with double quotes ("customerName") directly in C++ (C++11)
        // without having to escape every single quote as \"customerName\"
        file.write(R"({
            "customerName": "Test Logistics",
            "defaultFuelRate": 0.25,
            "weightBreaks": [100, 1000],
            "zones": [
                { "zoneName": "Z1", "minCharge": 30.0, "cwtRates": [6.0, 5.0], "capCharge": 200.0 }
            ],
            "accessorials": [
                { "name": "Lift Gate", "flatOrMinFee": 50.0, "perLbRate": 0.0 }
            ],
            "waitTime": { "freeGraceMinutes": 20, "hourlyRate": 45.0 }
        })");
        file.close();

        CustomerTariff loaded;
        QVERIFY(TariffLoader::loadFromFile(jsonPath, loaded));
        QCOMPARE(loaded.customerName, QString("Test Logistics"));
        QCOMPARE(loaded.defaultFuelRate, 0.25);
        QCOMPARE(loaded.zones.size(), 1);
        QCOMPARE(loaded.zones[0].zoneName, QString("Z1"));
        QCOMPARE(loaded.availableAccessorials.size(), 1);
        QCOMPARE(loaded.waitTimeRule.freeGraceMinutes, 20);
        QCOMPARE(loaded.waitTimeRule.hourlyRate, 45.0);
    }

    void testRejectMalformedJson() {
        QTemporaryDir tempDir;
        QString badPath = tempDir.filePath("broken.json");
        QFile file(badPath);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("{ invalid json missing closing brace ");
        file.close();

        CustomerTariff loaded;
        QCOMPARE(TariffLoader::loadFromFile(badPath, loaded), false);
        QCOMPARE(TariffLoader::loadFromFile(tempDir.filePath("does_not_exist.json"), loaded), false);
    }

    void testLoadAllFromDirectory() {
        QTemporaryDir tempDir;

        // Write 1 valid JSON and 1 non-JSON text file to make sure .txt files are ignored
        QFile validFile(tempDir.filePath("alpha.json"));
        QVERIFY(validFile.open(QIODevice::WriteOnly));
        validFile.write(R"({ "customerName": "Alpha Freight", "defaultFuelRate": 0.20, "weightBreaks": [100], "zones": [] })");
        validFile.close();

        QFile ignoredTxt(tempDir.filePath("notes.txt"));
        QVERIFY(ignoredTxt.open(QIODevice::WriteOnly));
        ignoredTxt.write("ignore me");
        ignoredTxt.close();

        QVector<CustomerTariff> list = TariffLoader::loadAllFromDirectory(tempDir.path());
        QCOMPARE(list.size(), 1);
        QCOMPARE(list[0].customerName, QString("Alpha Freight"));
    }

    void testSaveAndReloadTariffJson() {
        QTemporaryDir tempDir;
        QVERIFY(tempDir.isValid());

        CustomerTariff original = FreightEngine::sampleStandardTariff();
        original.defaultFuelRate = 0.31; // Modify a value to verify it persists

        QString savePath = tempDir.filePath("saved_tariff.json");
        QVERIFY(TariffLoader::saveToFile(savePath, original));

        CustomerTariff reloaded;
        QVERIFY(TariffLoader::loadFromFile(savePath, reloaded));
        QCOMPARE(reloaded.customerName, original.customerName);
        QCOMPARE(reloaded.defaultFuelRate, 0.31);
        QCOMPARE(reloaded.zones.size(), original.zones.size());
    }

};

// Generates a standalone main() that runs all private slots above
QTEST_APPLESS_MAIN(FreightTests)
#include "test_freight.moc"