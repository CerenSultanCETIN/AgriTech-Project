
#include "datagenerator.h"

#include <QFile>
#include <QTextStream>
#include <QSaveFile>
#include <QDate>
#include <QTime>

#include <random>
#include <algorithm>
#include <cmath>
#include <numeric>
#include <vector>
#include <limits>

namespace
{
constexpr double PI = 3.14159265358979323846;

double clampValue(double value,
                  double minimum,
                  double maximum)
{
    return std::clamp(value, minimum, maximum);
}

double roundValue(double value, int decimals = 2)
{
    const double factor = std::pow(10.0, decimals);

    return std::round(value * factor) / factor;
}

QString escapeCsv(QString value)
{
    if (value.contains(',') ||
        value.contains('"') ||
        value.contains('\n') ||
        value.contains('\r'))
    {
        value.replace("\"", "\"\"");

        return "\"" + value + "\"";
    }

    return value;
}
}

QVector<Measurement> DataGenerator::generate(
    const GeneratorSettings &settings) const
{
    QVector<Measurement> measurements;

    if (settings.recordCount <= 0 ||
        settings.intervalMinutes <= 0)
    {
        return measurements;
    }

    std::mt19937 randomEngine(settings.randomSeed);

    auto uniform = [&randomEngine](double minimum,
                                   double maximum)
    {
        std::uniform_real_distribution<double>
            distribution(minimum, maximum);

        return distribution(randomEngine);
    };

    auto noise = [&randomEngine](double deviation)
    {
        std::normal_distribution<double>
            distribution(0.0, deviation);

        return distribution(randomEngine);
    };

    QStringList greenhouses;

    if (settings.greenhouse == "All Greenhouses")
    {
        greenhouses = QStringList{
            "Greenhouse 1",
            "Greenhouse 2",
            "Greenhouse 3"
        };
    }
    else
    {
        greenhouses.append(settings.greenhouse);
    }

    const int greenhouseCount = greenhouses.size();

    measurements.reserve(settings.recordCount);

    // Fixed start time for reproducibility.
    const QDateTime startTime(
        QDate(2026, 1, 1),
        QTime(0, 0),
        Qt::UTC);

    QVector<double> soilMoistureStates;
    QVector<double> soilTemperatureStates;
    QVector<double> soilPhStates;

    for (int i = 0; i < greenhouseCount; ++i)
    {
        soilMoistureStates.append(
            uniform(40.0, 60.0));

        soilTemperatureStates.append(
            uniform(17.0, 21.0));

        soilPhStates.append(
            uniform(5.8, 7.0));
    }

    for (int i = 0; i < settings.recordCount; ++i)
    {
        Measurement measurement;

        const int greenhouseIndex =
            i % greenhouseCount;

        const int timeIndex =
            i / greenhouseCount;

        measurement.id = i + 1;

        measurement.timestamp = startTime.addSecs(
            static_cast<qint64>(timeIndex) *
            settings.intervalMinutes * 60);

        measurement.greenhouse =
            greenhouses[greenhouseIndex];

        measurement.stationId =
            "STATION_" +
            measurement.greenhouse.section(' ', -1);

        measurement.plantType =
            settings.plantType;

        const QDate date =
            measurement.timestamp.date();

        const QTime time =
            measurement.timestamp.time();

        const double hour =
            time.hour() +
            time.minute() / 60.0;

        const int elapsedDays =
            startTime.date().daysTo(date);

        const bool isDay =
            hour >= 6.0 && hour < 18.0;

        measurement.timeOfDay =
            isDay ? "Day" : "Night";

        measurement.season =
            getSeason(date.month());

        measurement.growthStage =
            getGrowthStage(elapsedDays);

        // Greenhouse-specific conditions.
        double temperatureOffset = 0.0;
        double humidityOffset = 0.0;
        double evaporationRate = 0.8;
        int irrigationIntervalHours = 24;
        double irrigationAmount = 30.0;

        if (measurement.greenhouse == "Greenhouse 2")
        {
            temperatureOffset = -1.0;
            humidityOffset = 18.0;
            evaporationRate = 0.45;
            irrigationAmount = 20.0;
        }
        else if (measurement.greenhouse == "Greenhouse 3")
        {
            temperatureOffset = 4.0;
            humidityOffset = -8.0;
            evaporationRate = 1.3;
            irrigationIntervalHours = 48;
            irrigationAmount = 42.0;
        }

        // Daily temperature cycle.
        // Maximum temperature around 14:00.
        const double dailyCycle =
            std::cos(
                2.0 * PI * (hour - 14.0) / 24.0);

        // Annual seasonal cycle.
        const double seasonalCycle =
            3.0 * std::cos(
                2.0 * PI *
                (date.dayOfYear() - 200.0) / 365.0);

        measurement.airTemperature = roundValue(
            clampValue(
                24.0 +
                    6.0 * dailyCycle +
                    seasonalCycle +
                    temperatureOffset +
                    noise(1.2),
                10.0,
                40.0));

        // Humidity increases when temperature decreases.
        measurement.airHumidity = roundValue(
            clampValue(
                68.0 -
                    16.0 * dailyCycle +
                    humidityOffset +
                    noise(4.0),
                30.0,
                100.0));

        // Daylight cycle.
        if (isDay)
        {
            const double daylight =
                std::sin(
                    PI * (hour - 6.0) / 12.0);

            measurement.lightIntensity = roundValue(
                clampValue(
                    70000.0 * daylight +
                        noise(1800.0),
                    0.0,
                    80000.0),
                0);
        }
        else
        {
            measurement.lightIntensity = 0.0;
        }

        // Irrigation simulation.
        const qint64 elapsedMinutes =
            startTime.secsTo(
                measurement.timestamp) / 60;

        const qint64 previousMinutes =
            elapsedMinutes - settings.intervalMinutes;

        const qint64 irrigationPeriod =
            irrigationIntervalHours * 60;

        const qint64 irrigationStart = 6 * 60;

        const qint64 currentCycle =
            elapsedMinutes >= irrigationStart
                ? (elapsedMinutes - irrigationStart)
                      / irrigationPeriod
                : -1;

        const qint64 previousCycle =
            previousMinutes >= irrigationStart
                ? (previousMinutes - irrigationStart)
                      / irrigationPeriod
                : -1;

        measurement.irrigationEvent =
            currentCycle > previousCycle;

        double &soilMoisture =
            soilMoistureStates[greenhouseIndex];

        const double intervalHours =
            settings.intervalMinutes / 60.0;

        const double lightFactor =
            measurement.lightIntensity / 80000.0;

        const double temperatureFactor =
            measurement.airTemperature / 25.0;

        const double humidityFactor =
            1.0 - measurement.airHumidity / 100.0;

        soilMoisture -=
            evaporationRate *
            intervalHours *
            (0.7 + lightFactor +
             temperatureFactor + humidityFactor);

        if (measurement.irrigationEvent)
        {
            soilMoisture += irrigationAmount;
        }

        soilMoisture = clampValue(
            soilMoisture, 10.0, 90.0);

        measurement.soilMoisture = roundValue(
            clampValue(
                soilMoisture + noise(0.8),
                10.0,
                90.0));

        // Soil temperature changes more slowly.
        double &soilTemperature =
            soilTemperatureStates[greenhouseIndex];

        const double thermalResponse =
            1.0 - std::exp(-intervalHours / 4.0);

        soilTemperature +=
            thermalResponse *
            (measurement.airTemperature -
             1.5 - soilTemperature);

        measurement.soilTemperature = roundValue(
            clampValue(
                soilTemperature + noise(0.3),
                10.0,
                35.0));

        // Soil pH remains relatively stable.
        double &soilPh =
            soilPhStates[greenhouseIndex];

        soilPh = clampValue(
            soilPh + noise(0.015),
            4.5,
            8.5);

        measurement.soilPh = roundValue(soilPh);

        // Leaf wetness probability.
        double wetnessProbability = 0.05;

        if (measurement.airHumidity >= 85.0)
        {
            wetnessProbability += 0.55;
        }
        else if (measurement.airHumidity >= 70.0)
        {
            wetnessProbability += 0.20;
        }

        if (!isDay)
        {
            wetnessProbability += 0.15;
        }

        wetnessProbability = clampValue(
            wetnessProbability,
            0.0,
            1.0);

        measurement.leafWetness =
            uniform(0.0, 1.0) < wetnessProbability
                ? 1 : 0;

        measurement.source = "synthetic";

        // Risk is assigned during the ETL stage.
        measurement.risk.clear();

        measurements.append(measurement);
    }

    // Randomly select records for simulated data errors.
    std::vector<int> indices(measurements.size());

    std::iota(indices.begin(), indices.end(), 0);

    std::shuffle(
        indices.begin(),
        indices.end(),
        randomEngine);

    const int totalRecords = measurements.size();

    const int missingRate = std::clamp(
        settings.missingDataRate, 0, 100);

    const int missingCount = std::min(
        totalRecords,
        static_cast<int>(std::round(
            totalRecords * missingRate / 100.0)));

    const double missingValue =
        std::numeric_limits<double>::quiet_NaN();

    std::uniform_int_distribution<int>
        attributeDistribution(0, 6);

    // Missing measurements.
    for (int i = 0; i < missingCount; ++i)
    {
        Measurement &measurement =
            measurements[indices[i]];

        switch (attributeDistribution(randomEngine))
        {
        case 0:
            measurement.airTemperature = missingValue;
            break;

        case 1:
            measurement.airHumidity = missingValue;
            break;

        case 2:
            measurement.soilMoisture = missingValue;
            break;

        case 3:
            measurement.soilTemperature = missingValue;
            break;

        case 4:
            measurement.soilPh = missingValue;
            break;

        case 5:
            measurement.lightIntensity = missingValue;
            break;

        case 6:
            measurement.leafWetness = -1;
            break;
        }
    }

    // Approximately 1% erroneous records.
    const int errorCount = std::min(
        totalRecords - missingCount,
        static_cast<int>(std::round(
            totalRecords * 0.01)));

    for (int i = 0; i < errorCount; ++i)
    {
        Measurement &measurement =
            measurements[indices[missingCount + i]];

        switch (i % 4)
        {
        case 0:
            measurement.airHumidity = 120.0;
            break;

        case 1:
            measurement.soilMoisture = -10.0;
            break;

        case 2:
            measurement.soilPh = 16.0;
            break;

        case 3:
            measurement.lightIntensity = -500.0;
            break;
        }
    }

    // Approximately 1% duplicate records.
    // Replace selected records to preserve record count.
    const int availableCount =
        totalRecords - missingCount - errorCount;

    const int duplicateCount = std::min(
        availableCount / 2,
        static_cast<int>(std::round(
            totalRecords * 0.01)));

    const int duplicateStart =
        missingCount + errorCount;

    for (int i = 0; i < duplicateCount; ++i)
    {
        const int targetIndex =
            indices[duplicateStart + i];

        const int sourceIndex =
            indices[duplicateStart + duplicateCount + i];

        const int originalId =
            measurements[targetIndex].id;

        measurements[targetIndex] =
            measurements[sourceIndex];

        measurements[targetIndex].id =
            originalId;
    }

    return measurements;
}

