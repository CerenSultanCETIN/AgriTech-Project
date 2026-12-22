#include "reportmanager.h"

#include <QFile>
#include <QTextStream>
#include <QMap>
#include <QDateTime>
#include <QPair>

#include <algorithm>
#include <cmath>

// =====================================================
// Report Topics
// =====================================================

QStringList ReportManager::reportTopics()
{
    return {
        "Temperature and Risk",
        "Day and Night Analysis",
        "Monthly and Greenhouse Risk",
        "Growth Stage Analysis",
        "Soil Moisture After Irrigation",
        "Temperature Difference and Risk",
        "Fungal Risk Analysis",
        "Feature Importance",
        "Prediction Performance",
        "Model Comparison"
    };
}

// =====================================================
// Helper Functions
// =====================================================

double ReportManager::calculatePercentage(
    int count,
    int total)
{
    if (total <= 0)
    {
        return 0.0;
    }

    return 100.0 *
           static_cast<double>(count) /
           static_cast<double>(total);
}

QString ReportManager::formatNumber(
    double value)
{
    return QString::number(value, 'f', 2);
}

QString ReportManager::escapeCsv(
    const QString &value)
{
    QString escaped = value;

    escaped.replace("\"", "\"\"");

    return "\"" + escaped + "\"";
}

// =====================================================
// Generate Report
// =====================================================

