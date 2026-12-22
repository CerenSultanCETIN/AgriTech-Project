#ifndef KDDMANAGER_H
#define KDDMANAGER_H

#include <QString>
#include <QStringList>
#include <QVector>
#include <opencv2/core.hpp>

#include "measurement.h"

struct KDDSettings
{
    double trainingRatio = 0.80;
    int randomSeed = 42;
};

struct KDDStatistics
{
    int inputRecords = 0;
    int validRecords = 0;
    int rejectedRecords = 0;

    int featureCount = 0;

    int healthyRecords = 0;
    int atRiskRecords = 0;

    int trainingRecords = 0;
    int testingRecords = 0;

    int trainingHealthyRecords = 0;
    int trainingAtRiskRecords = 0;

    int testingHealthyRecords = 0;
    int testingAtRiskRecords = 0;

    int totalSimulationGroups = 0;
    int trainingSimulationGroups = 0;
    int testingSimulationGroups = 0;

    double actualTrainingRatio = 0.0;
    double actualTestingRatio = 0.0;
};

struct KDDDataset
{
    cv::Mat features;
    cv::Mat labels;

    QStringList featureNames;
    QStringList stationIds;
};

struct NormalizationParameters
{
    cv::Mat minimumValues;
    cv::Mat maximumValues;
};

struct KDDResult
{
    KDDDataset completeDataset;
    KDDDataset trainingDataset;
    KDDDataset testingDataset;

    cv::Mat normalizedTrainingFeatures;
    cv::Mat normalizedTestingFeatures;

    NormalizationParameters normalization;

    KDDStatistics statistics;

    bool success = false;

    QString errorMessage;
};

class KDDManager
{
public:

    KDDManager();

    static QStringList featureNames();

    static int featureCount();

    static int encodeRisk(const QString &risk);

    bool selectDataset(
        const QVector<Measurement> &measurements,
        KDDDataset &dataset,
        KDDStatistics &statistics,
        QString *errorMessage = nullptr
        ) const;

    static bool extractFeatures(
        const Measurement &measurement,
        cv::Mat &features
        );

    bool splitDataset(
        const KDDDataset &completeDataset,
        const KDDSettings &settings,
        KDDDataset &trainingDataset,
        KDDDataset &testingDataset,
        KDDStatistics &statistics,
        QString *errorMessage = nullptr
        ) const;

    bool fitNormalization(
        const KDDDataset &trainingDataset,
        NormalizationParameters &parameters,
        QString *errorMessage = nullptr
        ) const;

    bool normalizeFeatures(
        const cv::Mat &features,
        const NormalizationParameters &parameters,
        cv::Mat &normalizedFeatures,
        QString *errorMessage = nullptr
        ) const;

    bool validateNormalization(
        const KDDResult &result,
        QString *errorMessage = nullptr
        ) const;

    bool validateKDDResult(
        const KDDResult &result,
        QString *errorMessage = nullptr
        ) const;

    bool validateSplitReproducibility(
        const KDDDataset &completeDataset,
        const KDDSettings &settings,
        QString *errorMessage = nullptr
        ) const;

    bool validateDataLeakage(
        const KDDResult &result,
        QString *errorMessage = nullptr
        ) const;


private:

    static bool isValidNumber(
        double value,
        double minimum,
        double maximum
        );

    static int encodeTimeOfDay(
        const QString &timeOfDay
        );

    static int encodeSeason(
        const QString &season
        );

    static int encodePlantType(
        const QString &plantType
        );

    static QString extractSimulationId(
        const QString &stationId
        );

    static bool requiresNormalization(
        int featureIndex
        );
};

#endif // KDDMANAGER_H
