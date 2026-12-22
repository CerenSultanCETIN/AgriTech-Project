
#include "kddmanager.h"

#include <cmath>
#include <QSet>
#include <QMap>
#include <QRegularExpression>
#include <QtGlobal>
#include <algorithm>
#include <limits>
#include <random>
#include <cmath>
#include <QHash>
#include <QByteArray>
#include <QDataStream>
#include <QIODevice>
#include <QDebug>



// =====================================================
// Constructor
// =====================================================

KDDManager::KDDManager()
{
}

// =====================================================
// Feature Names
// =====================================================

QStringList KDDManager::featureNames()
{
    return QStringList()
           << "Air Temperature"
           << "Air Humidity"
           << "Soil Moisture"
           << "Soil Temperature"
           << "Soil pH"
           << "Light Intensity"
           << "Leaf Wetness"
           << "Temperature Difference"
           << "Time of Day"
           << "Season Spring"
           << "Season Summer"
           << "Season Autumn"
           << "Season Winter"
           << "Plant Tomato"
           << "Plant Cucumber"
           << "Plant Pepper";
}

// =====================================================
// Feature Count
// =====================================================

int KDDManager::featureCount()
{
    return featureNames().size();
}

// =====================================================
// Numeric Validation
// =====================================================

bool KDDManager::isValidNumber(
    double value,
    double minimum,
    double maximum)
{
    return std::isfinite(value) &&
           value >= minimum &&
           value <= maximum;
}

// =====================================================
// Risk Encoding
// =====================================================

int KDDManager::encodeRisk(
    const QString &risk)
{
    if (risk == "Healthy")
        return 0;

    if (risk == "At Risk")
        return 1;

    return -1;
}

// =====================================================
// Time of Day Encoding
// =====================================================

int KDDManager::encodeTimeOfDay(
    const QString &timeOfDay)
{
    if (timeOfDay == "Night")
        return 0;

    if (timeOfDay == "Day")
        return 1;

    return -1;
}

// =====================================================
// Season Encoding
// =====================================================

int KDDManager::encodeSeason(
    const QString &season)
{
    if (season == "Spring")
        return 0;

    if (season == "Summer")
        return 1;

    if (season == "Autumn")
        return 2;

    if (season == "Winter")
        return 3;

    return -1;
}

// =====================================================
// Plant Type Encoding
// =====================================================

int KDDManager::encodePlantType(
    const QString &plantType)
{
    if (plantType == "Tomato")
        return 0;

    if (plantType == "Cucumber")
        return 1;

    if (plantType == "Pepper")
        return 2;

    return -1;
}

// =====================================================
// Feature Extraction
// =====================================================

bool KDDManager::extractFeatures(
    const Measurement &measurement,
    cv::Mat &features)
{
    features.release();

    // Validate numeric measurements.

    if (!isValidNumber(
            measurement.airTemperature, -50.0, 70.0) ||

        !isValidNumber(
            measurement.airHumidity, 0.0, 100.0) ||

        !isValidNumber(
            measurement.soilMoisture, 0.0, 100.0) ||

        !isValidNumber(
            measurement.soilTemperature, -30.0, 70.0) ||

        !isValidNumber(
            measurement.soilPh, 0.0, 14.0) ||

        !isValidNumber(
            measurement.lightIntensity, 0.0, 200000.0))
    {
        return false;
    }

    // Validate binary measurement.

    if (measurement.leafWetness != 0 &&
        measurement.leafWetness != 1)
    {
        return false;
    }

    // Encode categorical attributes.

    const int timeOfDay =
        encodeTimeOfDay(measurement.timeOfDay);

    const int season =
        encodeSeason(measurement.season);

    const int plantType =
        encodePlantType(measurement.plantType);

    if (timeOfDay < 0 ||
        season < 0 ||
        plantType < 0)
    {
        return false;
    }

    // Calculate derived attribute.

    const double temperatureDifference =
        measurement.airTemperature -
        measurement.soilTemperature;

    // Create feature matrix.

    features = cv::Mat::zeros(
        1,
        featureCount(),
        CV_32F);

    // Numeric features.

    features.at<float>(0, 0) =
        static_cast<float>(
            measurement.airTemperature);

    features.at<float>(0, 1) =
        static_cast<float>(
            measurement.airHumidity);

    features.at<float>(0, 2) =
        static_cast<float>(
            measurement.soilMoisture);

    features.at<float>(0, 3) =
        static_cast<float>(
            measurement.soilTemperature);

    features.at<float>(0, 4) =
        static_cast<float>(
            measurement.soilPh);

    features.at<float>(0, 5) =
        static_cast<float>(
            measurement.lightIntensity);

    // Binary feature.

    features.at<float>(0, 6) =
        static_cast<float>(
            measurement.leafWetness);

    // Derived feature.

    features.at<float>(0, 7) =
        static_cast<float>(
            temperatureDifference);

    // Time of day.

    features.at<float>(0, 8) =
        static_cast<float>(timeOfDay);

    // Season one-hot encoding.

    features.at<float>(
        0,
        9 + season) = 1.0f;

    // Plant type one-hot encoding.

    features.at<float>(
        0,
        13 + plantType) = 1.0f;

    return true;
}

// =====================================================
// Dataset Selection
// =====================================================

bool KDDManager::selectDataset(
    const QVector<Measurement> &measurements,
    KDDDataset &dataset,
    KDDStatistics &statistics,
    QString *errorMessage) const
{
    dataset = KDDDataset();

    statistics = KDDStatistics();

    if (errorMessage)
        errorMessage->clear();

    statistics.inputRecords =
        measurements.size();

    statistics.featureCount =
        featureCount();

    dataset.featureNames =
        featureNames();

    if (measurements.isEmpty())
    {
        if (errorMessage)
        {
            *errorMessage =
                "No stored measurements available.";
        }

        return false;
    }

    QSet<QString> measurementKeys;

    for (const Measurement &measurement :
         measurements)
    {
        // Validate measurement identity.

        if (!measurement.timestamp.isValid() ||
            measurement.stationId.trimmed().isEmpty())
        {
            ++statistics.rejectedRecords;

            continue;
        }

        // Check duplicate measurements.

        const QString measurementKey =
            measurement.stationId +
            "|" +
            QString::number(
                measurement.timestamp.toMSecsSinceEpoch());

        if (measurementKeys.contains(measurementKey))
        {
            ++statistics.rejectedRecords;

            continue;
        }

        // Validate target class.

        const int label =
            encodeRisk(measurement.risk);

        if (label < 0)
        {
            ++statistics.rejectedRecords;

            continue;
        }

        // Extract model features.

        cv::Mat featureRow;

        if (!extractFeatures(
                measurement,
                featureRow))
        {
            ++statistics.rejectedRecords;

            continue;
        }

        // Add validated measurement.

        dataset.features.push_back(featureRow);

        cv::Mat labelRow =
            (cv::Mat_<int>(1, 1) << label);

        dataset.labels.push_back(labelRow);

        dataset.stationIds.append(
            measurement.stationId);

        measurementKeys.insert(
            measurementKey);

        ++statistics.validRecords;

        if (label == 0)
        {
            ++statistics.healthyRecords;
        }
        else
        {
            ++statistics.atRiskRecords;
        }
    }

    // Validate selected dataset.

    if (statistics.validRecords == 0)
    {
        if (errorMessage)
        {
            *errorMessage =
                "No valid measurements remain "
                "after feature extraction.";
        }

        return false;
    }

    if (dataset.features.rows !=
            statistics.validRecords ||

            dataset.labels.rows !=
            statistics.validRecords ||

            dataset.stationIds.size() !=
            statistics.validRecords ||

            dataset.features.cols !=
            featureCount() ||

            dataset.labels.cols != 1 ||

            dataset.features.type() != CV_32F ||

            dataset.labels.type() != CV_32S ||

            statistics.inputRecords !=
            statistics.validRecords +
                statistics.rejectedRecords ||

            statistics.validRecords !=
            statistics.healthyRecords +
                statistics.atRiskRecords)
    {
        if (errorMessage)
        {
            *errorMessage =
                "KDD dataset consistency check failed.";
        }

        return false;
    }

    return true;
}


