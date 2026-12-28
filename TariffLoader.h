#pragma once

#include <QString>
#include <QVector>
#include "FreightTypes.h"

class TariffLoader {
public:
    static bool loadFromFile(const QString &filePath, CustomerTariff &outTariff);
    static QVector<CustomerTariff> loadAllFromDirectory(const QString &dirPath);
};