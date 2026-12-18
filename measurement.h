
#ifndef MEASUREMENT_H
#define MEASUREMENT_H

#include <QString>
#include <QDateTime>
#include <limits>

struct Measurement
{
    int id = 0;

    // Measurement information
    QDateTime timestamp;

    QString greenhouse;
    QString stationId;
    QString plantType;
    QString growthStage;

    // Environmental measurements
    double airTemperature =
        std::numeric_limits<double>::quiet_NaN();

    double airHumidity =
        std::numeric_limits<double>::quiet_NaN();

    double soilMoisture =
        std::numeric_limits<double>::quiet_NaN();

    double soilTemperature =
        std::numeric_limits<double>::quiet_NaN();

    double soilPh =
        std::numeric_limits<double>::quiet_NaN();

    double lightIntensity =
        std::numeric_limits<double>::quiet_NaN();

    int leafWetness = -1;

    // Derived time information
    QString timeOfDay;
    QString season;

    // Irrigation information
    bool irrigationEvent = false;

    // Data source
    QString source = "synthetic";

    // Target class - assigned during ETL
    QString risk;
};

#endif // MEASUREMENT_H