QString KDDManager::extractSimulationId(
    const QString &stationId)
{
    const QString simulationId =
        stationId.section('_', -1);

    static const QRegularExpression expression(
        "^[0-9a-fA-F]{64}$"
        );

    if (!expression.match(simulationId).hasMatch())
        return QString();

    return simulationId.toLower();
}

bool KDDManager::splitDataset(
    const KDDDataset &completeDataset,
    const KDDSettings &settings,
    KDDDataset &trainingDataset,
    KDDDataset &testingDataset,
    KDDStatistics &statistics,
    QString *errorMessage) const
{
    trainingDataset = KDDDataset();
    testingDataset = KDDDataset();

    statistics.trainingRecords = 0;
    statistics.testingRecords = 0;

    statistics.trainingHealthyRecords = 0;
    statistics.trainingAtRiskRecords = 0;

    statistics.testingHealthyRecords = 0;
    statistics.testingAtRiskRecords = 0;

    statistics.totalSimulationGroups = 0;
    statistics.trainingSimulationGroups = 0;
    statistics.testingSimulationGroups = 0;

    statistics.actualTrainingRatio = 0.0;
    statistics.actualTestingRatio = 0.0;

    if (errorMessage)
        errorMessage->clear();

    auto fail = [&](const QString &message)
    {
        trainingDataset = KDDDataset();
        testingDataset = KDDDataset();

        if (errorMessage)
            *errorMessage = message;

        return false;
    };

    // Validate input dataset
    const int totalRecords =
        completeDataset.features.rows;

    if (totalRecords < 2 ||
        completeDataset.features.cols != featureCount() ||
        completeDataset.features.type() != CV_32F ||
        completeDataset.labels.type() != CV_32S ||
        completeDataset.labels.cols != 1 ||
        completeDataset.labels.rows != totalRecords ||
        completeDataset.stationIds.size() != totalRecords)
    {
        return fail("Invalid complete dataset.");
    }

    if (!std::isfinite(settings.trainingRatio) ||
        settings.trainingRatio <= 0.0 ||
        settings.trainingRatio >= 1.0)
    {
        return fail("Invalid training ratio.");
    }

    // Simulation group structure
    struct SimulationGroup
    {
        QString id;
        QVector<int> rowIndices;

        int plantIndex = -1;

        int healthyRecords = 0;
        int atRiskRecords = 0;
    };

    QMap<QString, SimulationGroup> groupMap;

    // Group records by simulation ID
    for (int row = 0; row < totalRecords; ++row)
    {
        const QString simulationId =
            extractSimulationId(
                completeDataset.stationIds.at(row)
                );

        if (simulationId.isEmpty())
        {
            return fail(
                "Invalid simulation ID detected."
                );
        }

        // Plant type one-hot encoding
        int plantIndex = -1;
        int activePlantCount = 0;

        for (int plant = 0; plant < 3; ++plant)
        {
            const float value =
                completeDataset.features.at<float>(
                    row,
                    13 + plant
                    );

            if (value == 1.0f)
            {
                plantIndex = plant;
                activePlantCount++;
            }
            else if (value != 0.0f)
            {
                return fail(
                    "Invalid plant encoding."
                    );
            }
        }

        if (activePlantCount != 1)
        {
            return fail(
                "Invalid plant type encoding."
                );
        }

        SimulationGroup &group =
            groupMap[simulationId];

        group.id = simulationId;

        if (group.plantIndex == -1)
        {
            group.plantIndex = plantIndex;
        }
        else if (group.plantIndex != plantIndex)
        {
            return fail(
                "Multiple plant types in one simulation."
                );
        }

        group.rowIndices.append(row);

        const int label =
            completeDataset.labels.at<int>(row, 0);

        if (label == 0)
        {
            group.healthyRecords++;
        }
        else if (label == 1)
        {
            group.atRiskRecords++;
        }
        else
        {
            return fail("Invalid class label.");
        }
    }

    // Convert map into a vector
    QVector<SimulationGroup> groups;

    for (auto it = groupMap.constBegin();
         it != groupMap.constEnd();
         ++it)
    {
        groups.append(it.value());
    }

    statistics.totalSimulationGroups =
        groups.size();

    // Group indices by plant type
    QVector<int> plantGroups[3];

    for (int i = 0; i < groups.size(); ++i)
    {
        plantGroups[groups[i].plantIndex].append(i);
    }

    // Each plant must exist in both datasets
    for (int plant = 0; plant < 3; ++plant)
    {
        if (plantGroups[plant].size() < 2)
        {
            return fail(
                "Each plant type requires at least "
                "two simulation groups."
                );
        }
    }

    // Reproducible random generator
    std::mt19937 randomGenerator(
        settings.randomSeed
        );

    const double targetTestingRatio =
        1.0 - settings.trainingRatio;

    const double targetTestingRecords =
        totalRecords * targetTestingRatio;

    QSet<int> bestTestingGroups;

    double bestScore =
        std::numeric_limits<double>::max();

    bool validSplitFound = false;

    // Search for a valid group-based split
    const int maximumAttempts = 2000;

    for (int attempt = 0;
         attempt < maximumAttempts;
         ++attempt)
    {
        QSet<int> candidateTestingGroups;

        for (int plant = 0; plant < 3; ++plant)
        {
            QVector<int> shuffledGroups =
                plantGroups[plant];

            std::shuffle(
                shuffledGroups.begin(),
                shuffledGroups.end(),
                randomGenerator
                );

            const int groupCount =
                shuffledGroups.size();

            // Always leave at least one group
            // in both training and testing datasets
            std::uniform_int_distribution<int>
                testCountDistribution(
                    1,
                    groupCount - 1
                    );

            const int testGroupCount =
                testCountDistribution(
                    randomGenerator
                    );

            for (int i = 0;
                 i < testGroupCount;
                 ++i)
            {
                candidateTestingGroups.insert(
                    shuffledGroups[i]
                    );
            }
        }

        int testingRecords = 0;
        int testingHealthy = 0;
        int testingAtRisk = 0;

        int trainingHealthy = 0;
        int trainingAtRisk = 0;

        for (int i = 0;
             i < groups.size();
             ++i)
        {
            const SimulationGroup &group =
                groups[i];

            if (candidateTestingGroups.contains(i))
            {
                testingRecords +=
                    group.rowIndices.size();

                testingHealthy +=
                    group.healthyRecords;

                testingAtRisk +=
                    group.atRiskRecords;
            }
            else
            {
                trainingHealthy +=
                    group.healthyRecords;

                trainingAtRisk +=
                    group.atRiskRecords;
            }
        }

        // Both classes must exist in both datasets
        if (testingHealthy == 0 ||
            testingAtRisk == 0 ||
            trainingHealthy == 0 ||
            trainingAtRisk == 0)
        {
            continue;
        }

        // Find the closest split to target ratio
        const double score =
            std::abs(
                testingRecords -
                targetTestingRecords
                );

        if (score < bestScore)
        {
            bestScore = score;

            bestTestingGroups =
                candidateTestingGroups;

            validSplitFound = true;
        }
    }

    if (!validSplitFound)
    {
        return fail(
            "A valid training/testing split "
            "could not be found."
            );
    }

    trainingDataset.featureNames =
        completeDataset.featureNames;

    testingDataset.featureNames =
        completeDataset.featureNames;

    // Create training and testing datasets
    for (int i = 0; i < groups.size(); ++i)
    {
        const SimulationGroup &group =
            groups[i];

        const bool isTestingGroup =
            bestTestingGroups.contains(i);

        KDDDataset &destination =
            isTestingGroup
                ? testingDataset
                : trainingDataset;

        for (int row : group.rowIndices)
        {
            destination.features.push_back(
                completeDataset.features.row(row)
                );

            destination.labels.push_back(
                completeDataset.labels.row(row)
                );

            destination.stationIds.append(
                completeDataset.stationIds.at(row)
                );
        }

        if (isTestingGroup)
        {
            statistics.testingSimulationGroups++;

            statistics.testingHealthyRecords +=
                group.healthyRecords;

            statistics.testingAtRiskRecords +=
                group.atRiskRecords;
        }
        else
        {
            statistics.trainingSimulationGroups++;

            statistics.trainingHealthyRecords +=
                group.healthyRecords;

            statistics.trainingAtRiskRecords +=
                group.atRiskRecords;
        }
    }

    statistics.trainingRecords =
        trainingDataset.features.rows;

    statistics.testingRecords =
        testingDataset.features.rows;

    statistics.actualTrainingRatio =
        static_cast<double>(
            statistics.trainingRecords
            ) / totalRecords;

    statistics.actualTestingRatio =
        static_cast<double>(
            statistics.testingRecords
            ) / totalRecords;

    // Final consistency checks
    if (statistics.trainingRecords +
            statistics.testingRecords != totalRecords)
    {
        return fail(
            "Training/testing record count mismatch."
            );
    }

    if (trainingDataset.labels.rows !=
            statistics.trainingRecords ||
        testingDataset.labels.rows !=
            statistics.testingRecords ||
        trainingDataset.stationIds.size() !=
            statistics.trainingRecords ||
        testingDataset.stationIds.size() !=
            statistics.testingRecords)
    {
        return fail(
            "Training/testing matrix size mismatch."
            );
    }

    if (statistics.trainingSimulationGroups +
            statistics.testingSimulationGroups !=
        statistics.totalSimulationGroups)
    {
        return fail(
            "Simulation group count mismatch."
            );
    }

    // Verify that no simulation is shared
    QSet<QString> trainingSimulationIds;

    for (const QString &stationId :
         trainingDataset.stationIds)
    {
        trainingSimulationIds.insert(
            extractSimulationId(stationId)
            );
    }

    for (const QString &stationId :
         testingDataset.stationIds)
    {
        const QString simulationId =
            extractSimulationId(stationId);

        if (trainingSimulationIds.contains(
                simulationId))
        {
            return fail(
                "Data leakage: shared simulation ID."
                );
        }
    }

    return true;
}