ReportResult ReportManager::generateReport(
    const QString &topic,
    const QString &greenhouse,
    const QVector<Measurement> &measurements,
    const ModelAnalysisResult &modelAnalysis
    ) const
{
    ReportResult result;

    result.title = topic;

    // =================================================
    // Model-Based Reports
    // =================================================

    if (topic == "Model Comparison" ||
        topic == "Prediction Performance")
    {
        if (!modelAnalysis.success)
        {
            result.errorMessage =
                "Run Model Analysis first.";

            return result;
        }

        const QVector<ModelResult> models = {
            modelAnalysis.decisionTreeResult,
            modelAnalysis.knnResult,
            modelAnalysis.svmResult
        };

        if (topic == "Model Comparison")
        {
            result.headers = QStringList{
                "Model",
                "Accuracy (%)",
                "Precision (%)",
                "Recall (%)",
                "F1-Score (%)"
            };

            result.seriesNames = QStringList{
                "Accuracy",
                "Precision",
                "Recall",
                "F1-Score"
            };

            result.seriesValues.resize(4);

            result.yAxisTitle = "Score (%)";

            for (const ModelResult &model : models)
            {
                if (!model.success)
                {
                    continue;
                }

                const double accuracy =
                    model.metrics.accuracy * 100.0;

                const double precision =
                    model.metrics.precision * 100.0;

                const double recall =
                    model.metrics.recall * 100.0;

                const double f1 =
                    model.metrics.f1Score * 100.0;

                result.categories.append(
                    model.modelName);

                result.rows.append(QStringList{
                    model.modelName,
                    formatNumber(accuracy),
                    formatNumber(precision),
                    formatNumber(recall),
                    formatNumber(f1)
                });

                result.seriesValues[0].append(accuracy);
                result.seriesValues[1].append(precision);
                result.seriesValues[2].append(recall);
                result.seriesValues[3].append(f1);
            }

            if (modelAnalysis.bestModel.success)
            {
                result.summary =
                    QString(
                        "Selected model: %1. "
                        "F1-Score: %2%. "
                        "Results are based on the "
                        "current model evaluation dataset."
                        )
                        .arg(modelAnalysis.bestModel.modelName)
                        .arg(formatNumber(
                            modelAnalysis.bestModel.metrics
                                .f1Score * 100.0));
            }
            else
            {
                result.summary =
                    "Comparison of trained models.";
            }
        }
        else
        {
            result.headers = QStringList{
                "Model",
                "True Positive",
                "True Negative",
                "False Positive",
                "False Negative"
            };

            result.seriesNames = QStringList{
                "True Positive",
                "True Negative",
                "False Positive",
                "False Negative"
            };

            result.seriesValues.resize(4);

            result.yAxisTitle = "Record Count";

            for (const ModelResult &model : models)
            {
                if (!model.success)
                {
                    continue;
                }

                const ConfusionMatrix &cm =
                    model.metrics.confusionMatrix;

                result.categories.append(
                    model.modelName);

                result.rows.append(QStringList{
                    model.modelName,
                    QString::number(cm.truePositive),
                    QString::number(cm.trueNegative),
                    QString::number(cm.falsePositive),
                    QString::number(cm.falseNegative)
                });

                result.seriesValues[0].append(
                    cm.truePositive);

                result.seriesValues[1].append(
                    cm.trueNegative);

                result.seriesValues[2].append(
                    cm.falsePositive);

                result.seriesValues[3].append(
                    cm.falseNegative);
            }

            result.summary =
                "Confusion matrix comparison. "
                "At Risk is the positive class.";
        }

        result.success = !result.rows.isEmpty();

        if (!result.success)
        {
            result.errorMessage =
                "No successful model results available.";
        }
        else
        {
            result.summary +=
                " Model reports use the complete "
                "evaluation scope, not the greenhouse filter.";
        }

        return result;
    }

    // =================================================
    // Filter Warehouse Measurements
    // =================================================

    QVector<Measurement> filtered;

    for (const Measurement &measurement : measurements)
    {
        if (greenhouse == "All Greenhouses" ||
            measurement.greenhouse == greenhouse)
        {
            filtered.append(measurement);
        }
    }

    if (filtered.isEmpty())
    {
        result.errorMessage =
            "No measurements available for this report.";

        return result;
    }

    // =================================================
    // Feature Importance
    // =================================================

    if (topic == "Feature Importance")
    {
        result.errorMessage =
            "Model feature importance is not "
            "available yet.";

        return result;
    }

    // =================================================
    // Soil Moisture After Irrigation
    // =================================================

    if (topic == "Soil Moisture After Irrigation")
    {
        QMap<QString, QVector<Measurement>> groups;

        for (const Measurement &measurement : filtered)
        {
            groups[measurement.stationId].append(
                measurement);
        }

        const QVector<int> offsets = {
            0, 15, 30, 60, 120
        };

        QVector<double> sums(offsets.size(), 0.0);

        QVector<int> counts(offsets.size(), 0);

        for (auto it = groups.begin();
             it != groups.end();
             ++it)
        {
            QVector<Measurement> &records = it.value();

            std::sort(
                records.begin(),
                records.end(),
                [](const Measurement &a,
                   const Measurement &b)
                {
                    return a.timestamp < b.timestamp;
                }
                );

            for (int i = 0; i < records.size(); ++i)
            {
                if (!records[i].irrigationEvent)
                {
                    continue;
                }

                for (int j = 0; j < offsets.size(); ++j)
                {
                    const QDateTime target =
                        records[i].timestamp.addSecs(
                            offsets[j] * 60);

                    for (int k = i;
                         k < records.size();
                         ++k)
                    {
                        if (k > i &&
                            records[k].irrigationEvent)
                        {
                            break;
                        }

                        if (records[k].timestamp > target)
                        {
                            break;
                        }

                        if (records[k].timestamp == target)
                        {
                            sums[j] +=
                                records[k].soilMoisture;

                            ++counts[j];

                            break;
                        }
                    }
                }
            }
        }

        result.headers = QStringList{
            "Minutes After Irrigation",
            "Samples",
            "Average Soil Moisture (%)"
        };

        result.seriesNames = QStringList{
            "Average Soil Moisture"
        };

        result.seriesValues.resize(1);

        result.yAxisTitle = "Soil Moisture (%)";

        for (int i = 0; i < offsets.size(); ++i)
        {
            if (counts[i] == 0)
            {
                continue;
            }

            const double average =
                sums[i] / counts[i];

            const QString category =
                QString::number(offsets[i]);

            result.categories.append(category);

            result.rows.append(QStringList{
                category,
                QString::number(counts[i]),
                formatNumber(average)
            });

            result.seriesValues[0].append(average);
        }

        result.summary =
            "Average soil moisture at recorded "
            "time offsets after irrigation. "
            "Measurements are matched within "
            "the same station and simulation.";

        result.success = !result.rows.isEmpty();

        if (!result.success)
        {
            result.errorMessage =
                "No irrigation measurements available.";
        }

        return result;
    }

    // =================================================
    // Group-Based Environmental Reports
    // =================================================

    struct GroupStatistics
    {
        int total = 0;

        int healthy = 0;

        int atRisk = 0;
    };

    QMap<QString, GroupStatistics> groups;

    for (const Measurement &measurement : filtered)
    {
        QString category;

        if (topic == "Temperature and Risk")
        {
            const int lower =
                static_cast<int>(
                    std::floor(
                        measurement.airTemperature / 5.0
                        )
                    ) * 5;

            category = QString("%1 to %2 C")
                           .arg(lower)
                           .arg(lower + 5);
        }
        else if (topic == "Day and Night Analysis")
        {
            category = measurement.timeOfDay;
        }
        else if (topic == "Monthly and Greenhouse Risk")
        {
            category =
                measurement.timestamp.toString("yyyy-MM")
                + " / " +
                measurement.greenhouse;
        }
        else if (topic == "Growth Stage Analysis")
        {
            category = measurement.growthStage;
        }
        else if (topic == "Temperature Difference and Risk")
        {
            const double difference =
                measurement.airTemperature -
                measurement.soilTemperature;

            const int lower =
                static_cast<int>(
                    std::floor(difference / 2.0)
                    ) * 2;

            category = QString("%1 to %2 C")
                           .arg(lower)
                           .arg(lower + 2);
        }
        else if (topic == "Fungal Risk Analysis")
        {
            const bool fungalConditions =
                measurement.airHumidity >= 85.0 &&
                measurement.airTemperature >= 18.0 &&
                measurement.airTemperature <= 30.0 &&
                measurement.leafWetness == 1;

            category = fungalConditions
                           ? "Fungal Conditions"
                           : "Other Conditions";
        }
        else
        {
            result.errorMessage =
                "Unsupported report topic.";

            return result;
        }

        GroupStatistics &statistics =
            groups[category];

        ++statistics.total;

        if (measurement.risk == "At Risk")
        {
            ++statistics.atRisk;
        }
        else
        {
            ++statistics.healthy;
        }
    }

    result.headers = QStringList{
        "Category",
        "Total Records",
        "Healthy",
        "At Risk",
        "Risk Rate (%)"
    };

    result.seriesNames = QStringList{
        "Risk Rate"
    };

    result.seriesValues.resize(1);

    result.yAxisTitle = "Risk Rate (%)";

    QStringList orderedCategories = groups.keys();

    // Sort numerical temperature intervals.

    if (topic == "Temperature and Risk" ||
        topic == "Temperature Difference and Risk")
    {
        std::sort(
            orderedCategories.begin(),
            orderedCategories.end(),
            [](const QString &a, const QString &b)
            {
                return a.section(' ', 0, 0).toInt() <
                       b.section(' ', 0, 0).toInt();
            }
            );
    }

    // Sort plant growth stages chronologically.

    if (topic == "Growth Stage Analysis")
    {
        const QStringList stages = {
            "Seedling",
            "Vegetative",
            "Flowering",
            "Fruiting"
        };

        orderedCategories.clear();

        for (const QString &stage : stages)
        {
            if (groups.contains(stage))
            {
                orderedCategories.append(stage);
            }
        }
    }

    double highestRiskRate = -1.0;

    QString highestRiskCategory;

    int totalRiskRecords = 0;

    for (const QString &category : orderedCategories)
    {
        const GroupStatistics statistics =
            groups.value(category);

        const double riskRate =
            calculatePercentage(
                statistics.atRisk,
                statistics.total
                );

        result.categories.append(category);

        result.rows.append(QStringList{
            category,
            QString::number(statistics.total),
            QString::number(statistics.healthy),
            QString::number(statistics.atRisk),
            formatNumber(riskRate)
        });

        result.seriesValues[0].append(riskRate);

        totalRiskRecords += statistics.atRisk;

        if (riskRate > highestRiskRate)
        {
            highestRiskRate = riskRate;

            highestRiskCategory = category;
        }
    }

    result.summary = QString(
                         "Analyzed %1 measurements. "
                         "Overall risk rate: %2%. "
                         "Highest observed group risk rate: "
                         "%3 (%4%)."
                         )
                         .arg(filtered.size())
                         .arg(formatNumber(
                             calculatePercentage(
                                 totalRiskRecords,
                                 filtered.size()
                                 )
                             ))
                         .arg(highestRiskCategory)
                         .arg(formatNumber(highestRiskRate));

    if (topic == "Fungal Risk Analysis")
    {
        result.summary +=
            " Fungal conditions are defined by "
            "humidity >= 85%, temperature "
            "between 18 and 30 C, and wet leaves. "
            "This is not a confirmed fungal diagnosis.";
    }

    result.success = !result.rows.isEmpty();

    if (!result.success)
    {
        result.errorMessage =
            "No report results available.";
    }

    return result;
}