QString DataGenerator::getSeason(int month)
{
    if (month == 12 || month == 1 || month == 2)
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

QString DataGenerator::getGrowthStage(int day)
{
    if (day < 7)
    {
        return "Seedling";
    }

    if (day < 21)
    {
        return "Vegetative";
    }

    if (day < 35)
    {
        return "Flowering";
    }

    return "Fruiting";
}

QString DataGenerator::formatNumber(double value)
{
    if (!std::isfinite(value))
    {
        return QString();
    }

    return QString::number(value, 'f', 2);
}

QStringList DataGenerator::csvHeaders()
{
    return QStringList{
        "Measurement ID",
        "Timestamp",
        "Greenhouse",
        "Station ID",
        "Plant Type",
        "Growth Stage",
        "Air Temperature",
        "Air Humidity",
        "Soil Moisture",
        "Soil Temperature",
        "Soil pH",
        "Light Intensity",
        "Leaf Wetness",
        "Time of Day",
        "Season",
        "Irrigation Event",
        "Source",
        "Risk"
    };
}

QStringList DataGenerator::toCsvRow(
    const Measurement &measurement)
{
    return QStringList{
        QString::number(measurement.id),

        measurement.timestamp.toString(Qt::ISODate),

        measurement.greenhouse,

        measurement.stationId,

        measurement.plantType,

        measurement.growthStage,

        formatNumber(measurement.airTemperature),

        formatNumber(measurement.airHumidity),

        formatNumber(measurement.soilMoisture),

        formatNumber(measurement.soilTemperature),

        formatNumber(measurement.soilPh),

        formatNumber(measurement.lightIntensity),

        measurement.leafWetness == -1
            ? QString()
            : QString::number(measurement.leafWetness),

        measurement.timeOfDay,

        measurement.season,

        measurement.irrigationEvent ? "1" : "0",

        measurement.source,

        measurement.risk
    };
}

bool DataGenerator::exportCsv(
    const QVector<Measurement> &measurements,
    const QString &filePath,
    QString *errorMessage) const
{
    QSaveFile file(filePath);

    if (!file.open(QIODevice::WriteOnly |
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

    stream << csvHeaders().join(",") << "\n";

    for (const Measurement &measurement : measurements)
    {
        QStringList row = toCsvRow(measurement);

        for (QString &value : row)
        {
            value = escapeCsv(value);
        }

        stream << row.join(",") << "\n";
    }

    stream.flush();

    if (stream.status() != QTextStream::Ok)
    {
        if (errorMessage != nullptr)
        {
            *errorMessage = "CSV write operation failed.";
        }

        file.cancelWriting();

        return false;
    }

    if (!file.commit())
    {
        if (errorMessage != nullptr)
        {
            *errorMessage = file.errorString();
        }

        return false;
    }

    return true;
}
