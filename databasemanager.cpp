
#include "databasemanager.h"

#include <QSqlQuery>
#include <QSqlError>
#include <QVariant>
#include <QStringList>
#include <QUuid>
#include <QDate>
#include <QTime>
#include <QDateTime>
#include <QLocale>
#include <QDir>
#include <QFileInfo>

namespace
{

void setError(
    QString *errorMessage,
    const QString &message)
{
    if (errorMessage != nullptr)
    {
        *errorMessage = message;
    }
}

bool executeQuery(
    QSqlQuery &query,
    QString *errorMessage)
{
    if (!query.exec())
    {
        setError(
            errorMessage,
            query.lastError().text());

        return false;
    }

    return true;
}

qint64 readKey(
    QSqlQuery &query,
    QString *errorMessage)
{
    if (!executeQuery(query, errorMessage))
    {
        return -1;
    }

    if (!query.next())
    {
        setError(
            errorMessage,
            "Dimension key could not be found.");

        return -1;
    }

    return query.value(0).toLongLong();
}

}

// =====================================================
// Constructor and Destructor
// =====================================================

DatabaseManager::DatabaseManager()
    : connectionName(
        "agritech_" +
        QUuid::createUuid().toString(
            QUuid::WithoutBraces))
{
}

DatabaseManager::~DatabaseManager()
{
    close();
}

// =====================================================
// Database Initialization
// =====================================================

bool DatabaseManager::initialize(
    const QString &databasePath,
    QString *errorMessage)
{
    close();

    if (errorMessage != nullptr)
    {
        errorMessage->clear();
    }

    if (databasePath.trimmed().isEmpty())
    {
        setError(
            errorMessage,
            "Database path is empty.");

        return false;
    }

    const QFileInfo fileInfo(databasePath);

    if (!QDir().mkpath(fileInfo.absolutePath()))
    {
        setError(
            errorMessage,
            "Unable to create database directory.");

        return false;
    }

    if (!QSqlDatabase::isDriverAvailable("QSQLITE"))
    {
        setError(
            errorMessage,
            "SQLite driver is not available.");

        return false;
    }

    database = QSqlDatabase::addDatabase(
        "QSQLITE",
        connectionName);

    database.setDatabaseName(databasePath);

    database.setConnectOptions(
        "QSQLITE_BUSY_TIMEOUT=5000");

    if (!database.open())
    {
        setError(
            errorMessage,
            database.lastError().text());

        close();

        return false;
    }

    bool foreignKeysEnabled = false;

    {
        QSqlQuery query(database);

        if (query.exec("PRAGMA foreign_keys = ON") &&
            query.exec("PRAGMA foreign_keys") &&
            query.next())
        {
            foreignKeysEnabled =
                query.value(0).toInt() == 1;
        }
    }

    if (!foreignKeysEnabled)
    {
        setError(
            errorMessage,
            "Unable to enable foreign keys.");

        close();

        return false;
    }

    if (!createSchema(errorMessage))
    {
        close();

        return false;
    }

    return true;
}

bool DatabaseManager::isOpen() const
{
    return database.isValid() &&
           database.isOpen();
}

void DatabaseManager::close()
{
    if (database.isValid())
    {
        database.close();

        database = QSqlDatabase();
    }

    if (QSqlDatabase::contains(connectionName))
    {
        QSqlDatabase::removeDatabase(
            connectionName);
    }
}

// =====================================================
// Create Star Schema
// =====================================================

