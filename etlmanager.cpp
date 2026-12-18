
#include "etlmanager.h"
#include "datagenerator.h"

#include <QFile>
#include <QTextStream>
#include <QStringList>
#include <QSet>
#include <QMap>
#include <QDate>
#include <QTime>

#include <algorithm>
#include <cmath>
#include <limits>
#include <random>

namespace
{

constexpr int MAX_MISSING_INTERVALS = 2;

constexpr double LABEL_NOISE_RATE = 0.03;

const double MISSING_VALUE =
    std::numeric_limits<double>::quiet_NaN();

// =====================================================
// CSV Parsing
// =====================================================

bool parseCsvLine(
    const QString &line,
    QStringList &fields)
{
    fields.clear();

    QString currentField;

    bool insideQuotes = false;

    for (int i = 0; i < line.size(); ++i)
    {
        const QChar character = line.at(i);

        if (character == '"')
        {
            if (insideQuotes &&
                i + 1 < line.size() &&
                line.at(i + 1) == '"')
            {
                currentField.append('"');

                ++i;
            }
            else
            {
                insideQuotes = !insideQuotes;
            }
        }
        else if (character == ',' &&
                 !insideQuotes)
        {
            fields.append(currentField);

            currentField.clear();
        }
        else
        {
            currentField.append(character);
        }
    }

    if (insideQuotes)
    {
        return false;
    }

    fields.append(currentField);

    return true;
}

double parseNumber(const QString &text)
{
    if (text.trimmed().isEmpty())
    {
        return MISSING_VALUE;
    }

    bool success = false;

    const double value =
        text.toDouble(&success);

    if (!success || !std::isfinite(value))
    {
        return MISSING_VALUE;
    }

    return value;
}

// =====================================================
// Numeric Attribute Access
// =====================================================

double getNumericValue(
    const Measurement &measurement,
    int attribute)
{
    switch (attribute)
    {
    case 0:
        return measurement.airTemperature;

    case 1:
        return measurement.airHumidity;

    case 2:
        return measurement.soilMoisture;

    case 3:
        return measurement.soilTemperature;

    case 4:
        return measurement.soilPh;

    case 5:
        return measurement.lightIntensity;

    default:
        return MISSING_VALUE;
    }
}

void setNumericValue(
    Measurement &measurement,
    int attribute,
    double value)
{
    switch (attribute)
    {
    case 0:
        measurement.airTemperature = value;
        break;

    case 1:
        measurement.airHumidity = value;
        break;

    case 2:
        measurement.soilMoisture = value;
        break;

    case 3:
        measurement.soilTemperature = value;
        break;

    case 4:
        measurement.soilPh = value;
        break;

    case 5:
        measurement.lightIntensity = value;
        break;

    default:
        break;
    }
}

// =====================================================
// Record Keys
// =====================================================

QString duplicateKey(
    const Measurement &measurement)
{
    return measurement.stationId +
           "|" +
           measurement.timestamp.toUTC()
               .toString(Qt::ISODateWithMs);
}

QString groupKey(
    const Measurement &measurement)
{
    return measurement.greenhouse +
           "|" +
           measurement.stationId +
           "|" +
           measurement.plantType;
}

// =====================================================
// Gap Validation
// =====================================================

bool isShortGap(
    const Measurement &previous,
    const Measurement &current,
    const Measurement &next,
    int intervalMinutes)
{
    const qint64 intervalSeconds =
        static_cast<qint64>(
            intervalMinutes) * 60;

    const qint64 totalGap =
        previous.timestamp.secsTo(
            next.timestamp);

    const qint64 elapsed =
        previous.timestamp.secsTo(
            current.timestamp);

    const qint64 maximumGap =
        intervalSeconds *
        (MAX_MISSING_INTERVALS + 1);

    return totalGap > 0 &&
           totalGap <= maximumGap &&
           elapsed > 0 &&
           elapsed < totalGap;
}

}

// =====================================================
// Extract CSV
// =====================================================

