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

    outTariff = tariff;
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