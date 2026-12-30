#include "TariffLoader.h"
#include <QFile>
#include <QDir>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>

bool TariffLoader::loadFromFile(const QString &filePath, CustomerTariff &outTariff) {
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return false;   // file couldn't be opened
    }

    QJsonParseError parseError;
    QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        return false;   // Invalid JSON syntax
    }

    QJsonObject root = doc.object();
    CustomerTariff tariff;
    tariff.customerName = root["customerName"].toString();
    tariff.defaultFuelRate = root["defaultFuelRate"].toDouble();

    // 1. Read weightBreaks array: [100, 1000, 2000, ...]
    QJsonArray breaksArray = root["weightBreaks"].toArray();
    for (const QJsonValue &val : breaksArray) {
        tariff.weightBreaks.append(val.toInt());
    }

    // 2. Read zones array of objects
    QJsonArray zonesArray = root["zones"].toArray();
    for (const QJsonValue &val : zonesArray) {
        QJsonObject zoneObject = val.toObject();
        ZoneRate zone;
        zone.zoneName = zoneObject["zoneName"].toString();
        zone.minCharge = zoneObject["minCharge"].toDouble();
        zone.capCharge = zoneObject["capCharge"].toDouble();

        QJsonArray ratesArray = zoneObject["cwtRates"].toArray();
        for (const QJsonValue & rateVal : ratesArray) {
            zone.cwtRates.append(rateVal.toDouble());
        }
        tariff.zones.append(zone);
    }

    // 3. Read Accessorials array of objects
    QJsonArray accessorialsArray = root["accessorials"].toArray();
    for (const QJsonValue &val : accessorialsArray) {
        QJsonObject accessorialObject = val.toObject();
        AccessorialRule rule;
        rule.name = accessorialObject["name"].toString();
        rule.flatOrMinFee = accessorialObject["flatOrMinFee"].toDouble();
        rule.perLbRate = accessorialObject["perLbRate"].toDouble();
        tariff.availableAccessorials.append(rule);
    }

    // 4. Read nested waitTime object
    if (root.contains("waitTime") && root["waitTime"].isObject()) {
        QJsonObject waitTimeObject = root["waitTime"].toObject();
        tariff.waitTimeRule.freeGraceMinutes = waitTimeObject["freeGraceMinutes"].toInt(15);
        tariff.waitTimeRule.hourlyRate = waitTimeObject["hourlyRate"].toDouble(40.0);
    }

    tariff.sourceFilePath = filePath;
    outTariff = tariff;
    return true;
}

bool TariffLoader::saveToFile(const QString &filePath, const CustomerTariff &tariff) {
    QJsonObject root;
    root["customerName"] = tariff.customerName;
    root["defaultFuelRate"] = tariff.defaultFuelRate;

    // 1. Pack weightBreaks array
    QJsonArray breaksArray;
    for (int wb : tariff.weightBreaks) {
        breaksArray.append(wb);
    }
    root["weightBreaks"] = breaksArray;

    // 2. Pack zones array of objects
    QJsonArray zonesArray;
    for (const ZoneRate &zone : tariff.zones) {
        QJsonObject zoneObject;
        zoneObject["zoneName"] = zone.zoneName;
        zoneObject["minCharge"] = zone.minCharge;
        zoneObject["capCharge"] = zone.capCharge;

        QJsonArray ratesArray;
        for (double rate : zone.cwtRates) {
            ratesArray.append(rate);
        }
        zoneObject["cwtRates"] = ratesArray;
        zonesArray.append(zoneObject);
    }
    root["zones"] = zonesArray;

    // 3. Pack accessorials array of objects
    QJsonArray accessorialArray;
    for (const AccessorialRule &rule : tariff.availableAccessorials) {
        QJsonObject accessorialObject;
        accessorialObject["name"] = rule.name;
        accessorialObject["flatOrMinFee"] = rule.flatOrMinFee;
        accessorialObject["perLbRate"] = rule.perLbRate;
        accessorialArray.append(accessorialObject);
    }
    root["accessorials"] = accessorialArray;

    // 4. Pack waitTime object
    QJsonObject waitTimeObject;
    waitTimeObject["freeGraceMinutes"] = tariff.waitTimeRule.freeGraceMinutes;
    waitTimeObject["hourlyRate"] = tariff.waitTimeRule.hourlyRate;
    root["waitTime"] = waitTimeObject;

    // 5. Write formatted JSON to disk
    QFile file(filePath);
    // | bitwise OR Combines three distinct mode flags into a single setting for file.open(...)
    // WriteOnly:   Opens the file so you can write data to it (creates file if it doesn't exist yet)
    // Text:        Translates newline chars (\n) to OS native line endings (\r\n on Windows, etc...) so JSON opens cleanly in Notepad etc...
    // Truncate:    Wipes any exisiting content inside the file to 0 bytes before writing.
    //              Otherwise if the new file is shorter than old file, any leftover characters from old file
    //              would remain at the bottom & corrupt the JSON.
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) {
        return false;
    }

    QJsonDocument doc(root);
    file.write(doc.toJson(QJsonDocument::Indented));
    return true;
}

QVector<CustomerTariff> TariffLoader::loadAllFromDirectory(const QString &dirPath) {
    QVector<CustomerTariff> loaded;
    QDir dir(dirPath);

    if (!dir.exists()) {
        return loaded;
    }

    QFileInfoList jsonFiles = dir.entryInfoList({"*.json"}, QDir::Files, QDir::Name);
    for (const QFileInfo &info : jsonFiles) {
        CustomerTariff tariff;
        if (loadFromFile(info.absoluteFilePath(), tariff)) {
            loaded.append(tariff);
        }
    }

    return loaded;
}