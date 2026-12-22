#ifndef REPORTMANAGER_H
#define REPORTMANAGER_H

#include <QString>
#include <QStringList>
#include <QVector>

#include "measurement.h"
#include "modelmanager.h"

struct ReportResult
{
    QString title;

    QStringList headers;

    QVector<QStringList> rows;

    QStringList categories;

    QStringList seriesNames;

    QVector<QVector<double>> seriesValues;

    QString yAxisTitle;

    QString summary;

    bool success = false;

    QString errorMessage;
};

class ReportManager
{
public:

    ReportManager() = default;

    static QStringList reportTopics();

    ReportResult generateReport(
        const QString &topic,
        const QString &greenhouse,
        const QVector<Measurement> &measurements,
        const ModelAnalysisResult &modelAnalysis
        ) const;

    bool exportCsv(
        const ReportResult &result,
        const QString &filePath,
        QString *errorMessage = nullptr
        ) const;

private:

    static double calculatePercentage(
        int count,
        int total
        );

    static QString formatNumber(
        double value
        );

    static QString escapeCsv(
        const QString &value
        );
};

#endif // REPORTMANAGER_H
