
#ifndef DATAGENERATOR_H
#define DATAGENERATOR_H

#include "measurement.h"

#include <QVector>
#include <QString>
#include <QStringList>

struct GeneratorSettings
{
    int recordCount = 2000;

    QString plantType = "Tomato";
    QString greenhouse = "All Greenhouses";

    int intervalMinutes = 15;
    int missingDataRate = 3;
    int randomSeed = 42;
};

class DataGenerator
{
public:
    DataGenerator() = default;

    QVector<Measurement> generate(
        const GeneratorSettings &settings) const;

    bool exportCsv(
        const QVector<Measurement> &measurements,
        const QString &filePath,
        QString *errorMessage = nullptr) const;

    static QStringList csvHeaders();

    static QStringList toCsvRow(
        const Measurement &measurement);

private:
    static QString getSeason(int month);

    static QString getGrowthStage(int day);

    static QString formatNumber(double value);
};

#endif // DATAGENERATOR_H
