
#ifndef DATABASEMANAGER_H
#define DATABASEMANAGER_H

#include <QSqlDatabase>
#include <QString>
#include <QVector>

#include "measurement.h"

struct DatabaseStatistics
{
    int inputRecords = 0;
    int insertedRecords = 0;
    int skippedRecords = 0;

    int totalMeasurements = 0;

    int timeDimensionRecords = 0;
    int greenhouseDimensionRecords = 0;
    int plantDimensionRecords = 0;
    int sensorDimensionRecords = 0;
};

class DatabaseManager
{
public:
    DatabaseManager();
    ~DatabaseManager();

    DatabaseManager(const DatabaseManager &) = delete;

    DatabaseManager &operator=(
        const DatabaseManager &) = delete;

    bool initialize(
        const QString &databasePath,
        QString *errorMessage = nullptr);

    bool isOpen() const;

    void close();

    bool loadMeasurements(
        const QVector<Measurement> &measurements,
        DatabaseStatistics &statistics,
        QString *errorMessage = nullptr);

    bool getAllMeasurements(
        QVector<Measurement> &measurements,
        QString *errorMessage = nullptr) const;

    bool getStatistics(
        DatabaseStatistics &statistics,
        QString *errorMessage = nullptr) const;

private:
    QSqlDatabase database;

    QString connectionName;

    bool createSchema(
        QString *errorMessage);

    qint64 getTimeKey(
        const Measurement &measurement,
        QString *errorMessage);

    qint64 getGreenhouseKey(
        const Measurement &measurement,
        QString *errorMessage);

    qint64 getPlantKey(
        const Measurement &measurement,
        QString *errorMessage);

    qint64 getSensorKey(
        const Measurement &measurement,
        QString *errorMessage);

    bool insertFactRecord(
        const Measurement &measurement,
        qint64 timeKey,
        qint64 greenhouseKey,
        qint64 plantKey,
        qint64 sensorKey,
        bool &inserted,
        QString *errorMessage);

    bool insertIrrigationEvent(
        qint64 timeKey,
        qint64 sensorKey,
        QString *errorMessage);

    bool countRows(
        const QString &tableName,
        int &count,
        QString *errorMessage) const;
};

#endif // DATABASEMANAGER_H