bool ETLManager::extractCsv(
    const QString &filePath,
    QVector<Measurement> &measurements,
    QString *errorMessage) const
{
    measurements.clear();

    QFile file(filePath);

    if (!file.open(QIODevice::ReadOnly |
                   QIODevice::Text))
    {
        if (errorMessage != nullptr)
        {
            *errorMessage = file.errorString();
        }

        return false;
    }

    QTextStream stream(&file);

    stream.setCodec("UTF-8");

    const QString headerLine =
        stream.readLine();

    QStringList headers;

    if (!parseCsvLine(headerLine, headers) ||
        headers != DataGenerator::csvHeaders())
    {
        if (errorMessage != nullptr)
        {
            *errorMessage =
                "Invalid CSV header.";
        }

        return false;
    }

    int lineNumber = 1;

    while (!stream.atEnd())
    {
        const QString line =
            stream.readLine();

        ++lineNumber;

        if (line.trimmed().isEmpty())
        {
            continue;
        }

        QStringList fields;

        if (!parseCsvLine(line, fields) ||
            fields.size() != 18)
        {
            if (errorMessage != nullptr)
            {
                *errorMessage =
                    QString("Invalid CSV record "
                            "at line %1.")
                        .arg(lineNumber);
            }

            measurements.clear();

            return false;
        }

        Measurement measurement;

        measurement.id =
            fields.at(0).toInt();

        measurement.timestamp =
            QDateTime::fromString(
                fields.at(1),
                Qt::ISODate);

        measurement.greenhouse =
            fields.at(2).trimmed();

        measurement.stationId =
            fields.at(3).trimmed();

        measurement.plantType =
            fields.at(4).trimmed();

        measurement.growthStage =
            fields.at(5).trimmed();

        measurement.airTemperature =
            parseNumber(fields.at(6));

        measurement.airHumidity =
            parseNumber(fields.at(7));

        measurement.soilMoisture =
            parseNumber(fields.at(8));

        measurement.soilTemperature =
            parseNumber(fields.at(9));

        measurement.soilPh =
            parseNumber(fields.at(10));

        measurement.lightIntensity =
            parseNumber(fields.at(11));

        if (fields.at(12).trimmed().isEmpty())
        {
            measurement.leafWetness = -1;
        }
        else
        {
            bool success = false;

            const int value =
                fields.at(12).toInt(&success);

            measurement.leafWetness =
                success ? value : -1;
        }

        measurement.timeOfDay =
            fields.at(13).trimmed();

        measurement.season =
            fields.at(14).trimmed();

        measurement.irrigationEvent =
            fields.at(15) == "1";

        measurement.source =
            fields.at(16).trimmed();

        measurement.risk =
            fields.at(17).trimmed();

        measurements.append(measurement);
    }

    if (stream.status() != QTextStream::Ok)
    {
        if (errorMessage != nullptr)
        {
            *errorMessage =
                "CSV read operation failed.";
        }

        measurements.clear();

        return false;
    }

    return true;
}

// =====================================================
// Transform
// =====================================================