bool KDDManager::requiresNormalization(
    int featureIndex)
{
    switch (featureIndex)
    {
    case 0: // Air Temperature
    case 1: // Air Humidity
    case 2: // Soil Moisture
    case 3: // Soil Temperature
    case 4: // Soil pH
    case 5: // Light Intensity
    case 7: // Temperature Difference
        return true;

    default:
        return false;
    }
}

bool KDDManager::fitNormalization(
    const KDDDataset &trainingDataset,
    NormalizationParameters &parameters,
    QString *errorMessage) const
{
    parameters = NormalizationParameters();

    if (errorMessage)
        errorMessage->clear();

    auto fail = [&](const QString &message)
    {
        parameters = NormalizationParameters();

        if (errorMessage)
            *errorMessage = message;

        return false;
    };

    const cv::Mat &features =
        trainingDataset.features;

    // Validate training feature matrix
    if (features.empty() ||
        features.rows <= 0 ||
        features.cols != featureCount() ||
        features.type() != CV_32F)
    {
        return fail(
            "Invalid training feature matrix."
            );
    }

    // Create normalization parameter matrices
    parameters.minimumValues =
        cv::Mat::zeros(
            1,
            featureCount(),
            CV_32F
            );

    parameters.maximumValues =
        cv::Mat::ones(
            1,
            featureCount(),
            CV_32F
            );

    // Calculate minimum and maximum values
    for (int col = 0;
         col < features.cols;
         ++col)
    {
        float minimumValue =
            std::numeric_limits<float>::max();

        float maximumValue =
            std::numeric_limits<float>::lowest();

        for (int row = 0;
             row < features.rows;
             ++row)
        {
            const float value =
                features.at<float>(row, col);

            if (!std::isfinite(value))
            {
                return fail(
                    QString("Invalid feature value "
                            "at row %1, column %2.")
                        .arg(row)
                        .arg(col)
                    );
            }

            // Validate binary features
            if (!requiresNormalization(col))
            {
                if (value != 0.0f &&
                    value != 1.0f)
                {
                    return fail(
                        QString("Invalid binary "
                                "feature at column %1.")
                            .arg(col)
                        );
                }

                continue;
            }

            minimumValue =
                std::min(minimumValue, value);

            maximumValue =
                std::max(maximumValue, value);
        }

        // Preserve binary feature parameters
        if (!requiresNormalization(col))
            continue;

        parameters.minimumValues.at<float>(
            0, col
            ) = minimumValue;

        parameters.maximumValues.at<float>(
            0, col
            ) = maximumValue;
    }

    return true;
}