// =====================================================
// CSV Export
// =====================================================

bool ReportManager::exportCsv(
    const ReportResult &result,
    const QString &filePath,
    QString *errorMessage
    ) const
{
    if (errorMessage)
    {
        errorMessage->clear();
    }

    if (!result.success || result.rows.isEmpty())
    {
        if (errorMessage)
        {
            *errorMessage =
                "No report available for export.";
        }

        return false;
    }

    QFile file(filePath);

    if (!file.open(
            QIODevice::WriteOnly |
            QIODevice::Text))
    {
        if (errorMessage)
        {
            *errorMessage = file.errorString();
        }

        return false;
    }

    QTextStream stream(&file);

    stream.setCodec("UTF-8");

    auto writeRow =
        [&stream](const QStringList &row)
    {
        QStringList escaped;

        for (const QString &value : row)
        {
            escaped.append(
                ReportManager::escapeCsv(value));
        }

        stream << escaped.join(",") << "\n";
    };

    writeRow(result.headers);

    for (const QStringList &row : result.rows)
    {
        writeRow(row);
    }

    stream.flush();

    if (stream.status() != QTextStream::Ok ||
        !file.flush())
    {
        if (errorMessage)
        {
            *errorMessage =
                "Unable to write report file.";
        }

        return false;
    }

    file.close();

    return true;
}