ETLResult ETLManager::transform(
    const QVector<Measurement> &rawMeasurements,
    int intervalMinutes,
    int randomSeed) const
{
    ETLResult result;

    ETLStatistics &statistics =
        result.statistics;

    statistics.inputRecords =
        rawMeasurements.size();

    if (rawMeasurements.isEmpty())
    {
        return result;
    }

    if (intervalMinutes <= 0)
    {
        statistics.removedRecords =
            rawMeasurements.size();

        return result;
    }

    QVector<Measurement> workingMeasurements;

    workingMeasurements.reserve(
        rawMeasurements.size());

    QSet<QString> existingKeys;

    // =================================================
    // Step 1: Standardization and Duplicate Removal
    // =================================================

    for (const Measurement &rawMeasurement :
         rawMeasurements)
    {
        Measurement measurement =
            rawMeasurement;

        if (!measurement.timestamp.isValid() ||
            measurement.stationId.trimmed().isEmpty() ||
            measurement.greenhouse.trimmed().isEmpty() ||
            measurement.plantType.trimmed().isEmpty() ||
            measurement.growthStage.trimmed().isEmpty())
        {
            ++statistics.removedRecords;

            continue;
        }

        standardizeMeasurement(measurement);

        const QString key =
            duplicateKey(measurement);

        if (existingKeys.contains(key))
        {
            ++statistics.duplicateRecords;

            continue;
        }

        existingKeys.insert(key);

        workingMeasurements.append(measurement);
    }

    // =================================================
    // Step 2: Detect Missing and Invalid Values
    // =================================================

    const double minimumValues[6] = {
        -50.0,   // Air temperature
        0.0,     // Air humidity
        0.0,     // Soil moisture
        -30.0,   // Soil temperature
        0.0,     // Soil pH
        0.0      // Light intensity
    };

    const double maximumValues[6] = {
        70.0,
        100.0,
        100.0,
        70.0,
        14.0,
        200000.0
    };

    for (Measurement &measurement :
         workingMeasurements)
    {
        for (int attribute = 0;
             attribute < 6;
             ++attribute)
        {
            const double value =
                getNumericValue(
                    measurement,
                    attribute);

            if (std::isnan(value))
            {
                ++statistics.missingValues;
            }
            else if (!isValidNumber(
                         value,
                         minimumValues[attribute],
                         maximumValues[attribute]))
            {
                ++statistics.invalidValues;

                setNumericValue(
                    measurement,
                    attribute,
                    MISSING_VALUE);
            }
        }

        if (measurement.leafWetness == -1)
        {
            ++statistics.missingValues;
        }
        else if (measurement.leafWetness != 0 &&
                 measurement.leafWetness != 1)
        {
            ++statistics.invalidValues;

            measurement.leafWetness = -1;
        }
    }

    // =================================================
    // Step 3: Group Records by Station and Plant
    // =================================================

    QMap<QString, QVector<int>> groups;

    for (int i = 0;
         i < workingMeasurements.size();
         ++i)
    {
        groups[groupKey(
                   workingMeasurements.at(i))]
            .append(i);
    }

    for (auto group = groups.begin();
         group != groups.end();
         ++group)
    {
        QVector<int> &indices =
            group.value();

        std::sort(
            indices.begin(),
            indices.end(),
            [&workingMeasurements](int a, int b)
            {
                return workingMeasurements.at(a).timestamp <
                       workingMeasurements.at(b).timestamp;
            });
    }

    // Keep original valid values as interpolation
    // references. Previously interpolated values
    // must not extend a missing-data gap.

    const QVector<Measurement> referenceMeasurements =
        workingMeasurements;

    // =================================================
    // Step 4: Linear Interpolation
    // =================================================

    for (auto group = groups.constBegin();
         group != groups.constEnd();
         ++group)
    {
        const QVector<int> &indices =
            group.value();

        for (int position = 0;
             position < indices.size();
             ++position)
        {
            const int currentIndex =
                indices.at(position);

            Measurement &current =
                workingMeasurements[currentIndex];

            for (int attribute = 0;
                 attribute < 6;
                 ++attribute)
            {
                if (std::isfinite(
                        getNumericValue(
                            current,
                            attribute)))
                {
                    continue;
                }

                int previousPosition =
                    position - 1;

                int nextPosition =
                    position + 1;

                while (previousPosition >= 0)
                {
                    const Measurement &candidate =
                        referenceMeasurements.at(
                            indices.at(previousPosition));

                    if (std::isfinite(
                            getNumericValue(
                                candidate,
                                attribute)))
                    {
                        break;
                    }

                    --previousPosition;
                }

                while (nextPosition < indices.size())
                {
                    const Measurement &candidate =
                        referenceMeasurements.at(
                            indices.at(nextPosition));

                    if (std::isfinite(
                            getNumericValue(
                                candidate,
                                attribute)))
                    {
                        break;
                    }

                    ++nextPosition;
                }

                if (previousPosition < 0 ||
                    nextPosition >= indices.size())
                {
                    continue;
                }

                const Measurement &previous =
                    referenceMeasurements.at(
                        indices.at(previousPosition));

                const Measurement &next =
                    referenceMeasurements.at(
                        indices.at(nextPosition));

                if (!isShortGap(
                        previous,
                        current,
                        next,
                        intervalMinutes))
                {
                    continue;
                }

                const double previousValue =
                    getNumericValue(
                        previous,
                        attribute);

                const double nextValue =
                    getNumericValue(
                        next,
                        attribute);

                const double totalSeconds =
                    previous.timestamp.secsTo(
                        next.timestamp);

                const double elapsedSeconds =
                    previous.timestamp.secsTo(
                        current.timestamp);

                const double ratio =
                    elapsedSeconds / totalSeconds;

                double interpolatedValue =
                    previousValue +
                    (nextValue - previousValue) *
                        ratio;

                // Preserve the simulated night
                // light condition.
                if (attribute == 5 &&
                    current.timeOfDay == "Night")
                {
                    interpolatedValue = 0.0;
                }

                interpolatedValue =
                    std::round(
                        interpolatedValue * 100.0)
                    / 100.0;

                setNumericValue(
                    current,
                    attribute,
                    interpolatedValue);

                ++statistics.interpolatedValues;
            }

            // =========================================
            // Step 5: Recover Binary Leaf Wetness
            // =========================================

            if (current.leafWetness == -1)
            {
                int previousPosition =
                    position - 1;

                int nextPosition =
                    position + 1;

                while (previousPosition >= 0)
                {
                    const int value =
                        referenceMeasurements.at(
                                                 indices.at(previousPosition))
                            .leafWetness;

                    if (value == 0 || value == 1)
                    {
                        break;
                    }

                    --previousPosition;
                }

                while (nextPosition < indices.size())
                {
                    const int value =
                        referenceMeasurements.at(
                                                 indices.at(nextPosition))
                            .leafWetness;

                    if (value == 0 || value == 1)
                    {
                        break;
                    }

                    ++nextPosition;
                }

                if (previousPosition >= 0 &&
                    nextPosition < indices.size())
                {
                    const Measurement &previous =
                        referenceMeasurements.at(
                            indices.at(previousPosition));

                    const Measurement &next =
                        referenceMeasurements.at(
                            indices.at(nextPosition));

                    if (isShortGap(
                            previous,
                            current,
                            next,
                            intervalMinutes))
                    {
                        const qint64 previousDistance =
                            previous.timestamp.secsTo(
                                current.timestamp);

                        const qint64 nextDistance =
                            current.timestamp.secsTo(
                                next.timestamp);

                        current.leafWetness =
                            previousDistance <= nextDistance
                                ? previous.leafWetness
                                : next.leafWetness;

                        ++statistics.recoveredBinaryValues;
                    }
                }
            }
        }
    }

    // =================================================
    // Step 6: Remove Unrecoverable Records
    // =================================================

    for (const Measurement &measurement :
         workingMeasurements)
    {
        if (!isComplete(measurement))
        {
            ++statistics.removedRecords;

            continue;
        }

        result.cleanedMeasurements.append(
            measurement);
    }

    // Chronological ordering.
    std::sort(
        result.cleanedMeasurements.begin(),
        result.cleanedMeasurements.end(),
        [](const Measurement &a,
           const Measurement &b)
        {
            if (a.timestamp == b.timestamp)
            {
                return a.stationId < b.stationId;
            }

            return a.timestamp < b.timestamp;
        });

    // =================================================
    // Step 7: Rule-Based Risk Classification
    // =================================================

    std::mt19937 randomEngine(
        static_cast<unsigned int>(randomSeed));

    std::bernoulli_distribution labelNoise(
        LABEL_NOISE_RATE);

    for (int i = 0;
         i < result.cleanedMeasurements.size();
         ++i)
    {
        Measurement &measurement =
            result.cleanedMeasurements[i];

        measurement.id = i + 1;

        bool atRisk =
            evaluateRisk(measurement);

        // Add reproducible random label noise.
        if (labelNoise(randomEngine))
        {
            atRisk = !atRisk;
        }

        measurement.risk =
            atRisk ? "At Risk" : "Healthy";

        if (atRisk)
        {
            ++statistics.atRiskRecords;
        }
        else
        {
            ++statistics.healthyRecords;
        }
    }

    statistics.outputRecords =
        result.cleanedMeasurements.size();

    return result;
}