bool KDDManager::normalizeFeatures(
    const cv::Mat &features,
    const NormalizationParameters &parameters,
    cv::Mat &normalizedFeatures,
    QString *errorMessage) const
{
    if (errorMessage)
        errorMessage->clear();

    auto fail = [&](const QString &message)
    {
        normalizedFeatures.release();

        if (errorMessage)
            *errorMessage = message;

        return false;
    };

    // Validate input feature matrix
    if (features.empty() ||
        features.rows <= 0 ||
        features.cols != featureCount() ||
        features.type() != CV_32F)
    {
        return fail(
            "Invalid input feature matrix."
            );
    }

    // Validate normalization parameters
    if (parameters.minimumValues.rows != 1 ||
        parameters.maximumValues.rows != 1 ||
        parameters.minimumValues.cols != featureCount() ||
        parameters.maximumValues.cols != featureCount() ||
        parameters.minimumValues.type() != CV_32F ||
        parameters.maximumValues.type() != CV_32F)
    {
        return fail(
            "Invalid normalization parameters."
            );
    }

    // Preserve original feature matrix
    cv::Mat result = features.clone();

    for (int col = 0;
         col < features.cols;
         ++col)
    {
        const float minimumValue =
            parameters.minimumValues.at<float>(
                0, col
                );

        const float maximumValue =
            parameters.maximumValues.at<float>(
                0, col
                );

        if (!std::isfinite(minimumValue) ||
            !std::isfinite(maximumValue) ||
            maximumValue < minimumValue)
        {
            return fail(
                QString("Invalid normalization "
                        "range at column %1.")
                    .arg(col)
                );
        }

        const double range =
            static_cast<double>(maximumValue) -
            static_cast<double>(minimumValue);

        for (int row = 0;
             row < features.rows;
             ++row)
        {
            const float value =
                features.at<float>(row, col);

            if (!std::isfinite(value))
            {
                return fail(
                    QString("Invalid feature value "
                            "at row %1, column %2.")
                        .arg(row)
                        .arg(col)
                    );
            }

            // Preserve binary features
            if (!requiresNormalization(col))
            {
                if (value != 0.0f &&
                    value != 1.0f)
                {
                    return fail(
                        QString("Invalid binary "
                                "feature at column %1.")
                            .arg(col)
                        );
                }

                continue;
            }

            // Handle constant numerical features
            if (range == 0.0)
            {
                result.at<float>(row, col) =
                    0.0f;

                continue;
            }

            // Min-Max Normalization
            const double normalizedValue =
                (static_cast<double>(value) -
                 minimumValue) / range;

            const float outputValue =
                static_cast<float>(normalizedValue);

            if (!std::isfinite(outputValue))
            {
                return fail(
                    "Normalization produced "
                    "an invalid value."
                    );
            }

            result.at<float>(row, col) =
                outputValue;
        }
    }

    normalizedFeatures = result;

    return true;
}


bool KDDManager::validateNormalization(
    const KDDResult &result,
    QString *errorMessage) const
{
    if (errorMessage)
        errorMessage->clear();

    auto fail = [&](const QString &message)
    {
        if (errorMessage)
            *errorMessage = message;

        return false;
    };

    const cv::Mat &training =
        result.trainingDataset.features;

    const cv::Mat &testing =
        result.testingDataset.features;

    const cv::Mat &normalizedTraining =
        result.normalizedTrainingFeatures;

    const cv::Mat &normalizedTesting =
        result.normalizedTestingFeatures;

    const cv::Mat &minimumValues =
        result.normalization.minimumValues;

    const cv::Mat &maximumValues =
        result.normalization.maximumValues;

    const double tolerance = 1e-6;

    // Step 1: Validate feature matrix dimensions
    if (training.empty() ||
        testing.empty() ||
        normalizedTraining.empty() ||
        normalizedTesting.empty())
    {
        return fail("Feature matrices are empty.");
    }

    if (training.cols != featureCount() ||
        testing.cols != featureCount())
    {
        return fail("Invalid feature count.");
    }

    if (training.size() != normalizedTraining.size() ||
        testing.size() != normalizedTesting.size())
    {
        return fail("Normalized matrix size mismatch.");
    }

    // Step 2: Validate matrix data types
    if (training.type() != CV_32F ||
        testing.type() != CV_32F ||
        normalizedTraining.type() != CV_32F ||
        normalizedTesting.type() != CV_32F)
    {
        return fail("Invalid feature matrix type.");
    }

    // Step 3: Validate normalization parameters
    if (minimumValues.rows != 1 ||
        maximumValues.rows != 1 ||
        minimumValues.cols != featureCount() ||
        maximumValues.cols != featureCount() ||
        minimumValues.type() != CV_32F ||
        maximumValues.type() != CV_32F)
    {
        return fail(
            "Invalid normalization parameter matrices."
            );
    }

    // Step 4: Validate training minimum and maximum
    for (int col = 0;
         col < featureCount();
         ++col)
    {
        const float storedMinimum =
            minimumValues.at<float>(0, col);

        const float storedMaximum =
            maximumValues.at<float>(0, col);

        if (!std::isfinite(storedMinimum) ||
            !std::isfinite(storedMaximum) ||
            storedMaximum < storedMinimum)
        {
            return fail(
                QString("Invalid parameters at column %1.")
                    .arg(col)
                );
        }

        // Binary feature parameters must be 0 and 1
        if (!requiresNormalization(col))
        {
            if (storedMinimum != 0.0f ||
                storedMaximum != 1.0f)
            {
                return fail(
                    QString("Invalid binary parameters "
                            "at column %1.")
                        .arg(col)
                    );
            }

            continue;
        }

        double actualMinimum = 0.0;
        double actualMaximum = 0.0;

        cv::minMaxLoc(
            training.col(col),
            &actualMinimum,
            &actualMaximum
            );

        if (std::abs(actualMinimum -
                     storedMinimum) > tolerance ||
            std::abs(actualMaximum -
                     storedMaximum) > tolerance)
        {
            return fail(
                QString("Training normalization parameter "
                        "mismatch at column %1.")
                    .arg(col)
                );
        }
    }

    // Step 5: Validate every normalized feature value
    auto validateMatrix =
        [&](const cv::Mat &original,
            const cv::Mat &normalized,
            const QString &datasetName,
            bool isTraining) -> bool
    {
        for (int row = 0;
             row < original.rows;
             ++row)
        {
            for (int col = 0;
                 col < original.cols;
                 ++col)
            {
                const float originalValue =
                    original.at<float>(row, col);

                const float normalizedValue =
                    normalized.at<float>(row, col);

                // Reject NaN and Infinity
                if (!std::isfinite(originalValue) ||
                    !std::isfinite(normalizedValue))
                {
                    return fail(
                        QString("%1 contains an invalid "
                                "value at row %2, column %3.")
                            .arg(datasetName)
                            .arg(row)
                            .arg(col)
                        );
                }

                // Validate preserved binary features
                if (!requiresNormalization(col))
                {
                    if ((originalValue != 0.0f &&
                         originalValue != 1.0f) ||
                        normalizedValue != originalValue)
                    {
                        return fail(
                            QString("%1 binary feature mismatch "
                                    "at row %2, column %3.")
                                .arg(datasetName)
                                .arg(row)
                                .arg(col)
                            );
                    }

                    continue;
                }

                const double minimum =
                    minimumValues.at<float>(0, col);

                const double maximum =
                    maximumValues.at<float>(0, col);

                const double range =
                    maximum - minimum;

                double expectedValue = 0.0;

                // Independently calculate expected value
                if (range != 0.0)
                {
                    expectedValue =
                        (static_cast<double>(originalValue) -
                         minimum) / range;
                }

                const float expectedFloat =
                    static_cast<float>(expectedValue);

                // Compare expected and actual values
                if (!std::isfinite(expectedFloat) ||
                    std::abs(
                        static_cast<double>(normalizedValue) -
                        expectedFloat
                        ) > tolerance)
                {
                    return fail(
                        QString("%1 normalization mismatch "
                                "at row %2, column %3.")
                            .arg(datasetName)
                            .arg(row)
                            .arg(col)
                        );
                }

                // Training values must remain within [0,1]
                if (isTraining &&
                    (normalizedValue < -tolerance ||
                     normalizedValue > 1.0 + tolerance))
                {
                    return fail(
                        QString("Training value outside [0,1] "
                                "at row %1, column %2.")
                            .arg(row)
                            .arg(col)
                        );
                }
            }
        }

        return true;
    };

    // Step 6: Validate normalized training dataset
    if (!validateMatrix(
            training,
            normalizedTraining,
            "Training dataset",
            true))
    {
        return false;
    }

    // Step 7: Validate normalized testing dataset
    if (!validateMatrix(
            testing,
            normalizedTesting,
            "Testing dataset",
            false))
    {
        return false;
    }

    return true;
}