bool DatabaseManager::createSchema(
    QString *errorMessage)
{
    const QStringList statements = {

        // Time dimension
        R"SQL(
        CREATE TABLE IF NOT EXISTS DIM_ZAMAN
        (
            zaman_key INTEGER PRIMARY KEY,
            tam_zaman TEXT NOT NULL UNIQUE,
            tarih TEXT NOT NULL,
            saat TEXT NOT NULL,
            gun INTEGER NOT NULL,
            ay INTEGER NOT NULL,
            yil INTEGER NOT NULL,
            mevsim TEXT NOT NULL,
            haftanin_gunu TEXT NOT NULL,
            gunduz_gece TEXT NOT NULL
                CHECK(gunduz_gece IN ('Day', 'Night'))
        )
        )SQL",

        // Greenhouse dimension
        R"SQL(
        CREATE TABLE IF NOT EXISTS DIM_SERA
        (
            sera_key INTEGER PRIMARY KEY,
            sera_id TEXT NOT NULL UNIQUE,
            sera_adi TEXT NOT NULL,
            konum TEXT NOT NULL,
            alan_m2 REAL
        )
        )SQL",

        // Plant dimension
        R"SQL(
        CREATE TABLE IF NOT EXISTS DIM_BITKI
        (
            bitki_key INTEGER PRIMARY KEY,
            bitki_turu TEXT NOT NULL,
            cesit TEXT NOT NULL,
            gelisim_evresi TEXT NOT NULL,

            UNIQUE
            (
                bitki_turu,
                cesit,
                gelisim_evresi
            )
        )
        )SQL",

        // Sensor dimension
        R"SQL(
        CREATE TABLE IF NOT EXISTS DIM_SENSOR
        (
            sensor_key INTEGER PRIMARY KEY,
            sensor_adi TEXT NOT NULL,
            sensor_tipi TEXT NOT NULL,
            kaynak TEXT NOT NULL
                CHECK(kaynak IN ('real', 'synthetic')),

            UNIQUE(sensor_adi, kaynak)
        )
        )SQL",

        // Fact table
        R"SQL(
        CREATE TABLE IF NOT EXISTS FACT_SENSOR_OLCUM
        (
            olcum_key INTEGER PRIMARY KEY,

            zaman_key INTEGER NOT NULL,
            sera_key INTEGER NOT NULL,
            bitki_key INTEGER NOT NULL,
            sensor_key INTEGER NOT NULL,

            sicaklik REAL NOT NULL
                CHECK(sicaklik BETWEEN -50 AND 70),

            ortam_nemi REAL NOT NULL
                CHECK(ortam_nemi BETWEEN 0 AND 100),

            toprak_nemi REAL NOT NULL
                CHECK(toprak_nemi BETWEEN 0 AND 100),

            toprak_sicakligi REAL NOT NULL
                CHECK(toprak_sicakligi BETWEEN -30 AND 70),

            ph REAL NOT NULL
                CHECK(ph BETWEEN 0 AND 14),

            isik REAL NOT NULL
                CHECK(isik BETWEEN 0 AND 200000),

            yaprak_islak INTEGER NOT NULL
                CHECK(yaprak_islak IN (0, 1)),

            risk TEXT NOT NULL
                CHECK(risk IN ('Healthy', 'At Risk')),

            FOREIGN KEY(zaman_key)
                REFERENCES DIM_ZAMAN(zaman_key),

            FOREIGN KEY(sera_key)
                REFERENCES DIM_SERA(sera_key),

            FOREIGN KEY(bitki_key)
                REFERENCES DIM_BITKI(bitki_key),

            FOREIGN KEY(sensor_key)
                REFERENCES DIM_SENSOR(sensor_key),

            UNIQUE(zaman_key, sensor_key)
        )
        )SQL",

        // Auxiliary irrigation event table
        R"SQL(
        CREATE TABLE IF NOT EXISTS IRRIGATION_EVENTS
        (
            event_key INTEGER PRIMARY KEY,

            zaman_key INTEGER NOT NULL,
            sensor_key INTEGER NOT NULL,

            FOREIGN KEY(zaman_key)
                REFERENCES DIM_ZAMAN(zaman_key),

            FOREIGN KEY(sensor_key)
                REFERENCES DIM_SENSOR(sensor_key),

            UNIQUE(zaman_key, sensor_key)
        )
        )SQL",

        // Query indexes
        R"SQL(
        CREATE INDEX IF NOT EXISTS idx_fact_time
        ON FACT_SENSOR_OLCUM(zaman_key)
        )SQL",

        R"SQL(
        CREATE INDEX IF NOT EXISTS idx_fact_greenhouse
        ON FACT_SENSOR_OLCUM(sera_key)
        )SQL",

        R"SQL(
        CREATE INDEX IF NOT EXISTS idx_fact_plant
        ON FACT_SENSOR_OLCUM(bitki_key)
        )SQL",

        R"SQL(
        CREATE INDEX IF NOT EXISTS idx_fact_risk
        ON FACT_SENSOR_OLCUM(risk)
        )SQL",

        R"SQL(
        CREATE INDEX IF NOT EXISTS idx_time_date
        ON DIM_ZAMAN(tarih)
        )SQL"
    };

    if (!database.transaction())
    {
        setError(
            errorMessage,
            database.lastError().text());

        return false;
    }

    for (const QString &statement : statements)
    {
        QSqlQuery query(database);

        if (!query.exec(statement))
        {
            setError(
                errorMessage,
                query.lastError().text());

            database.rollback();

            return false;
        }
    }

    if (!database.commit())
    {
        setError(
            errorMessage,
            database.lastError().text());

        database.rollback();

        return false;
    }

    return true;
}