// =====================================================
// Save Cleaned Dataset
// =====================================================

bool ETLManager::saveCleanedData(
    const ETLResult &result,
    const QString &filePath,
    QString *errorMessage) const
{
    DataGenerator exporter;

    return exporter.exportCsv(
        result.cleanedMeasurements,
        filePath,
        errorMessage);
}

// =====================================================
// Validation
// =====================================================

bool ETLManager::isValidNumber(
    double value,
    double minimum,
    double maximum)
{
    return std::isfinite(value) &&
           value >= minimum &&
           value <= maximum;
}

bool ETLManager::isComplete(
    const Measurement &measurement)
{
    return
        measurement.timestamp.isValid() &&

        isValidNumber(
            measurement.airTemperature,
            -50.0, 70.0) &&

        isValidNumber(
            measurement.airHumidity,
            0.0, 100.0) &&

        isValidNumber(
            measurement.soilMoisture,
            0.0, 100.0) &&

        isValidNumber(
            measurement.soilTemperature,
            -30.0, 70.0) &&

        isValidNumber(
            measurement.soilPh,
            0.0, 14.0) &&

        isValidNumber(
            measurement.lightIntensity,
            0.0, 200000.0) &&

        (measurement.leafWetness == 0 ||
         measurement.leafWetness == 1);
}

