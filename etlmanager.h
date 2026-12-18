
#ifndef ETLMANAGER_H
#define ETLMANAGER_H

#include "measurement.h"

#include <QVector>
#include <QString>

struct ETLStatistics
{
    int inputRecords = 0;

    int duplicateRecords = 0;

    int missingValues = 0;
    int invalidValues = 0;

    int interpolatedValues = 0;
    int recoveredBinaryValues = 0;

    int removedRecords = 0;

    int outputRecords = 0;

    int healthyRecords = 0;
    int atRiskRecords = 0;
};

struct ETLResult
{
    QVector<Measurement> cleanedMeasurements;

    ETLStatistics statistics;
};

class ETLManager
{
public:
    ETLManager() = default;

    bool extractCsv(
        const QString &filePath,
        QVector<Measurement> &measurements,
        QString *errorMessage = nullptr) const;

    ETLResult transform(
        const QVector<Measurement> &rawMeasurements,
        int intervalMinutes,
        int randomSeed) const;

    bool saveCleanedData(
        const ETLResult &result,
        const QString &filePath,
        QString *errorMessage = nullptr) const;

private:
    static bool isValidNumber(
        double value,
        double minimum,
        double maximum);

    static bool isComplete(
        const Measurement &measurement);

    static QString getSeason(int month);

    static void standardizeMeasurement(
        Measurement &measurement);

    static bool evaluateRisk(
        const Measurement &measurement);
};

#endif // ETLMANAGER_H