bool KDDManager::validateKDDResult(
    const KDDResult &result,
    QString *errorMessage) const
{
    if (errorMessage)
        errorMessage->clear();

    auto fail = [&](const QString &message)
    {
        if (errorMessage)
            *errorMessage = message;

        return false;
    };

    const KDDDataset &complete =
        result.completeDataset;

    const KDDDataset &training =
        result.trainingDataset;

    const KDDDataset &testing =
        result.testingDataset;

    const KDDStatistics &statistics =
        result.statistics;

    // Step 1: Validate dataset structure
    auto validateDataset =
        [&](const KDDDataset &dataset,
            const QString &datasetName) -> bool
    {
        if (dataset.features.empty() ||
            dataset.labels.empty())
        {
            return fail(
                datasetName + " is empty."
                );
        }

        if (dataset.features.type() != CV_32F ||
            dataset.labels.type() != CV_32S)
        {
            return fail(
                datasetName + " has invalid matrix types."
                );
        }

        if (dataset.features.cols != featureCount() ||
            dataset.labels.cols != 1)
        {
            return fail(
                datasetName + " has invalid column counts."
                );
        }

        if (dataset.features.rows != dataset.labels.rows ||
            dataset.features.rows != dataset.stationIds.size())
        {
            return fail(
                datasetName + " has inconsistent row counts."
                );
        }

        if (dataset.featureNames != featureNames())
        {
            return fail(
                datasetName + " has invalid feature names."
                );
        }

        return true;
    };

    if (!validateDataset(complete, "Complete dataset") ||
        !validateDataset(training, "Training dataset") ||
        !validateDataset(testing, "Testing dataset"))
    {
        return false;
    }

    // Step 2: Validate record counts
    if (complete.features.rows !=
        training.features.rows + testing.features.rows)
    {
        return fail(
            "Training and testing record count mismatch."
            );
    }

    if (statistics.validRecords != complete.features.rows ||
        statistics.trainingRecords != training.features.rows ||
        statistics.testingRecords != testing.features.rows)
    {
        return fail(
            "Dataset statistics do not match matrix sizes."
            );
    }

    if (statistics.inputRecords !=
        statistics.validRecords + statistics.rejectedRecords)
    {
        return fail(
            "Input record count mismatch."
            );
    }

    if (statistics.featureCount != featureCount())
    {
        return fail(
            "Feature count statistics mismatch."
            );
    }

    // Step 3: Validate class labels
    auto validateLabels =
        [&](const KDDDataset &dataset,
            int &healthyCount,
            int &atRiskCount,
            const QString &datasetName) -> bool
    {
        healthyCount = 0;
        atRiskCount = 0;

        for (int row = 0;
             row < dataset.labels.rows;
             ++row)
        {
            const int label =
                dataset.labels.at<int>(row, 0);

            if (label == 0)
            {
                healthyCount++;
            }
            else if (label == 1)
            {
                atRiskCount++;
            }
            else
            {
                return fail(
                    datasetName +
                    " contains an invalid class label."
                    );
            }
        }

        if (healthyCount == 0 ||
            atRiskCount == 0)
        {
            return fail(
                datasetName +
                " does not contain both classes."
                );
        }

        return true;
    };

    int completeHealthy = 0;
    int completeAtRisk = 0;

    int trainingHealthy = 0;
    int trainingAtRisk = 0;

    int testingHealthy = 0;
    int testingAtRisk = 0;

    if (!validateLabels(
            complete,
            completeHealthy,
            completeAtRisk,
            "Complete dataset") ||
        !validateLabels(
            training,
            trainingHealthy,
            trainingAtRisk,
            "Training dataset") ||
        !validateLabels(
            testing,
            testingHealthy,
            testingAtRisk,
            "Testing dataset"))
    {
        return false;
    }

    // Step 4: Validate class distribution
    if (completeHealthy != trainingHealthy + testingHealthy ||
        completeAtRisk != trainingAtRisk + testingAtRisk)
    {
        return fail(
            "Class distribution mismatch."
            );
    }

    if (completeHealthy != statistics.healthyRecords ||
        completeAtRisk != statistics.atRiskRecords ||
        trainingHealthy != statistics.trainingHealthyRecords ||
        trainingAtRisk != statistics.trainingAtRiskRecords ||
        testingHealthy != statistics.testingHealthyRecords ||
        testingAtRisk != statistics.testingAtRiskRecords)
    {
        return fail(
            "Class statistics mismatch."
            );
    }

    // Step 5: Collect simulation groups
    QSet<QString> completeGroups;
    QSet<QString> trainingGroups;
    QSet<QString> testingGroups;

    auto collectSimulationGroups =
        [&](const KDDDataset &dataset,
            QSet<QString> &groups) -> bool
    {
        for (const QString &stationId :
             dataset.stationIds)
        {
            const QString simulationId =
                extractSimulationId(stationId);

            if (simulationId.isEmpty())
            {
                return fail(
                    "Invalid simulation identifier."
                    );
            }

            groups.insert(simulationId);
        }

        return true;
    };

    if (!collectSimulationGroups(
            complete, completeGroups) ||
        !collectSimulationGroups(
            training, trainingGroups) ||
        !collectSimulationGroups(
            testing, testingGroups))
    {
        return false;
    }

    // Step 6: Validate simulation isolation
    for (const QString &simulationId :
         trainingGroups)
    {
        if (testingGroups.contains(simulationId))
        {
            return fail(
                "Simulation group exists in both "
                "training and testing datasets."
                );
        }
    }

    QSet<QString> combinedGroups = trainingGroups;
    combinedGroups.unite(testingGroups);

    if (combinedGroups != completeGroups)
    {
        return fail(
            "Simulation group coverage mismatch."
            );
    }

    if (completeGroups.size() !=
            statistics.totalSimulationGroups ||
        trainingGroups.size() !=
            statistics.trainingSimulationGroups ||
        testingGroups.size() !=
            statistics.testingSimulationGroups)
    {
        return fail(
            "Simulation group statistics mismatch."
            );
    }

    // Step 7: Verify dataset partition integrity
    // independently of record ordering

    auto createRecordKey =
        [&](const KDDDataset &dataset,
            int row) -> QByteArray
    {
        QByteArray recordKey;

        QDataStream stream(
            &recordKey,
            QIODevice::WriteOnly
            );

        stream.setFloatingPointPrecision(
            QDataStream::SinglePrecision
            );

        // Station identifier
        stream << dataset.stationIds.at(row);

        // Class label
        stream << static_cast<qint32>(
            dataset.labels.at<int>(row, 0)
            );

        // Original feature values
        for (int col = 0;
             col < featureCount();
             ++col)
        {
            stream << dataset.features.at<float>(
                row,
                col
                );
        }

        return recordKey;
    };

    QHash<QByteArray, int> expectedTrainingRecords;
    QHash<QByteArray, int> expectedTestingRecords;

    // Build expected dataset partitions
    for (int row = 0;
         row < complete.features.rows;
         ++row)
    {
        const QString stationId =
            complete.stationIds.at(row);

        const QString simulationId =
            extractSimulationId(stationId);

        // Validate original feature values
        for (int col = 0;
             col < featureCount();
             ++col)
        {
            const float value =
                complete.features.at<float>(
                    row,
                    col
                    );

            if (!std::isfinite(value))
            {
                return fail(
                    "Complete dataset contains "
                    "an invalid feature value."
                    );
            }
        }

        const QByteArray recordKey =
            createRecordKey(complete, row);

        // Validate binary features
        for (int col = 0; col < featureCount(); ++col)
        {
            if (!requiresNormalization(col))
            {
                const float value =
                    complete.features.at<float>(row, col);

                if (value != 0.0f && value != 1.0f)
                {
                    return fail(
                        QString(
                            "Invalid binary feature at row %1, column %2."
                            ).arg(row).arg(col)
                        );
                }
            }
        }

        // Validate season one-hot encoding
        float seasonSum = 0.0f;

        for (int col = 9; col <= 12; ++col)
        {
            seasonSum +=
                complete.features.at<float>(row, col);
        }

        if (seasonSum != 1.0f)
        {
            return fail(
                QString(
                    "Invalid season one-hot encoding at row %1."
                    ).arg(row)
                );
        }

        // Validate plant type one-hot encoding
        float plantTypeSum = 0.0f;

        for (int col = 13; col <= 15; ++col)
        {
            plantTypeSum +=
                complete.features.at<float>(row, col);
        }

        if (plantTypeSum != 1.0f)
        {
            return fail(
                QString(
                    "Invalid plant type one-hot encoding at row %1."
                    ).arg(row)
                );
        }

        if (trainingGroups.contains(simulationId))
        {
            expectedTrainingRecords[recordKey]++;
        }
        else if (testingGroups.contains(simulationId))
        {
            expectedTestingRecords[recordKey]++;
        }
        else
        {
            return fail(
                "Simulation group is missing "
                "from dataset partitions."
                );
        }
    }

    // Validate actual dataset records
    auto validatePartition =
        [&](const KDDDataset &dataset,
            QHash<QByteArray, int> &expectedRecords,
            const QString &datasetName) -> bool
    {
        for (int row = 0;
             row < dataset.features.rows;
             ++row)
        {
            // Validate feature values
            for (int col = 0;
                 col < featureCount();
                 ++col)
            {
                const float value =
                    dataset.features.at<float>(
                        row,
                        col
                        );

                if (!std::isfinite(value))
                {
                    return fail(
                        datasetName +
                        " contains an invalid feature value."
                        );
                }
            }

            const QByteArray recordKey =
                createRecordKey(dataset, row);

            auto iterator =
                expectedRecords.find(recordKey);

            // Unexpected or duplicated record
            if (iterator == expectedRecords.end())
            {
                return fail(
                    QString("%1 contains an unexpected "
                            "or duplicated record at row %2.")
                        .arg(datasetName)
                        .arg(row)
                    );
            }

            iterator.value()--;

            // Remove fully matched records
            if (iterator.value() == 0)
            {
                expectedRecords.erase(iterator);
            }
        }

        // Detect missing records
        if (!expectedRecords.isEmpty())
        {
            return fail(
                datasetName +
                " contains missing records."
                );
        }

        return true;
    };

    // Validate training partition
    if (!validatePartition(
            training,
            expectedTrainingRecords,
            "Training dataset"))
    {
        return false;
    }

    // Validate testing partition
    if (!validatePartition(
            testing,
            expectedTestingRecords,
            "Testing dataset"))
    {
        return false;
    }

    // Validate plant type distribution
    const QStringList plantNames =
        {
            "Tomato",
            "Cucumber",
            "Pepper"
        };

    auto countPlantRecords =
        [](const KDDDataset &dataset,
           int featureIndex) -> int
    {
        int count = 0;

        for (int row = 0;
             row < dataset.features.rows;
             ++row)
        {
            if (dataset.features.at<float>(
                    row, featureIndex) == 1.0f)
            {
                count++;
            }
        }

        return count;
    };

    for (int plantIndex = 0;
         plantIndex < plantNames.size();
         ++plantIndex)
    {
        const int featureIndex = 13 + plantIndex;

        const QString plantName =
            plantNames.at(plantIndex);

        const int completeCount =
            countPlantRecords(
                complete,
                featureIndex
                );

        const int trainingCount =
            countPlantRecords(
                training,
                featureIndex
                );

        const int testingCount =
            countPlantRecords(
                testing,
                featureIndex
                );

        // Validate record count consistency
        if (completeCount !=
            trainingCount + testingCount)
        {
            return fail(
                QString(
                    "%1 plant record count mismatch."
                    ).arg(plantName)
                );
        }

        // Skip plant types that are not available
        if (completeCount == 0)
        {
            continue;
        }

        // Validate training coverage
        if (trainingCount == 0)
        {
            return fail(
                QString(
                    "%1 is missing from the training dataset."
                    ).arg(plantName)
                );
        }

        // Validate testing coverage
        if (testingCount == 0)
        {
            return fail(
                QString(
                    "%1 is missing from the testing dataset."
                    ).arg(plantName)
                );
        }
    }

    // Report class distribution and imbalance
    auto reportClassDistribution =
        [](const QString &datasetName,
           int healthyCount,
           int atRiskCount)
    {
        const int totalCount =
            healthyCount + atRiskCount;

        if (totalCount == 0)
        {
            return;
        }

        const double healthyRatio =
            static_cast<double>(healthyCount) /
            totalCount * 100.0;

        const double atRiskRatio =
            static_cast<double>(atRiskCount) /
            totalCount * 100.0;

        const int majorityCount =
            qMax(healthyCount, atRiskCount);

        const int minorityCount =
            qMin(healthyCount, atRiskCount);

        QString majorityClass;
        QString minorityClass;

        if (healthyCount > atRiskCount)
        {
            majorityClass = "Healthy";
            minorityClass = "At Risk";
        }
        else if (atRiskCount > healthyCount)
        {
            majorityClass = "At Risk";
            minorityClass = "Healthy";
        }
        else
        {
            majorityClass = "Equal";
            minorityClass = "Equal";
        }

        if (minorityCount == 0)
        {
            qWarning().noquote()
                << datasetName
                << "contains only one class.";

            return;
        }

        const double imbalanceRatio =
            static_cast<double>(majorityCount) /
            minorityCount;

        QString balanceStatus;

        if (imbalanceRatio <= 1.5)
        {
            balanceStatus = "Balanced";
        }
        else if (imbalanceRatio <= 3.0)
        {
            balanceStatus = "Moderately Imbalanced";
        }
        else
        {
            balanceStatus = "Highly Imbalanced";
        }

        qInfo().noquote()
            << "\nDataset:" << datasetName;

        qInfo().noquote()
            << "----------------------------------------";

        qInfo().noquote()
            << "Total records    :" << totalCount;

        qInfo().noquote()
            << "Healthy records  :"
            << healthyCount
            << QString("(%1%)")
                   .arg(healthyRatio, 0, 'f', 2);

        qInfo().noquote()
            << "At Risk records  :"
            << atRiskCount
            << QString("(%1%)")
                   .arg(atRiskRatio, 0, 'f', 2);

        qInfo().noquote()
            << "Majority class   :" << majorityClass;

        qInfo().noquote()
            << "Minority class   :" << minorityClass;

        qInfo().noquote()
            << "Imbalance ratio  :"
            << QString::number(
                   imbalanceRatio, 'f', 2
                   );

        qInfo().noquote()
            << "Balance status   :" << balanceStatus;

        if (imbalanceRatio > 3.0)
        {
            qWarning().noquote()
                << "Warning: Significant class imbalance.";
        }
    };

    qInfo().noquote()
        << "\n========================================";

    qInfo().noquote()
        << "     AGRITECH CLASS DISTRIBUTION";

    qInfo().noquote()
        << "========================================";

    reportClassDistribution(
        "Complete Dataset",
        completeHealthy,
        completeAtRisk
        );

    reportClassDistribution(
        "Training Dataset",
        trainingHealthy,
        trainingAtRisk
        );

    reportClassDistribution(
        "Testing Dataset",
        testingHealthy,
        testingAtRisk
        );

    qInfo().noquote()
        << "========================================";

    // Step 8: Validate normalization
    QString normalizationError;

    if (!validateNormalization(
            result,
            &normalizationError))
    {
        return fail(
            "Normalization validation failed: " +
            normalizationError
            );
    }

    return true;
}