// =====================================================
// Time Dimension
// =====================================================

qint64 DatabaseManager::getTimeKey(
    const Measurement &measurement,
    QString *errorMessage)
{
    const QDateTime timestamp =
        measurement.timestamp.toUTC();

    const QDate date = timestamp.date();

    const QTime time = timestamp.time();

    const QString timestampText =
        timestamp.toString(Qt::ISODateWithMs);

    const QLocale englishLocale(
        QLocale::English);

    QSqlQuery insert(database);

    insert.prepare(R"SQL(
        INSERT INTO DIM_ZAMAN
        (
            tam_zaman,
            tarih,
            saat,
            gun,
            ay,
            yil,
            mevsim,
            haftanin_gunu,
            gunduz_gece
        )
        VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?)
        ON CONFLICT(tam_zaman) DO NOTHING
    )SQL");

    insert.addBindValue(timestampText);

    insert.addBindValue(
        date.toString(Qt::ISODate));

    insert.addBindValue(
        time.toString("HH:mm:ss"));

    insert.addBindValue(date.day());

    insert.addBindValue(date.month());

    insert.addBindValue(date.year());

    insert.addBindValue(measurement.season);

    insert.addBindValue(
        englishLocale.dayName(
            date.dayOfWeek(),
            QLocale::LongFormat));

    insert.addBindValue(measurement.timeOfDay);

    if (!executeQuery(insert, errorMessage))
    {
        return -1;
    }

    QSqlQuery select(database);

    select.prepare(R"SQL(
        SELECT zaman_key
        FROM DIM_ZAMAN
        WHERE tam_zaman = ?
    )SQL");

    select.addBindValue(timestampText);

    return readKey(select, errorMessage);
}

// =====================================================
// Greenhouse Dimension
// =====================================================

qint64 DatabaseManager::getGreenhouseKey(
    const Measurement &measurement,
    QString *errorMessage)
{
    const QString greenhouse =
        measurement.greenhouse;

    QString greenhouseId = greenhouse;

    if (greenhouse == "Greenhouse 1")
    {
        greenhouseId = "GH001";
    }
    else if (greenhouse == "Greenhouse 2")
    {
        greenhouseId = "GH002";
    }
    else if (greenhouse == "Greenhouse 3")
    {
        greenhouseId = "GH003";
    }

    QSqlQuery insert(database);

    insert.prepare(R"SQL(
        INSERT INTO DIM_SERA
        (
            sera_id,
            sera_adi,
            konum,
            alan_m2
        )
        VALUES (?, ?, ?, ?)
        ON CONFLICT(sera_id) DO NOTHING
    )SQL");

    insert.addBindValue(greenhouseId);

    insert.addBindValue(greenhouse);

    insert.addBindValue("Virtual Greenhouse");

    // No physical greenhouse area is available.
    insert.addBindValue(QVariant());

    if (!executeQuery(insert, errorMessage))
    {
        return -1;
    }

    QSqlQuery select(database);

    select.prepare(R"SQL(
        SELECT sera_key
        FROM DIM_SERA
        WHERE sera_id = ?
    )SQL");

    select.addBindValue(greenhouseId);

    return readKey(select, errorMessage);
}

// =====================================================
// Plant Dimension
// =====================================================

qint64 DatabaseManager::getPlantKey(
    const Measurement &measurement,
    QString *errorMessage)
{
    const QString variety =
        "Generic Variety";

    QSqlQuery insert(database);

    insert.prepare(R"SQL(
        INSERT INTO DIM_BITKI
        (
            bitki_turu,
            cesit,
            gelisim_evresi
        )
        VALUES (?, ?, ?)
        ON CONFLICT
        (
            bitki_turu,
            cesit,
            gelisim_evresi
        )
        DO NOTHING
    )SQL");

    insert.addBindValue(
        measurement.plantType);

    insert.addBindValue(variety);

    insert.addBindValue(
        measurement.growthStage);

    if (!executeQuery(insert, errorMessage))
    {
        return -1;
    }

    QSqlQuery select(database);

    select.prepare(R"SQL(
        SELECT bitki_key
        FROM DIM_BITKI
        WHERE bitki_turu = ?
          AND cesit = ?
          AND gelisim_evresi = ?
    )SQL");

    select.addBindValue(
        measurement.plantType);

    select.addBindValue(variety);

    select.addBindValue(
        measurement.growthStage);

    return readKey(select, errorMessage);
}

