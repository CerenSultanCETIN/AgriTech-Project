#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QPushButton>
#include <QWidget>
#include <QList>
#include <QVector>
#include <QString>
#include <QDate>

#include <QtCharts/QChartView>
#include <QStringList>
#include <QImage>

#include "reportmanager.h"
#include "measurement.h"
#include "datagenerator.h"
#include "etlmanager.h"
#include "databasemanager.h"
#include "kddmanager.h"
#include "modelmanager.h"
#include "plantanalysismanager.h"

QT_BEGIN_NAMESPACE
namespace Ui
{
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:

    explicit MainWindow(
        QWidget *parent = nullptr
        );

    ~MainWindow();

private:

    Ui::MainWindow *ui;

    // Navigation
    QList<QPushButton *> sidebarButtons;

    void setupNavigation();

    void navigateToPage(
        QWidget *page,
        QPushButton *activeButton
        );

    void updateSidebarStyle(
        QPushButton *activeButton
        );

    // Synthetic Data Generator
    DataGenerator dataGenerator;

    QVector<Measurement> generatedMeasurements;

    void setupDataGenerator();

    GeneratorSettings readGeneratorSettings() const;

    void generateSyntheticData();

    void populateGeneratedDataTable();

    void exportGeneratedData();

    void clearGeneratedData();

    void updateGeneratorStatus(
        const QString &message,
        bool success = true
        );

    QString getDataDirectory() const;

    QString createSimulationId(
        const GeneratorSettings &settings
        ) const;

    // ETL
    ETLManager etlManager;

    QVector<Measurement> cleanedMeasurements;

    ETLStatistics etlStatistics;

    bool runETL(
        const QString &rawFilePath,
        const GeneratorSettings &settings
        );

    void printETLStatistics() const;

    // Database
    DatabaseManager databaseManager;

    DatabaseStatistics databaseStatistics;

    bool initializeDatabase();

    bool loadCleanedMeasurements();

    void printDatabaseStatistics() const;

    // Dashboard
    QVector<Measurement> warehouseMeasurements;

    QVector<Measurement> filteredDashboardMeasurements;

    bool warehouseDataAvailable = false;

    QtCharts::QChartView *airTempChartView = nullptr;

    QtCharts::QChartView *airHumidityChartView = nullptr;

    QtCharts::QChartView *soilMoistureChartView = nullptr;

    void setupDashboard();

    bool refreshWarehouseMeasurements();

    void updateDashboard();

    void updateEnvironmentalMeasurements();

    void resetDashboard();

    void setupGreenhouseFilter();

    void applyDashboardFilter();

    void setupDashboardCharts();

    void updateDashboardCharts();

    QtCharts::QChartView *createDashboardChartView(
        QWidget *parentFrame
        );

    void populateTrendChart(
        QtCharts::QChartView *chartView,
        const QString &title,
        const QString &unit,
        double Measurement::*measurementField
        );

    void clearDashboardCharts();

    // Measurement History
    struct HistoryFilterSettings
    {
        QString greenhouse = "All Greenhouses";

        QString plantType = "All Plants";

        QString growthStage = "All Stages";

        QString riskStatus = "All Statuses";

        QDate startDate;

        QDate endDate;

        bool useFullDateRange = true;
    };

    HistoryFilterSettings appliedHistoryFilters;

    QVector<Measurement> historyMeasurements;

    void setupMeasurementHistory();

    void updateMeasurementHistory();

    void populateHistoryTable();

    void updateHistoryStatus(
        const QString &message,
        bool success = true
        );

    void setupHistoryFilters();

    void applyHistoryFilters();

    void resetHistoryFilters();

    void filterHistoryMeasurements();

    void updateHistoryDateRange(
        bool resetSelection = false
        );

    // KDD
    KDDManager kddManager;

    KDDResult kddResult;

    KDDSettings kddSettings;

    void setupKDD();

    bool prepareKDDDataset();

    void printKDDStatistics() const;

    void printDatasetSplitStatistics() const;

    void printNormalizationStatistics() const;

    // Machine Learning
    ModelManager modelManager;

    ModelSettings modelSettings;

    ModelAnalysisResult modelAnalysisResult;

    bool runModelAnalysis();

    void printModelResult(
        const ModelResult &result
        ) const;

    void printModelAnalysisResults() const;

    // Model Analysis GUI
    void setupModelAnalysis();

    void updateModelRecordCount();

    void resetModelAnalysis();

    void executeModelAnalysis();

    void updateModelAnalysisResults();

    void updateModelStatus(
        const QString &message,
        bool success = true
        );

    // Model Comparison Chart
    QtCharts::QChartView *modelComparisonChartView = nullptr;

    void setupModelComparisonChart();

    void updateModelComparisonChart();

    void clearModelComparisonChart();
    // Risk Prediction

    PredictionResult predictionResult;

    void setupRiskPrediction();

    Measurement readPredictionMeasurements() const;

    void predictPlantRisk();

    void displayPredictionResult();

    void resetPredictionValues();

    void clearPredictionResults();

    void onPredictionInputChanged();

    void updatePredictionStatus(
        const QString &message,
        bool success = true
        );

    QStringList validatePredictionTrainingRange(
        const Measurement &measurement
        ) const;

    // =================================================
    // Plant Image Analysis
    // =================================================

    PlantAnalysisManager plantAnalysisManager;

    PlantAnalysisResult plantAnalysisResult;

    cv::Mat uploadedPlantImage;

    QString uploadedPlantImagePath;

    void setupPlantAnalysis();

    void uploadPlantImage();

    void analyzePlantImage();

    void clearPlantImage();

    void clearPlantAnalysisResults();

    void displayPlantAnalysisResults();

    void updateLeafColorChart();

    void updatePlantImageStatus(
        const QString &message,
        bool success = true
        );

    static QImage convertMatToQImage(
        const cv::Mat &image
        );

    // =================================================
    // Reports and Analytics
    // =================================================

    ReportManager reportManager;

    ReportResult currentReport;


    void setupReports();

    void generateReport();
    ReportResult generateFeatureImportanceReport();


    void exportReport();

    void clearReportResults();

    void populateReportTable();

    void updateReportChart();

    void displayReportResults();

    void updateReportStatus(
        const QString &message,
        bool success = true
        );
};



#endif // MAINWINDOW_H