bool KDDManager::validateSplitReproducibility(
    const KDDDataset &completeDataset,
    const KDDSettings &settings,
    QString *errorMessage
    ) const
{
    if (errorMessage)
    {
        errorMessage->clear();
    }

    auto fail = [&](const QString &message) -> bool
    {
        if (errorMessage)
        {
            *errorMessage = message;
        }

        return false;
    };

    KDDDataset trainingFirst;
    KDDDataset testingFirst;

    KDDDataset trainingSecond;
    KDDDataset testingSecond;

    KDDStatistics statisticsFirst;
    KDDStatistics statisticsSecond;

    QString splitError;

    // First dataset split
    if (!splitDataset(
            completeDataset,
            settings,
            trainingFirst,
            testingFirst,
            statisticsFirst,
            &splitError))
    {
        return fail(
            "First dataset split failed: " +
            splitError
            );
    }

    // Second dataset split
    if (!splitDataset(
            completeDataset,
            settings,
            trainingSecond,
            testingSecond,
            statisticsSecond,
            &splitError))
    {
        return fail(
            "Second dataset split failed: " +
            splitError
            );
    }

    // Compare OpenCV matrices
    auto compareMatrices =
        [](const cv::Mat &first,
           const cv::Mat &second) -> bool
    {
        if (first.empty() || second.empty())
        {
            return false;
        }

        if (first.rows != second.rows ||
            first.cols != second.cols ||
            first.type() != second.type())
        {
            return false;
        }

        return cv::norm(
                   first,
                   second,
                   cv::NORM_INF
                   ) == 0.0;
    };

    // Compare dataset contents
    auto compareDatasets =
        [&](const KDDDataset &first,
            const KDDDataset &second,
            const QString &datasetName) -> bool
    {
        if (!compareMatrices(
                first.features,
                second.features))
        {
            return fail(
                datasetName +
                " feature reproducibility failed."
                );
        }

        if (!compareMatrices(
                first.labels,
                second.labels))
        {
            return fail(
                datasetName +
                " label reproducibility failed."
                );
        }

        if (first.stationIds != second.stationIds)
        {
            return fail(
                datasetName +
                " station ID reproducibility failed."
                );
        }

        if (first.featureNames != second.featureNames)
        {
            return fail(
                datasetName +
                " feature name reproducibility failed."
                );
        }

        return true;
    };

    // Validate training dataset
    if (!compareDatasets(
            trainingFirst,
            trainingSecond,
            "Training dataset"))
    {
        return false;
    }

    // Validate testing dataset
    if (!compareDatasets(
            testingFirst,
            testingSecond,
            "Testing dataset"))
    {
        return false;
    }

    qInfo().noquote()
        << "\n========================================";

    qInfo().noquote()
        << "     DATASET SPLIT REPRODUCIBILITY";

    qInfo().noquote()
        << "========================================";

    qInfo().noquote()
        << "Random seed      :" << settings.randomSeed;

    qInfo().noquote()
        << "Training ratio   :" << settings.trainingRatio;

    qInfo().noquote()
        << "Training records :" << trainingFirst.features.rows;

    qInfo().noquote()
        << "Testing records  :" << testingFirst.features.rows;

    qInfo().noquote()
        << "----------------------------------------";

    qInfo().noquote()
        << "Training features : PASS";

    qInfo().noquote()
        << "Testing features  : PASS";

    qInfo().noquote()
        << "Class labels      : PASS";

    qInfo().noquote()
        << "Station IDs       : PASS";

    qInfo().noquote()
        << "Feature names     : PASS";

    qInfo().noquote()
        << "----------------------------------------";

    qInfo().noquote()
        << "Split reproducibility: PASSED";

    qInfo().noquote()
        << "========================================";

    return true;
}