// =====================================================
// Sensor Dimension
// =====================================================

qint64 DatabaseManager::getSensorKey(
    const Measurement &measurement,
    QString *errorMessage)
{
    QSqlQuery insert(database);

    insert.prepare(R"SQL(
        INSERT INTO DIM_SENSOR
        (
            sensor_adi,
            sensor_tipi,
            kaynak
        )
        VALUES (?, ?, ?)
        ON CONFLICT(sensor_adi, kaynak)
        DO NOTHING
    )SQL");

    insert.addBindValue(
        measurement.stationId);

    insert.addBindValue(
        "Virtual Environmental Station");

    insert.addBindValue("synthetic");

    if (!executeQuery(insert, errorMessage))
    {
        return -1;
    }

    QSqlQuery select(database);

    select.prepare(R"SQL(
        SELECT sensor_key
        FROM DIM_SENSOR
        WHERE sensor_adi = ?
          AND kaynak = ?
    )SQL");

    select.addBindValue(
        measurement.stationId);

    select.addBindValue("synthetic");

    return readKey(select, errorMessage);
}

// =====================================================
// Insert Fact Record
// =====================================================

bool DatabaseManager::insertFactRecord(
    const Measurement &measurement,
    qint64 timeKey,
    qint64 greenhouseKey,
    qint64 plantKey,
    qint64 sensorKey,
    bool &inserted,
    QString *errorMessage)
{
    inserted = false;

    QSqlQuery query(database);

    query.prepare(R"SQL(
        INSERT INTO FACT_SENSOR_OLCUM
        (
            zaman_key,
            sera_key,
            bitki_key,
            sensor_key,

            sicaklik,
            ortam_nemi,
            toprak_nemi,
            toprak_sicakligi,
            ph,
            isik,
            yaprak_islak,
            risk
        )
        VALUES
        (
            ?, ?, ?, ?,
            ?, ?, ?, ?,
            ?, ?, ?, ?
        )
        ON CONFLICT(zaman_key, sensor_key)
        DO NOTHING
    )SQL");

    query.addBindValue(timeKey);

    query.addBindValue(greenhouseKey);

    query.addBindValue(plantKey);

    query.addBindValue(sensorKey);

    query.addBindValue(
        measurement.airTemperature);

    query.addBindValue(
        measurement.airHumidity);

    query.addBindValue(
        measurement.soilMoisture);

    query.addBindValue(
        measurement.soilTemperature);

    query.addBindValue(
        measurement.soilPh);

    query.addBindValue(
        measurement.lightIntensity);

    query.addBindValue(
        measurement.leafWetness);

    query.addBindValue(
        measurement.risk);

    if (!executeQuery(query, errorMessage))
    {
        return false;
    }

    inserted =
        query.numRowsAffected() == 1;

    return true;
}

// =====================================================
// Irrigation Event
// =====================================================

bool DatabaseManager::insertIrrigationEvent(
    qint64 timeKey,
    qint64 sensorKey,
    QString *errorMessage)
{
    QSqlQuery query(database);

    query.prepare(R"SQL(
        INSERT INTO IRRIGATION_EVENTS
        (
            zaman_key,
            sensor_key
        )
        VALUES (?, ?)
        ON CONFLICT(zaman_key, sensor_key)
        DO NOTHING
    )SQL");

    query.addBindValue(timeKey);

    query.addBindValue(sensorKey);

    return executeQuery(
        query,
        errorMessage);
}

// =====================================================
// Load Cleaned Measurements
// =====================================================

