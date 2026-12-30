#pragma once

#include <QString>
#include <QVector>
#include "FreightTypes.h"

class TariffLoader {
public:
    static bool loadFromFile(const QString &filePath, CustomerTariff &outTariff);
    static bool saveToFile(const QString &filePath, const CustomerTariff &tariff);
    static QVector<CustomerTariff> loadAllFromDirectory(const QString &dirPath);
};