// =====================================================
// Season
// =====================================================

QString ETLManager::getSeason(int month)
{
    if (month == 12 ||
        month == 1 ||
        month == 2)
    {
        return "Winter";
    }

    if (month >= 3 && month <= 5)
    {
        return "Spring";
    }

    if (month >= 6 && month <= 8)
    {
        return "Summer";
    }

    return "Autumn";
}

// =====================================================
// Standardization
// =====================================================

void ETLManager::standardizeMeasurement(
    Measurement &measurement)
{
    measurement.timestamp =
        measurement.timestamp.toUTC();

    measurement.greenhouse =
        measurement.greenhouse.trimmed();

    measurement.stationId =
        measurement.stationId.trimmed();

    measurement.plantType =
        measurement.plantType.trimmed();

    measurement.growthStage =
        measurement.growthStage.trimmed();

    const int hour =
        measurement.timestamp.time().hour();

    measurement.timeOfDay =
        hour >= 6 && hour < 18
            ? "Day"
            : "Night";

    measurement.season =
        getSeason(
            measurement.timestamp.date().month());

    measurement.source = "synthetic";

    measurement.risk.clear();
}

// =====================================================
// Risk Evaluation
// =====================================================

bool ETLManager::evaluateRisk(
    const Measurement &measurement)
{
    double minimumSoilMoisture = 25.0;

    double maximumSoilMoisture = 80.0;

    if (measurement.plantType == "Cucumber")
    {
        minimumSoilMoisture = 35.0;

        maximumSoilMoisture = 85.0;
    }
    else if (measurement.plantType == "Pepper")
    {
        minimumSoilMoisture = 25.0;

        maximumSoilMoisture = 75.0;
    }

    // Fungal risk conditions.
    const bool fungalRisk =
        measurement.airHumidity >= 85.0 &&

            measurement.airTemperature >= 18.0 &&

            measurement.airTemperature <= 30.0 &&

            measurement.leafWetness == 1;

    // Insufficient soil moisture.
    const bool underwateringRisk =
        measurement.soilMoisture <
        minimumSoilMoisture;

    // Excessive soil moisture.
    const bool overwateringRisk =
        measurement.soilMoisture >
        maximumSoilMoisture;

    return fungalRisk ||
           underwateringRisk ||
           overwateringRisk;
}