bool DatabaseManager::loadMeasurements(
    const QVector<Measurement> &measurements,
    DatabaseStatistics &statistics,
    QString *errorMessage)
{
    statistics = DatabaseStatistics{};

    if (errorMessage != nullptr)
    {
        errorMessage->clear();
    }

    if (!isOpen())
    {
        setError(
            errorMessage,
            "Database is not open.");

        return false;
    }

    if (measurements.isEmpty())
    {
        setError(
            errorMessage,
            "No measurements to load.");

        return false;
    }

    if (!database.transaction())
    {
        setError(
            errorMessage,
            database.lastError().text());

        return false;
    }

    DatabaseStatistics pendingStatistics;

    pendingStatistics.inputRecords =
        measurements.size();

    int initialCount = 0;

    if (!countRows(
            "FACT_SENSOR_OLCUM",
            initialCount,
            errorMessage))
    {
        database.rollback();

        return false;
    }

    for (const Measurement &measurement :
         measurements)
    {
        // Check measurement identity.
        if (!measurement.timestamp.isValid() ||
            measurement.stationId.trimmed().isEmpty() ||
            measurement.greenhouse.trimmed().isEmpty() ||
            measurement.plantType.trimmed().isEmpty() ||
            measurement.growthStage.trimmed().isEmpty() ||
            measurement.source != "synthetic")
        {
            setError(
                errorMessage,
                "Invalid measurement metadata.");

            database.rollback();

            return false;
        }

        // Check whether this measurement already exists.
        {
            QSqlQuery existing(database);

            existing.prepare(R"SQL(
                SELECT 1
                FROM FACT_SENSOR_OLCUM AS f

                JOIN DIM_ZAMAN AS z
                    ON f.zaman_key = z.zaman_key

                JOIN DIM_SENSOR AS s
                    ON f.sensor_key = s.sensor_key

                WHERE z.tam_zaman = ?
                  AND s.sensor_adi = ?
                  AND s.kaynak = 'synthetic'
            )SQL");

            existing.addBindValue(
                measurement.timestamp.toUTC()
                    .toString(Qt::ISODateWithMs));

            existing.addBindValue(
                measurement.stationId);

            if (!executeQuery(
                    existing,
                    errorMessage))
            {
                database.rollback();

                return false;
            }

            if (existing.next())
            {
                ++pendingStatistics.skippedRecords;

                continue;
            }
        }

        // Create or find dimension records.
        const qint64 timeKey =
            getTimeKey(
                measurement,
                errorMessage);

        if (timeKey <= 0)
        {
            database.rollback();

            return false;
        }

        const qint64 greenhouseKey =
            getGreenhouseKey(
                measurement,
                errorMessage);

        if (greenhouseKey <= 0)
        {
            database.rollback();

            return false;
        }

        const qint64 plantKey =
            getPlantKey(
                measurement,
                errorMessage);

        if (plantKey <= 0)
        {
            database.rollback();

            return false;
        }

        const qint64 sensorKey =
            getSensorKey(
                measurement,
                errorMessage);

        if (sensorKey <= 0)
        {
            database.rollback();

            return false;
        }

        // Insert the fact record.
        bool inserted = false;

        if (!insertFactRecord(
                measurement,
                timeKey,
                greenhouseKey,
                plantKey,
                sensorKey,
                inserted,
                errorMessage))
        {
            database.rollback();

            return false;
        }

        if (inserted)
        {
            ++pendingStatistics.insertedRecords;

            if (measurement.irrigationEvent)
            {
                if (!insertIrrigationEvent(
                        timeKey,
                        sensorKey,
                        errorMessage))
                {
                    database.rollback();

                    return false;
                }
            }
        }
        else
        {
            ++pendingStatistics.skippedRecords;
        }
    }

    // Read final table counts.
    if (!getStatistics(
            pendingStatistics,
            errorMessage))
    {
        database.rollback();

        return false;
    }

    // Validate the load operation.
    if (pendingStatistics.inputRecords !=
            pendingStatistics.insertedRecords +
                pendingStatistics.skippedRecords ||

            pendingStatistics.totalMeasurements !=
            initialCount +
                pendingStatistics.insertedRecords)
    {
        setError(
            errorMessage,
            "Database record count validation failed.");

        database.rollback();

        return false;
    }

    if (!database.commit())
    {
        setError(
            errorMessage,
            database.lastError().text());

        database.rollback();

        return false;
    }

    statistics = pendingStatistics;

    return true;
}

// =====================================================
// Read Measurements Using Star Schema
// =====================================================