// =====================================================
// Data Leakage Validation
// =====================================================

bool KDDManager::validateDataLeakage(
    const KDDResult &result,
    QString *errorMessage
    ) const
{
    if (errorMessage)
    {
        errorMessage->clear();
    }

    auto fail = [&](const QString &message) -> bool
    {
        if (errorMessage)
        {
            *errorMessage = message;
        }

        return false;
    };

    const KDDDataset &training =
        result.trainingDataset;

    const KDDDataset &testing =
        result.testingDataset;

    // Step 1: Validate dataset structure

    auto validateDataset =
        [&](const KDDDataset &dataset) -> bool
    {
        if (dataset.features.empty() ||
            dataset.labels.empty() ||
            dataset.features.type() != CV_32F ||
            dataset.labels.type() != CV_32S ||
            dataset.features.cols != featureCount() ||
            dataset.labels.cols != 1 ||
            dataset.features.rows != dataset.labels.rows)
        {
            return false;
        }

        for (int row = 0;
             row < dataset.features.rows;
             ++row)
        {
            const int label =
                dataset.labels.at<int>(row, 0);

            if (label != 0 && label != 1)
            {
                return false;
            }

            for (int col = 0;
                 col < dataset.features.cols;
                 ++col)
            {
                if (!std::isfinite(
                        dataset.features.at<float>(
                            row, col)))
                {
                    return false;
                }
            }
        }

        return true;
    };

    if (!validateDataset(training) ||
        !validateDataset(testing))
    {
        return fail(
            "Invalid dataset structure for "
            "data leakage validation."
            );
    }

    // Step 2: Create a key from feature values

    auto createFeatureKey =
        [](const KDDDataset &dataset,
           int row) -> QByteArray
    {
        QByteArray key;

        QDataStream stream(
            &key,
            QIODevice::WriteOnly
            );

        stream.setFloatingPointPrecision(
            QDataStream::SinglePrecision
            );

        for (int col = 0;
             col < dataset.features.cols;
             ++col)
        {
            float value =
                dataset.features.at<float>(
                    row,
                    col
                    );

            // Treat positive and negative zero equally.
            if (value == 0.0f)
            {
                value = 0.0f;
            }

            stream << value;
        }

        return key;
    };

    // Step 3: Index training feature vectors

    QHash<QByteArray, QSet<int>> trainingFeatureMap;

    trainingFeatureMap.reserve(
        training.features.rows
        );

    int trainingDuplicateRows = 0;

    for (int row = 0;
         row < training.features.rows;
         ++row)
    {
        const QByteArray key =
            createFeatureKey(training, row);

        const int label =
            training.labels.at<int>(row, 0);

        if (trainingFeatureMap.contains(key))
        {
            trainingDuplicateRows++;
        }

        trainingFeatureMap[key].insert(label);
    }

    // Step 4: Compare testing feature vectors

    QSet<QByteArray> testingFeatureKeys;
    QSet<QByteArray> sharedFeatureKeys;

    int testingDuplicateRows = 0;
    int overlappingTestingRows = 0;

    int sameLabelOnlyRows = 0;
    int differentLabelOnlyRows = 0;
    int mixedLabelRows = 0;

    for (int row = 0;
         row < testing.features.rows;
         ++row)
    {
        const QByteArray key =
            createFeatureKey(testing, row);

        const int label =
            testing.labels.at<int>(row, 0);

        // Detect duplicates within testing dataset

        if (testingFeatureKeys.contains(key))
        {
            testingDuplicateRows++;
        }

        testingFeatureKeys.insert(key);

        // Detect overlap between training and testing

        const auto iterator =
            trainingFeatureMap.constFind(key);

        if (iterator ==
            trainingFeatureMap.constEnd())
        {
            continue;
        }

        overlappingTestingRows++;

        sharedFeatureKeys.insert(key);

        const QSet<int> &trainingLabels =
            iterator.value();

        const bool sameLabel =
            trainingLabels.contains(label);

        const bool differentLabel =
            trainingLabels.contains(1 - label);

        if (sameLabel && differentLabel)
        {
            mixedLabelRows++;
        }
        else if (sameLabel)
        {
            sameLabelOnlyRows++;
        }
        else
        {
            differentLabelOnlyRows++;
        }
    }

    // Step 5: Calculate overlap percentage

    const double overlapPercentage =
        100.0 *
        static_cast<double>(
            overlappingTestingRows
            ) /
        static_cast<double>(
            testing.features.rows
            );

    // Step 6: Report validation results

    qInfo().noquote()
        << "\n========================================";

    qInfo().noquote()
        << "     AGRITECH DATA LEAKAGE VALIDATION";

    qInfo().noquote()
        << "========================================";

    qInfo().noquote()
        << "Training records          :"
        << training.features.rows;

    qInfo().noquote()
        << "Testing records           :"
        << testing.features.rows;

    qInfo().noquote()
        << "----------------------------------------";

    qInfo().noquote()
        << "Unique training features  :"
        << trainingFeatureMap.size();

    qInfo().noquote()
        << "Unique testing features   :"
        << testingFeatureKeys.size();

    qInfo().noquote()
        << "Training duplicate rows   :"
        << trainingDuplicateRows;

    qInfo().noquote()
        << "Testing duplicate rows    :"
        << testingDuplicateRows;

    qInfo().noquote()
        << "----------------------------------------";

    qInfo().noquote()
        << "Shared feature vectors    :"
        << sharedFeatureKeys.size();

    qInfo().noquote()
        << "Overlapping testing rows  :"
        << overlappingTestingRows;

    qInfo().noquote()
        << "Same label only           :"
        << sameLabelOnlyRows;

    qInfo().noquote()
        << "Different label only      :"
        << differentLabelOnlyRows;

    qInfo().noquote()
        << "Mixed training labels     :"
        << mixedLabelRows;

    qInfo().noquote()
        << "Feature overlap ratio     :"
        << QString::number(
               overlapPercentage,
               'f',
               4
               ) + "%";

    qInfo().noquote()
        << "----------------------------------------";

    if (overlappingTestingRows > 0)
    {
        qWarning().noquote()
            << "Exact feature overlap: DETECTED";

        qWarning().noquote()
            << "Potential data leakage requires investigation.";
    }
    else
    {
        qInfo().noquote()
            << "Exact feature overlap: NOT DETECTED";
    }

    qInfo().noquote()
        << "Duplicate feature analysis: COMPLETED";

    qInfo().noquote()
        << "========================================\n";

    return true;
}