bool DatabaseManager::getAllMeasurements(
    QVector<Measurement> &measurements,
    QString *errorMessage) const
{
    measurements.clear();

    if (!isOpen())
    {
        setError(
            errorMessage,
            "Database is not open.");

        return false;
    }

    QSqlQuery query(database);

    query.prepare(R"SQL(
        SELECT
            f.olcum_key,
            z.tam_zaman,
            g.sera_adi,
            s.sensor_adi,
            b.bitki_turu,
            b.gelisim_evresi,

            f.sicaklik,
            f.ortam_nemi,
            f.toprak_nemi,
            f.toprak_sicakligi,
            f.ph,
            f.isik,
            f.yaprak_islak,

            z.gunduz_gece,
            z.mevsim,

            CASE
                WHEN i.event_key IS NULL THEN 0
                ELSE 1
            END,

            s.kaynak,
            f.risk

        FROM FACT_SENSOR_OLCUM AS f

        INNER JOIN DIM_ZAMAN AS z
            ON f.zaman_key = z.zaman_key

        INNER JOIN DIM_SERA AS g
            ON f.sera_key = g.sera_key

        INNER JOIN DIM_BITKI AS b
            ON f.bitki_key = b.bitki_key

        INNER JOIN DIM_SENSOR AS s
            ON f.sensor_key = s.sensor_key

        LEFT JOIN IRRIGATION_EVENTS AS i
            ON f.zaman_key = i.zaman_key
           AND f.sensor_key = i.sensor_key

        ORDER BY
            z.tam_zaman,
            s.sensor_adi
    )SQL");

    if (!executeQuery(query, errorMessage))
    {
        return false;
    }

    while (query.next())
    {
        Measurement measurement;

        measurement.id =
            query.value(0).toInt();

        measurement.timestamp =
            QDateTime::fromString(
                query.value(1).toString(),
                Qt::ISODateWithMs);

        measurement.greenhouse =
            query.value(2).toString();

        measurement.stationId =
            query.value(3).toString();

        measurement.plantType =
            query.value(4).toString();

        measurement.growthStage =
            query.value(5).toString();

        measurement.airTemperature =
            query.value(6).toDouble();

        measurement.airHumidity =
            query.value(7).toDouble();

        measurement.soilMoisture =
            query.value(8).toDouble();

        measurement.soilTemperature =
            query.value(9).toDouble();

        measurement.soilPh =
            query.value(10).toDouble();

        measurement.lightIntensity =
            query.value(11).toDouble();

        measurement.leafWetness =
            query.value(12).toInt();

        measurement.timeOfDay =
            query.value(13).toString();

        measurement.season =
            query.value(14).toString();

        measurement.irrigationEvent =
            query.value(15).toInt() == 1;

        measurement.source =
            query.value(16).toString();

        measurement.risk =
            query.value(17).toString();

        measurements.append(measurement);
    }

    if (query.lastError().isValid())
    {
        setError(
            errorMessage,
            query.lastError().text());

        measurements.clear();

        return false;
    }

    return true;
}

// =====================================================
// Count Table Rows
// =====================================================

bool DatabaseManager::countRows(
    const QString &tableName,
    int &count,
    QString *errorMessage) const
{
    count = 0;

    const QStringList allowedTables = {
        "DIM_ZAMAN",
        "DIM_SERA",
        "DIM_BITKI",
        "DIM_SENSOR",
        "FACT_SENSOR_OLCUM",
        "IRRIGATION_EVENTS"
    };

    if (!allowedTables.contains(tableName))
    {
        setError(
            errorMessage,
            "Invalid table name.");

        return false;
    }

    QSqlQuery query(database);

    if (!query.exec(
            "SELECT COUNT(*) FROM " + tableName))
    {
        setError(
            errorMessage,
            query.lastError().text());

        return false;
    }

    if (!query.next())
    {
        setError(
            errorMessage,
            "Unable to read table count.");

        return false;
    }

    count = query.value(0).toInt();

    return true;
}

// =====================================================
// Database Statistics
// =====================================================

bool DatabaseManager::getStatistics(
    DatabaseStatistics &statistics,
    QString *errorMessage) const
{
    if (!isOpen())
    {
        setError(
            errorMessage,
            "Database is not open.");

        return false;
    }

    return

        countRows(
            "FACT_SENSOR_OLCUM",
            statistics.totalMeasurements,
            errorMessage) &&

        countRows(
            "DIM_ZAMAN",
            statistics.timeDimensionRecords,
            errorMessage) &&

        countRows(
            "DIM_SERA",
            statistics.greenhouseDimensionRecords,
            errorMessage) &&

        countRows(
            "DIM_BITKI",
            statistics.plantDimensionRecords,
            errorMessage) &&

        countRows(
            "DIM_SENSOR",
            statistics.sensorDimensionRecords,
            errorMessage);
}
