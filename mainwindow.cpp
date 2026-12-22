
#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QTableWidget>
#include <QTableWidgetItem>
#include <QHeaderView>
#include <QAbstractItemView>
#include <QFileDialog>
#include <QMessageBox>
#include <QStandardPaths>
#include <QDir>
#include <QSignalBlocker>
#include <QColor>
#include <QBrush>
#include <QVariant>
#include <QDebug>
#include <QApplication>
#include <QCursor>
#include <QFile>
#include <QCryptographicHash>
#include <QtGlobal>

#include <QtCharts/QChart>
#include <QtCharts/QChartView>
#include <QtCharts/QLineSeries>
#include <QtCharts/QDateTimeAxis>
#include <QtCharts/QValueAxis>
#include <QtCharts/QLegend>
#include <QtCharts/QBarSet>
#include <QtCharts/QBarSeries>
#include <QtCharts/QBarCategoryAxis>


#include <QVBoxLayout>
#include <QPainter>
#include <QMap>
#include <QPointF>
#include <QPen>
#include <QFont>
#include <QMargins>
#include <QSizePolicy>

#include <QBrush>
#include <QDateTime>
#include <QStringList>
#include <algorithm>
#include <limits>
#include <cmath>
#include <QDebug>
#include <QLabel>
#include <QMessageBox>
#include <QLocale>

#include <cmath>
#include <utility>
#include <QGraphicsLayout>
#include <QComboBox>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QPushButton>
#include <QCursor>

#include <QFileDialog>
#include <QFileInfo>
#include <QPixmap>
#include <QImage>
#include <QVBoxLayout>
#include <QLayoutItem>
#include <QPainter>
#include <QTableWidget>
#include <QHeaderView>
#include <QFileDialog>
#include <QMessageBox>
#include <QVBoxLayout>
#include <QPainter>

#include <QtCharts/QChart>
#include <QtCharts/QChartView>
#include <QtCharts/QBarSeries>
#include <QtCharts/QBarSet>
#include <QtCharts/QBarCategoryAxis>
#include <QtCharts/QValueAxis>
#include <QtCharts/QLineSeries>
#include <QtCharts/QLegend>

#include <algorithm>

#include <QtCharts/QChart>
#include <QtCharts/QChartView>
#include <QtCharts/QPieSeries>
#include <QtCharts/QPieSlice>

#include <opencv2/imgproc.hpp>




using namespace QtCharts;



// =====================================================
// Destructor
// =====================================================

MainWindow::~MainWindow()
{
    databaseManager.close();
    delete ui;
}

// =====================================================
// Sidebar Navigation
// =====================================================

void MainWindow::setupNavigation()
{
    sidebarButtons = {
        ui->dashboardButton,
        ui->generatorButton,
        ui->historyButton,
        ui->modelAnalysisButton,
        ui->riskPredictionButton,
        ui->plantAnalysisButton,
        ui->reportsButton
    };

    connect(
        ui->dashboardButton,
        &QPushButton::clicked,
        this,
        [this]()
        {
            navigateToPage(
                ui->dashboardPage,
                ui->dashboardButton);
        });

    connect(
        ui->generatorButton,
        &QPushButton::clicked,
        this,
        [this]()
        {
            navigateToPage(
                ui->generatorPage,
                ui->generatorButton);
        });

    connect(
        ui->historyButton,
        &QPushButton::clicked,
        this,
        [this]()
        {
            navigateToPage(
                ui->historyPage,
                ui->historyButton);
        });

    connect(
        ui->modelAnalysisButton,
        &QPushButton::clicked,
        this,
        [this]()
        {
            navigateToPage(
                ui->modelAnalysisPage,
                ui->modelAnalysisButton);
        });

    connect(
        ui->riskPredictionButton,
        &QPushButton::clicked,
        this,
        [this]()
        {
            navigateToPage(
                ui->riskPredictionPage,
                ui->riskPredictionButton);
        });

    connect(
        ui->plantAnalysisButton,
        &QPushButton::clicked,
        this,
        [this]()
        {
            navigateToPage(
                ui->plantAnalysisPage,
                ui->plantAnalysisButton);
        });

    connect(
        ui->reportsButton,
        &QPushButton::clicked,
        this,
        [this]()
        {
            navigateToPage(
                ui->reportsPage,
                ui->reportsButton);
        });
}

// =====================================================
// Navigate to Page
// =====================================================

void MainWindow::navigateToPage(
    QWidget *page,
    QPushButton *activeButton)
{
    ui->stackedWidget->setCurrentWidget(page);

    updateSidebarStyle(activeButton);
}

// =====================================================
// Sidebar Button Styles
// =====================================================

void MainWindow::updateSidebarStyle(
    QPushButton *activeButton)
{
    const QString activeStyle = R"(
        QPushButton
        {
            background-color: #246344;
            color: #FFFFFF;
            border: none;
            border-radius: 5px;
            font-size: 14px;
            font-weight: bold;
            padding: 8px;
            text-align: left;
        }

        QPushButton:hover
        {
            background-color: #43845C;
        }
    )";

    const QString inactiveStyle = R"(
        QPushButton
        {
            background-color: transparent;
            color: #173E2B;
            border: none;
            border-radius: 5px;
            font-size: 14px;
            font-weight: bold;
            padding: 8px;
            text-align: left;
        }

        QPushButton:hover
        {
            background-color: #D0E0D0;
        }

        QPushButton:pressed
        {
            background-color: #B8C9B8;
        }
    )";

    for (QPushButton *button : sidebarButtons)
    {
        if (button == activeButton)
        {
            button->setStyleSheet(activeStyle);
        }
        else
        {
            button->setStyleSheet(inactiveStyle);
        }
    }
}

// =====================================================
// Data Generator Setup
// =====================================================

void MainWindow::setupDataGenerator()
{
    // Number of records
    ui->recordCountSpinBox->setRange(
        100,
        10000);

    ui->recordCountSpinBox->setValue(2000);

    // Missing data rate
    ui->missingDataRateSpinBox->setRange(
        0,
        20);

    ui->missingDataRateSpinBox->setValue(3);

    // Random seed
    ui->randomSeedSpinBox->setRange(
        0,
        99999);

    ui->randomSeedSpinBox->setValue(42);

    // Plant types
    ui->plantTypeComboBox->clear();

    ui->plantTypeComboBox->addItems({
        "Tomato",
        "Cucumber",
        "Pepper"
    });

    // Greenhouses
    ui->generatorGreenhouseComboBox->clear();

    ui->generatorGreenhouseComboBox->addItems({
        "All Greenhouses",
        "Greenhouse 1",
        "Greenhouse 2",
        "Greenhouse 3"
    });

    // Measurement intervals
    ui->measurementIntervalComboBox->clear();

    ui->measurementIntervalComboBox->addItem(
        "5 minutes",
        5);

    ui->measurementIntervalComboBox->addItem(
        "15 minutes",
        15);

    ui->measurementIntervalComboBox->addItem(
        "30 minutes",
        30);

    ui->measurementIntervalComboBox->addItem(
        "60 minutes",
        60);

    ui->measurementIntervalComboBox
        ->setCurrentIndex(1);

    // =================================================
    // Generated Data Table
    // =================================================

    QTableWidget *table =
        ui->generatedDataTableWidget;

    const QStringList headers =
        DataGenerator::csvHeaders();

    table->setColumnCount(headers.size());

    table->setHorizontalHeaderLabels(headers);

    table->setRowCount(0);

    table->setAlternatingRowColors(true);

    table->setEditTriggers(
        QAbstractItemView::NoEditTriggers);

    table->setSelectionBehavior(
        QAbstractItemView::SelectRows);

    table->setSelectionMode(
        QAbstractItemView::SingleSelection);

    table->setSortingEnabled(false);

    table->verticalHeader()->setVisible(false);

    table->horizontalHeader()
        ->setSectionResizeMode(
            QHeaderView::Interactive);

    table->horizontalHeader()
        ->setStretchLastSection(false);

    // =================================================
    // Initial Labels
    // =================================================

    ui->generatedRecordCountLabel->setText(
        "Total Records: 0");

    ui->generatedDataSourceLabel->setText(
        "Data Source: Synthetic");

    ui->generatorStatusLabel->setText(
        "Status: Waiting for data generation.");

    ui->generatorStatusLabel->setStyleSheet(
        "color: #54765D;"
        "font-size: 12px;");

    // =================================================
    // Initial Button States
    // =================================================

    ui->generateDataButton->setEnabled(true);

    ui->exportCsvButton->setEnabled(false);

    ui->clearDataButton->setEnabled(false);

    // =================================================
    // Button Connections
    // =================================================

    connect(
        ui->generateDataButton,
        &QPushButton::clicked,
        this,
        &MainWindow::generateSyntheticData);

    connect(
        ui->exportCsvButton,
        &QPushButton::clicked,
        this,
        &MainWindow::exportGeneratedData);

    connect(
        ui->clearDataButton,
        &QPushButton::clicked,
        this,
        &MainWindow::clearGeneratedData);
}

// =====================================================
// Read Generator Settings
// =====================================================

GeneratorSettings
MainWindow::readGeneratorSettings() const
{
    GeneratorSettings settings;

    settings.recordCount =
        ui->recordCountSpinBox->value();

    settings.plantType =
        ui->plantTypeComboBox->currentText();

    settings.greenhouse =
        ui->generatorGreenhouseComboBox
            ->currentText();

    settings.intervalMinutes =
        ui->measurementIntervalComboBox
            ->currentData().toInt();

    settings.missingDataRate =
        ui->missingDataRateSpinBox->value();

    settings.randomSeed =
        ui->randomSeedSpinBox->value();

    return settings;
}

// =====================================================
// Generate Synthetic Data
// =====================================================


void MainWindow::generateSyntheticData()
{
    if (!databaseManager.isOpen())
    {
        updateGeneratorStatus(
            "Database is not available.",
            false);

        return;
    }

    const GeneratorSettings settings =
        readGeneratorSettings();

    ui->generateDataButton->setEnabled(false);

    QApplication::setOverrideCursor(
        Qt::WaitCursor);

    updateGeneratorStatus(
        "Generating synthetic data...");

    // =================================================
    // Step 1: Generate Synthetic Measurements
    // =================================================

    QVector<Measurement> newMeasurements =
        dataGenerator.generate(settings);

    if (newMeasurements.isEmpty())
    {
        QApplication::restoreOverrideCursor();

        ui->generateDataButton->setEnabled(true);

        updateGeneratorStatus(
            "Data generation failed.",
            false);

        return;
    }

    // =================================================
    // Step 2: Assign Simulation Identity
    // =================================================

    const QString simulationId =
        createSimulationId(settings);

    for (Measurement &measurement :
         newMeasurements)
    {
        measurement.stationId +=
            "_" + simulationId;
    }

    // =================================================
    // Step 3: Create Data Directory
    // =================================================

    const QString dataDirectory =
        getDataDirectory();

    if (dataDirectory.isEmpty() ||
        !QDir().mkpath(dataDirectory))
    {
        QApplication::restoreOverrideCursor();

        ui->generateDataButton->setEnabled(true);

        updateGeneratorStatus(
            "Unable to create the data directory.",
            false);

        QMessageBox::critical(
            this,
            "Directory Error",
            "The application data directory "
            "could not be created.");

        return;
    }

    // =================================================
    // Step 4: Save Raw Dataset
    // =================================================

    const QString rawFilePath =
        QDir(dataDirectory).filePath(
            "raw_data.csv");

    QString errorMessage;

    const bool saved =
        dataGenerator.exportCsv(
            newMeasurements,
            rawFilePath,
            &errorMessage);

    if (!saved)
    {
        QApplication::restoreOverrideCursor();

        ui->generateDataButton->setEnabled(true);

        updateGeneratorStatus(
            "Unable to save the raw dataset.",
            false);

        QMessageBox::critical(
            this,
            "CSV Error",
            errorMessage);

        return;
    }

    // =================================================
    // Step 5: Display Raw Measurements
    // =================================================

    generatedMeasurements =
        std::move(newMeasurements);

    cleanedMeasurements.clear();

    etlStatistics = ETLStatistics{};

    populateGeneratedDataTable();

    ui->generatedRecordCountLabel->setText(
        QString("Total Records: %1")
            .arg(generatedMeasurements.size()));

    ui->generatedDataSourceLabel->setText(
        "Data Source: Synthetic");

    ui->exportCsvButton->setEnabled(true);

    ui->clearDataButton->setEnabled(true);

    // =================================================
    // Step 6: Extract and Transform
    // =================================================

    const bool etlSuccessful =
        runETL(
            rawFilePath,
            settings);

    if (!etlSuccessful)
    {
        QApplication::restoreOverrideCursor();

        ui->generateDataButton->setEnabled(true);

        return;
    }

    // =================================================
    // Step 7: Load Cleaned Data into SQLite
    // =================================================

    const bool databaseSuccessful =
        loadCleanedMeasurements();

    QApplication::restoreOverrideCursor();

    ui->generateDataButton->setEnabled(true);

    if (!databaseSuccessful)
    {
        return;
    }

    // =================================================
    // Step 8: Display Final Results
    // =================================================

    updateGeneratorStatus(
        QString(
            "%1 records generated. "
            "%2 valid measurements. "
            "%3 new records saved.")
            .arg(etlStatistics.inputRecords)
            .arg(etlStatistics.outputRecords)
            .arg(databaseStatistics.insertedRecords));
}

// =====================================================
// Populate Generated Data Table
// =====================================================

void MainWindow::populateGeneratedDataTable()
{
    QTableWidget *table =
        ui->generatedDataTableWidget;

    const QSignalBlocker blocker(table);

    table->setUpdatesEnabled(false);

    table->setSortingEnabled(false);

    table->clearContents();

    table->setRowCount(
        generatedMeasurements.size());

    for (int row = 0;
         row < generatedMeasurements.size();
         ++row)
    {
        const Measurement &measurement =
            generatedMeasurements.at(row);

        const QStringList values =
            DataGenerator::toCsvRow(measurement);

        for (int column = 0;
             column < values.size();
             ++column)
        {
            QString displayValue =
                values.at(column);

            bool missingValue = false;

            bool invalidValue = false;

            bool pendingRisk = false;

            // Missing environmental measurements.
            if (column >= 6 &&
                column <= 12 &&
                displayValue.isEmpty())
            {
                displayValue = "Missing";

                missingValue = true;
            }

            // Risk label is assigned during ETL.
            else if (column == 17 &&
                     displayValue.isEmpty())
            {
                displayValue = "Pending ETL";

                pendingRisk = true;
            }

            // Leaf wetness display.
            else if (column == 12)
            {
                if (displayValue == "1")
                {
                    displayValue = "Wet";
                }
                else if (displayValue == "0")
                {
                    displayValue = "Dry";
                }
            }

            // Irrigation event display.
            else if (column == 15)
            {
                displayValue =
                    displayValue == "1"
                        ? "Yes"
                        : "No";
            }

            // Detect invalid environmental values.
            if (!missingValue &&
                column >= 6 &&
                column <= 11)
            {
                bool conversionSuccessful = false;

                const double numericValue =
                    values.at(column).toDouble(
                        &conversionSuccessful);

                if (!conversionSuccessful ||
                    !std::isfinite(numericValue))
                {
                    invalidValue = true;
                }
                else
                {
                    switch (column)
                    {
                    case 6:
                        invalidValue =
                            numericValue < -50.0 ||
                            numericValue > 70.0;
                        break;

                    case 7:
                        invalidValue =
                            numericValue < 0.0 ||
                            numericValue > 100.0;
                        break;

                    case 8:
                        invalidValue =
                            numericValue < 0.0 ||
                            numericValue > 100.0;
                        break;

                    case 9:
                        invalidValue =
                            numericValue < -30.0 ||
                            numericValue > 70.0;
                        break;

                    case 10:
                        invalidValue =
                            numericValue < 0.0 ||
                            numericValue > 14.0;
                        break;

                    case 11:
                        invalidValue =
                            numericValue < 0.0 ||
                            numericValue > 200000.0;
                        break;

                    default:
                        break;
                    }
                }
            }

            // Validate binary leaf wetness.
            if (column == 12 &&
                !missingValue &&
                values.at(column) != "0" &&
                values.at(column) != "1")
            {
                invalidValue = true;
            }

            QTableWidgetItem *item =
                new QTableWidgetItem(displayValue);

            item->setTextAlignment(
                Qt::AlignCenter);

            // Missing value color.
            if (missingValue)
            {
                item->setBackground(
                    QBrush(QColor("#FFF3CD")));

                item->setForeground(
                    QBrush(QColor("#856404")));
            }

            // Invalid value color.
            else if (invalidValue)
            {
                item->setBackground(
                    QBrush(QColor("#F8D7DA")));

                item->setForeground(
                    QBrush(QColor("#842029")));
            }

            // Pending risk label color.
            else if (pendingRisk)
            {
                item->setForeground(
                    QBrush(QColor("#54765D")));
            }

            table->setItem(
                row,
                column,
                item);
        }
    }

    table->resizeColumnsToContents();

    table->setUpdatesEnabled(true);

    table->scrollToTop();
}

// =====================================================
// Export Generated Data
// =====================================================

void MainWindow::exportGeneratedData()
{
    if (generatedMeasurements.isEmpty())
    {
        QMessageBox::warning(
            this,
            "Export CSV",
            "There is no generated data to export.");

        return;
    }

    const QString documentsDirectory =
        QStandardPaths::writableLocation(
            QStandardPaths::DocumentsLocation);

    const QString defaultFilePath =
        QDir(documentsDirectory).filePath(
            "agritech_synthetic_data.csv");

    QString filePath =
        QFileDialog::getSaveFileName(
            this,
            "Export Synthetic Dataset",
            defaultFilePath,
            "CSV Files (*.csv)");

    if (filePath.isEmpty())
    {
        return;
    }

    if (!filePath.endsWith(
            ".csv",
            Qt::CaseInsensitive))
    {
        filePath += ".csv";
    }

    QString errorMessage;

    const bool exported =
        dataGenerator.exportCsv(
            generatedMeasurements,
            filePath,
            &errorMessage);

    if (!exported)
    {
        updateGeneratorStatus(
            "CSV export failed.",
            false);

        QMessageBox::critical(
            this,
            "Export Error",
            errorMessage);

        return;
    }

    updateGeneratorStatus(
        "Synthetic dataset exported successfully.");

    QMessageBox::information(
        this,
        "Export Successful",
        "The synthetic dataset was exported "
        "successfully.");
}

// =====================================================
// Clear Generated Data
// =====================================================

void MainWindow::clearGeneratedData()
{
    if (generatedMeasurements.isEmpty())
    {
        return;
    }

    const QMessageBox::StandardButton answer =
        QMessageBox::question(
            this,
            "Clear Generated Data",
            "Do you want to clear the current "
            "dataset from the screen?\n\n"
            "Saved CSV files will not be deleted.",
            QMessageBox::Yes | QMessageBox::No,
            QMessageBox::No);

    if (answer != QMessageBox::Yes)
    {
        return;
    }

    // Clear raw measurements.
    generatedMeasurements.clear();

    // Clear processed measurements.
    cleanedMeasurements.clear();

    // Reset ETL statistics.
    etlStatistics = ETLStatistics{};

    // Clear generated data table.
    ui->generatedDataTableWidget
        ->clearContents();

    ui->generatedDataTableWidget
        ->setRowCount(0);

    ui->generatedRecordCountLabel->setText(
        "Total Records: 0");

    ui->generatedDataSourceLabel->setText(
        "Data Source: Synthetic");

    ui->exportCsvButton->setEnabled(false);

    ui->clearDataButton->setEnabled(false);

    updateGeneratorStatus(
        "Generated data cleared.");
}

// =====================================================
// Update Generator Status
// =====================================================

void MainWindow::updateGeneratorStatus(
    const QString &message,
    bool success)
{
    ui->generatorStatusLabel->setText(
        "Status: " + message);

    if (success)
    {
        ui->generatorStatusLabel->setStyleSheet(
            "color: #43845C;"
            "font-size: 12px;"
            "font-weight: bold;");
    }
    else
    {
        ui->generatorStatusLabel->setStyleSheet(
            "color: #B3261E;"
            "font-size: 12px;"
            "font-weight: bold;");
    }
}

// =====================================================
// Application Data Directory
// =====================================================

QString MainWindow::getDataDirectory() const
{
    const QString baseDirectory =
        QStandardPaths::writableLocation(
            QStandardPaths::GenericDataLocation);

    if (baseDirectory.isEmpty())
    {
        return QString();
    }

    return QDir(baseDirectory).filePath(
        "agritech/data");
}

// =====================================================
// ETL Operations
// =====================================================

bool MainWindow::runETL(
    const QString &rawFilePath,
    const GeneratorSettings &settings)
{
    QVector<Measurement> extractedMeasurements;

    QString errorMessage;

    const QString cleanedFilePath =
        QDir(getDataDirectory()).filePath(
            "cleaned_data.csv");

    // Remove previous cleaned dataset.
    // Prevent using stale data if ETL fails.
    if (QFile::exists(cleanedFilePath) &&
        !QFile::remove(cleanedFilePath))
    {
        updateGeneratorStatus(
            "Unable to replace the cleaned dataset.",
            false);

        return false;
    }

    // =================================================
    // Step 1: Extract
    // =================================================

    const bool extracted =
        etlManager.extractCsv(
            rawFilePath,
            extractedMeasurements,
            &errorMessage);

    if (!extracted)
    {
        updateGeneratorStatus(
            "ETL extraction failed.",
            false);

        qWarning().noquote()
            << "ETL extraction error:"
            << errorMessage;

        return false;
    }

    if (extractedMeasurements.isEmpty())
    {
        updateGeneratorStatus(
            "The extracted dataset is empty.",
            false);

        return false;
    }

    // =================================================
    // Step 2: Transform
    // =================================================

    ETLResult result =
        etlManager.transform(
            extractedMeasurements,
            settings.intervalMinutes,
            settings.randomSeed);

    etlStatistics = result.statistics;

    if (result.cleanedMeasurements.isEmpty())
    {
        printETLStatistics();

        updateGeneratorStatus(
            "No valid measurements remain after cleaning.",
            false);

        return false;
    }

    // =================================================
    // Step 3: Validate Record Counts
    // =================================================

    const int expectedOutput =
        etlStatistics.inputRecords -
        etlStatistics.duplicateRecords -
        etlStatistics.removedRecords;

    if (expectedOutput !=
            etlStatistics.outputRecords ||

            etlStatistics.outputRecords !=
            result.cleanedMeasurements.size() ||

                etlStatistics.healthyRecords +
                etlStatistics.atRiskRecords !=
            etlStatistics.outputRecords)
    {
        updateGeneratorStatus(
            "ETL record count validation failed.",
            false);

        printETLStatistics();

        return false;
    }

    // =================================================
    // Step 4: Save Cleaned Dataset
    // =================================================

    const bool saved =
        etlManager.saveCleanedData(
            result,
            cleanedFilePath,
            &errorMessage);

    if (!saved)
    {
        updateGeneratorStatus(
            "Unable to save the cleaned dataset.",
            false);

        qWarning().noquote()
            << "ETL save error:"
            << errorMessage;

        return false;
    }

    // =================================================
    // Step 5: Store Cleaned Measurements
    // =================================================

    cleanedMeasurements =
        std::move(result.cleanedMeasurements);

    // =================================================
    // Step 6: Print ETL Statistics
    // =================================================

    printETLStatistics();

    qInfo().noquote()
        << "Cleaned dataset:"
        << cleanedFilePath;

    return true;
}

// =====================================================
// Print ETL Statistics
// =====================================================

void MainWindow::printETLStatistics() const
{
    const double healthyPercentage =
        etlStatistics.outputRecords > 0
            ? 100.0 *
                  etlStatistics.healthyRecords /
                  etlStatistics.outputRecords
            : 0.0;

    const double atRiskPercentage =
        etlStatistics.outputRecords > 0
            ? 100.0 *
                  etlStatistics.atRiskRecords /
                  etlStatistics.outputRecords
            : 0.0;

    const double retentionPercentage =
        etlStatistics.inputRecords > 0
            ? 100.0 *
                  etlStatistics.outputRecords /
                  etlStatistics.inputRecords
            : 0.0;

    qInfo().noquote()
        << "\n========================================";

    qInfo().noquote()
        << "        AGRITECH ETL RESULTS";

    qInfo().noquote()
        << "========================================";

    qInfo().noquote()
        << "Input records          :"
        << etlStatistics.inputRecords;

    qInfo().noquote()
        << "Duplicate records      :"
        << etlStatistics.duplicateRecords;

    qInfo().noquote()
        << "Missing values         :"
        << etlStatistics.missingValues;

    qInfo().noquote()
        << "Invalid values         :"
        << etlStatistics.invalidValues;

    qInfo().noquote()
        << "Interpolated values    :"
        << etlStatistics.interpolatedValues;

    qInfo().noquote()
        << "Recovered binary values:"
        << etlStatistics.recoveredBinaryValues;

    qInfo().noquote()
        << "Removed records        :"
        << etlStatistics.removedRecords;

    qInfo().noquote()
        << "Output records         :"
        << etlStatistics.outputRecords;

    qInfo().noquote()
        << "Data retention         :"
        << QString::number(
               retentionPercentage,
               'f',
               2) + "%";

    qInfo().noquote()
        << "----------------------------------------";

    qInfo().noquote()
        << "Healthy records        :"
        << etlStatistics.healthyRecords;

    qInfo().noquote()
        << "At Risk records        :"
        << etlStatistics.atRiskRecords;

    qInfo().noquote()
        << "Healthy percentage     :"
        << QString::number(
               healthyPercentage,
               'f',
               2) + "%";

    qInfo().noquote()
        << "At Risk percentage     :"
        << QString::number(
               atRiskPercentage,
               'f',
               2) + "%";

    qInfo().noquote()
        << "========================================\n";
}


bool MainWindow::initializeDatabase()
{
    const QString dataDirectory =
        getDataDirectory();

    if (dataDirectory.isEmpty() ||
        !QDir().mkpath(dataDirectory))
    {
        QMessageBox::critical(
            this,
            "Database Error",
            "Unable to create the database directory.");

        updateGeneratorStatus(
            "Database directory could not be created.",
            false);

        return false;
    }

    const QString databasePath =
        QDir(dataDirectory).filePath(
            "agritech.db");

    QString errorMessage;

    const bool initialized =
        databaseManager.initialize(
            databasePath,
            &errorMessage);

    if (!initialized)
    {
        qWarning().noquote()
            << "Database initialization error:"
            << errorMessage;

        QMessageBox::critical(
            this,
            "Database Error",
            errorMessage);

        updateGeneratorStatus(
            "Database initialization failed.",
            false);

        return false;
    }

    if (!databaseManager.getStatistics(
            databaseStatistics,
            &errorMessage))
    {
        qWarning().noquote()
            << "Database statistics error:"
            << errorMessage;

        updateGeneratorStatus(
            "Unable to read database statistics.",
            false);

        databaseManager.close();

        return false;
    }

    qInfo().noquote()
        << "\n========================================";

    qInfo().noquote()
        << "       AGRITECH DATABASE READY";

    qInfo().noquote()
        << "========================================";

    qInfo().noquote()
        << "Database path:"
        << databasePath;

    qInfo().noquote()
        << "Stored measurements:"
        << databaseStatistics.totalMeasurements;

    qInfo().noquote()
        << "========================================\n";

    return true;
}


QString MainWindow::createSimulationId(
    const GeneratorSettings &settings) const
{
    const QString configuration =
        QString("v1|%1|%2|%3|%4|%5|%6")
            .arg(settings.recordCount)
            .arg(settings.plantType)
            .arg(settings.greenhouse)
            .arg(settings.intervalMinutes)
            .arg(settings.missingDataRate)
            .arg(settings.randomSeed);

    const QByteArray hash =
        QCryptographicHash::hash(
            configuration.toUtf8(),
            QCryptographicHash::Sha256);

    return QString::fromLatin1(
        hash.toHex());
}









void MainWindow::printDatabaseStatistics() const
{
    qInfo().noquote()
        << "\n========================================";

    qInfo().noquote()
        << "       AGRITECH DATABASE RESULTS";

    qInfo().noquote()
        << "========================================";

    qInfo().noquote()
        << "Input measurements     :"
        << databaseStatistics.inputRecords;

    qInfo().noquote()
        << "Inserted measurements  :"
        << databaseStatistics.insertedRecords;

    qInfo().noquote()
        << "Skipped measurements   :"
        << databaseStatistics.skippedRecords;

    qInfo().noquote()
        << "----------------------------------------";

    qInfo().noquote()
        << "DIM_ZAMAN              :"
        << databaseStatistics.timeDimensionRecords;

    qInfo().noquote()
        << "DIM_SERA               :"
        << databaseStatistics.greenhouseDimensionRecords;

    qInfo().noquote()
        << "DIM_BITKI              :"
        << databaseStatistics.plantDimensionRecords;

    qInfo().noquote()
        << "DIM_SENSOR             :"
        << databaseStatistics.sensorDimensionRecords;

    qInfo().noquote()
        << "FACT_SENSOR_OLCUM      :"
        << databaseStatistics.totalMeasurements;

    qInfo().noquote()
        << "========================================\n";
}

void MainWindow::setupDashboard()
{
    setupGreenhouseFilter();

    setupDashboardCharts();

    resetDashboard();
}


bool MainWindow::refreshWarehouseMeasurements()
{
    warehouseDataAvailable = false;

    if (!databaseManager.isOpen())
    {
        warehouseMeasurements.clear();

        filteredDashboardMeasurements.clear();

        qWarning() << "Database is not available.";

        return false;
    }

    QVector<Measurement> measurements;

    QString errorMessage;

    const bool loaded =
        databaseManager.getAllMeasurements(
            measurements,
            &errorMessage);

    if (!loaded)
    {
        warehouseMeasurements.clear();

        filteredDashboardMeasurements.clear();

        qWarning().noquote()
            << "Warehouse read error:"
            << errorMessage;

        return false;
    }

    warehouseMeasurements =
        std::move(measurements);

    warehouseDataAvailable = true;

    qInfo().noquote()
        << "Warehouse measurements loaded:"
        << warehouseMeasurements.size();

    return true;
}





void MainWindow::updateDashboard()
{
    if (!warehouseDataAvailable)
    {
        resetDashboard();

        return;
    }

    // Apply greenhouse filter.

    applyDashboardFilter();

    int totalMeasurements = 0;

    int healthyMeasurements = 0;

    int atRiskMeasurements = 0;

    // Calculate filtered statistics.

    for (const Measurement &measurement :
         filteredDashboardMeasurements)
    {
        if (measurement.risk == "Healthy")
        {
            ++healthyMeasurements;
        }
        else if (measurement.risk == "At Risk")
        {
            ++atRiskMeasurements;
        }
    }

    totalMeasurements =
        healthyMeasurements +
        atRiskMeasurements;

    // Update statistic cards.

    ui->totalRecordsValueLabel->setText(
        QString::number(totalMeasurements));

    ui->healthyValueLabel->setText(
        QString::number(healthyMeasurements));

    ui->riskValueLabel->setText(
        QString::number(atRiskMeasurements));

    // Print dashboard statistics.

    qInfo().noquote()
        << "\n========================================";

    qInfo().noquote()
        << "       AGRITECH DASHBOARD";

    qInfo().noquote()
        << "========================================";

    qInfo().noquote()
        << "Total measurements  :"
        << totalMeasurements;

    qInfo().noquote()
        << "Healthy measurements:"
        << healthyMeasurements;

    qInfo().noquote()
        << "At Risk measurements:"
        << atRiskMeasurements;

    qInfo().noquote()
        << "========================================\n";

    // Update environmental measurement cards.

    updateEnvironmentalMeasurements();

    // Update environmental trend charts.

    updateDashboardCharts();
}





void MainWindow::resetDashboard()
{
    // Statistic cards.

    ui->totalRecordsValueLabel->setText("--");

    ui->healthyValueLabel->setText("--");

    ui->riskValueLabel->setText("--");

    // Environmental measurement cards.

    ui->airTempValueLabel->setText("--");

    ui->airHumidityValueLabel->setText("--");

    ui->soilMoistureValueLabel->setText("--");

    ui->soilTempValueLabel->setText("--");

    ui->soilPhValueLabel->setText("--");

    ui->lightValueLabel->setText("--");

    // Clear environmental trend charts.

    clearDashboardCharts();
}



void MainWindow::updateEnvironmentalMeasurements()
{
    if (filteredDashboardMeasurements.isEmpty())
    {
        ui->airTempValueLabel->setText("--");

        ui->airHumidityValueLabel->setText("--");

        ui->soilMoistureValueLabel->setText("--");

        ui->soilTempValueLabel->setText("--");

        ui->soilPhValueLabel->setText("--");

        ui->lightValueLabel->setText("--");

        return;
    }

    double airTemperatureSum = 0.0;

    double airHumiditySum = 0.0;

    double soilMoistureSum = 0.0;

    double soilTemperatureSum = 0.0;

    double soilPhSum = 0.0;

    double lightIntensitySum = 0.0;

    for (const Measurement &measurement :
         filteredDashboardMeasurements)
    {
        airTemperatureSum +=
            measurement.airTemperature;

        airHumiditySum +=
            measurement.airHumidity;

        soilMoistureSum +=
            measurement.soilMoisture;

        soilTemperatureSum +=
            measurement.soilTemperature;

        soilPhSum +=
            measurement.soilPh;

        lightIntensitySum +=
            measurement.lightIntensity;
    }

    const double measurementCount =
        static_cast<double>(
            filteredDashboardMeasurements.size());

    const double averageAirTemperature =
        airTemperatureSum / measurementCount;

    const double averageAirHumidity =
        airHumiditySum / measurementCount;

    const double averageSoilMoisture =
        soilMoistureSum / measurementCount;

    const double averageSoilTemperature =
        soilTemperatureSum / measurementCount;

    const double averageSoilPh =
        soilPhSum / measurementCount;

    const double averageLightIntensity =
        lightIntensitySum / measurementCount;

    ui->airTempValueLabel->setText(
        QString("%1 °C")
            .arg(averageAirTemperature, 0, 'f', 1));

    ui->airHumidityValueLabel->setText(
        QString("%1 %")
            .arg(averageAirHumidity, 0, 'f', 1));

    ui->soilMoistureValueLabel->setText(
        QString("%1 %")
            .arg(averageSoilMoisture, 0, 'f', 1));

    ui->soilTempValueLabel->setText(
        QString("%1 °C")
            .arg(averageSoilTemperature, 0, 'f', 1));

    ui->soilPhValueLabel->setText(
        QString::number(
            averageSoilPh, 'f', 2));

    ui->lightValueLabel->setText(
        QString("%1 lux")
            .arg(averageLightIntensity, 0, 'f', 0));

    qInfo().noquote()
        << "\n========================================";

    qInfo().noquote()
        << "     ENVIRONMENTAL MEASUREMENTS";

    qInfo().noquote()
        << "========================================";

    qInfo().noquote()
        << "Average air temperature :"
        << averageAirTemperature << "°C";

    qInfo().noquote()
        << "Average air humidity    :"
        << averageAirHumidity << "%";

    qInfo().noquote()
        << "Average soil moisture   :"
        << averageSoilMoisture << "%";

    qInfo().noquote()
        << "Average soil temperature:"
        << averageSoilTemperature << "°C";

    qInfo().noquote()
        << "Average soil pH         :"
        << averageSoilPh;

    qInfo().noquote()
        << "Average light intensity :"
        << averageLightIntensity << "lux";

    qInfo().noquote()
        << "========================================\n";
}



QChartView *MainWindow::createDashboardChartView(
    QWidget *parentFrame)
{
    QChart *chart = new QChart();

    chart->setBackgroundBrush(
        QBrush(QColor("#FFFFFF")));

    chart->setBackgroundRoundness(0);

    chart->setMargins(
        QMargins(0, 0, 0, 0));

    chart->layout()->setContentsMargins(
        0, 0, 0, 0);

    chart->setAnimationOptions(
        QChart::NoAnimation);

    chart->legend()->hide();

    QChartView *chartView =
        new QChartView(chart, parentFrame);

    chartView->setRenderHint(
        QPainter::Antialiasing);

    chartView->setSizePolicy(
        QSizePolicy::Expanding,
        QSizePolicy::Expanding);

    chartView->setMinimumSize(0, 0);

    chartView->setStyleSheet(
        "background-color: white;"
        "border: none;");

    // Use the existing layout if available.

    QLayout *frameLayout =
        parentFrame->layout();

    if (!frameLayout)
    {
        QVBoxLayout *newLayout =
            new QVBoxLayout(parentFrame);

        newLayout->setContentsMargins(
            0, 0, 0, 0);

        newLayout->setSpacing(0);

        frameLayout = newLayout;
    }

    frameLayout->addWidget(chartView);

    return chartView;
}



void MainWindow::setupDashboardCharts()
{
    airTempChartView =
        createDashboardChartView(
            ui->airTempChartFrame);

    airHumidityChartView =
        createDashboardChartView(
            ui->airHumidityChartFrame);

    soilMoistureChartView =
        createDashboardChartView(
            ui->soilMoistureChartFrame);
}

void MainWindow::populateTrendChart(
    QChartView *chartView,
    const QString &title,
    const QString &unit,
    double Measurement::*measurementField)
{
    if (!chartView || !chartView->chart())
        return;

    QChart *chart = chartView->chart();

    // Remove previous series
    chart->removeAllSeries();

    // Remove previous axes
    const auto oldAxes = chart->axes();

    for (QAbstractAxis *axis : oldAxes)
    {
        chart->removeAxis(axis);
        delete axis;
    }

    chart->setTitle(title);
    chart->setTitleBrush(QBrush(QColor("#173E2B")));

    QFont titleFont;
    titleFont.setPointSize(10);
    titleFont.setBold(true);

    chart->setTitleFont(titleFont);
    chart->setBackgroundBrush(Qt::white);
    chart->setMargins(QMargins(0, 0, 0, 0));
    chart->setAnimationOptions(QChart::NoAnimation);

    chart->legend()->hide();

    if (filteredDashboardMeasurements.isEmpty())
    {
        chart->setTitle(title + " - No Data");
        return;
    }

    // Daily aggregation structure
    struct DailyStatistics
    {
        double sum = 0.0;
        int count = 0;
    };

    // Greenhouse -> Date -> Daily Statistics
    QMap<QString, QMap<QDate, DailyStatistics>> dailyData;

    // Group measurements by greenhouse and date
    for (const Measurement &measurement :
         filteredDashboardMeasurements)
    {
        const double value = measurement.*measurementField;

        if (!std::isfinite(value))
            continue;

        if (!measurement.timestamp.isValid())
            continue;

        if (measurement.greenhouse.isEmpty())
            continue;

        const QDate date =
            measurement.timestamp.toUTC().date();

        DailyStatistics &statistics =
            dailyData[measurement.greenhouse][date];

        statistics.sum += value;
        statistics.count++;
    }

    if (dailyData.isEmpty())
    {
        chart->setTitle(title + " - No Data");
        return;
    }

    // Greenhouse colors
    QMap<QString, QColor> greenhouseColors;

    greenhouseColors["Greenhouse 1"] = QColor("#246344");
    greenhouseColors["Greenhouse 2"] = QColor("#75A87B");
    greenhouseColors["Greenhouse 3"] = QColor("#B5A35C");

    // Axis limits
    qint64 minimumTimestamp =
        std::numeric_limits<qint64>::max();

    qint64 maximumTimestamp =
        std::numeric_limits<qint64>::lowest();

    double minimumValue =
        std::numeric_limits<double>::max();

    double maximumValue =
        std::numeric_limits<double>::lowest();

    // Create one series for each greenhouse
    for (auto greenhouseIt = dailyData.constBegin();
         greenhouseIt != dailyData.constEnd();
         ++greenhouseIt)
    {
        const QString greenhouse = greenhouseIt.key();

        QLineSeries *series = new QLineSeries();

        // Short names for compact dashboard charts
        if (greenhouse == "Greenhouse 1")
            series->setName("GH1");
        else if (greenhouse == "Greenhouse 2")
            series->setName("GH2");
        else if (greenhouse == "Greenhouse 3")
            series->setName("GH3");
        else
            series->setName(greenhouse);

        const QColor color =
            greenhouseColors.value(
                greenhouse,
                QColor("#43845C")
                );

        QPen pen(color);
        pen.setWidthF(2.0);

        series->setPen(pen);
        series->setPointsVisible(true);

        const auto &greenhouseDailyData =
            greenhouseIt.value();

        for (auto dateIt = greenhouseDailyData.constBegin();
             dateIt != greenhouseDailyData.constEnd();
             ++dateIt)
        {
            const DailyStatistics &statistics =
                dateIt.value();

            if (statistics.count == 0)
                continue;

            const double average =
                statistics.sum / statistics.count;

            const QDateTime dateTime(
                dateIt.key(),
                QTime(0, 0),
                Qt::UTC
                );

            const qint64 timestamp =
                dateTime.toMSecsSinceEpoch();

            series->append(
                static_cast<qreal>(timestamp),
                average
                );

            minimumTimestamp =
                std::min(minimumTimestamp, timestamp);

            maximumTimestamp =
                std::max(maximumTimestamp, timestamp);

            minimumValue =
                std::min(minimumValue, average);

            maximumValue =
                std::max(maximumValue, average);
        }

        if (series->count() > 0)
        {
            chart->addSeries(series);
        }
        else
        {
            delete series;
        }
    }

    if (chart->series().isEmpty())
    {
        chart->setTitle(title + " - No Data");
        return;
    }

    // Handle single-day datasets
    if (minimumTimestamp == maximumTimestamp)
    {
        const qint64 twelveHours =
            12LL * 60 * 60 * 1000;

        minimumTimestamp -= twelveHours;
        maximumTimestamp += twelveHours;
    }

    // X axis
    QDateTimeAxis *axisX = new QDateTimeAxis();

    axisX->setFormat("dd/MM");
    axisX->setTickCount(3);

    axisX->setRange(
        QDateTime::fromMSecsSinceEpoch(
            minimumTimestamp, Qt::UTC
            ),
        QDateTime::fromMSecsSinceEpoch(
            maximumTimestamp, Qt::UTC
            )
        );

    QFont axisFont;
    axisFont.setPointSize(8);

    axisX->setLabelsFont(axisFont);
    axisX->setGridLineVisible(false);

    // Y axis
    QValueAxis *axisY = new QValueAxis();

    axisY->setTitleText(unit);
    axisY->setLabelFormat("%.1f");
    axisY->setTickCount(5);
    axisY->setLabelsFont(axisFont);

    double padding =
        (maximumValue - minimumValue) * 0.10;

    if (padding < 0.5)
        padding = 0.5;

    double lowerLimit = minimumValue - padding;
    double upperLimit = maximumValue + padding;

    // Keep percentage values within physical limits
    if (unit == "%")
    {
        lowerLimit = std::max(0.0, lowerLimit);
        upperLimit = std::min(100.0, upperLimit);
    }

    axisY->setRange(lowerLimit, upperLimit);

    chart->addAxis(axisX, Qt::AlignBottom);
    chart->addAxis(axisY, Qt::AlignLeft);

    // Attach all greenhouse series to the same axes
    for (QAbstractSeries *series : chart->series())
    {
        series->attachAxis(axisX);
        series->attachAxis(axisY);
    }

    // Show legend only when multiple greenhouses exist
    if (chart->series().size() > 1)
    {
        chart->legend()->setVisible(true);
        chart->legend()->setAlignment(Qt::AlignBottom);
        chart->legend()->setFont(axisFont);
    }

    qInfo().noquote()
        << "Daily average chart updated:"
        << title
        << "| Greenhouse series:"
        << chart->series().size();
}
void MainWindow::updateDashboardCharts()
{
    populateTrendChart(
        airTempChartView,
        "Daily Average Air Temperature",
        "°C",
            &Measurement::airTemperature
        );

    populateTrendChart(
        airHumidityChartView,
        "Daily Average Air Humidity",
        "%",
        &Measurement::airHumidity
        );

    populateTrendChart(
        soilMoistureChartView,
        "Daily Average Soil Moisture",
        "%",
        &Measurement::soilMoisture
        );
}

void MainWindow::clearDashboardCharts()
{
    auto clearChart =
        [](QChartView *chartView,
           const QString &title)
    {
        if (!chartView)
        {
            return;
        }

        QChart *chart =
            chartView->chart();

        chart->removeAllSeries();

        const auto axes =
            chart->axes();

        for (QAbstractAxis *axis : axes)
        {
            chart->removeAxis(axis);

            delete axis;
        }

        chart->legend()->hide();

        chart->setTitle(
            title + " - No Data");
    };

    clearChart(
        airTempChartView,
        "Air Temperature Trend");

    clearChart(
        airHumidityChartView,
        "Air Humidity Trend");

    clearChart(
        soilMoistureChartView,
        "Soil Moisture Trend");
}


void MainWindow::setupGreenhouseFilter()
{
    const QSignalBlocker blocker(
        ui->greenhouseComboBox);

    ui->greenhouseComboBox->clear();

    ui->greenhouseComboBox->addItems(
        QStringList()
        << "All Greenhouses"
        << "Greenhouse 1"
        << "Greenhouse 2"
        << "Greenhouse 3");

    ui->greenhouseComboBox->setCurrentIndex(0);

    connect(
        ui->greenhouseComboBox,
        &QComboBox::currentTextChanged,
        this,
        [this](const QString &)
        {
            updateDashboard();
        });
}


void MainWindow::applyDashboardFilter()
{
    filteredDashboardMeasurements.clear();

    const QString selectedGreenhouse =
        ui->greenhouseComboBox->currentText();

    if (selectedGreenhouse == "All Greenhouses")
    {
        filteredDashboardMeasurements =
            warehouseMeasurements;
    }
    else
    {
        for (const Measurement &measurement :
             warehouseMeasurements)
        {
            if (measurement.greenhouse ==
                selectedGreenhouse)
            {
                filteredDashboardMeasurements.append(
                    measurement);
            }
        }
    }

    qInfo().noquote()
        << "\n========================================";

    qInfo().noquote()
        << "       DASHBOARD FILTER RESULTS";

    qInfo().noquote()
        << "========================================";

    qInfo().noquote()
        << "Selected greenhouse :"
        << selectedGreenhouse;

    qInfo().noquote()
        << "Warehouse records   :"
        << warehouseMeasurements.size();

    qInfo().noquote()
        << "Filtered records    :"
        << filteredDashboardMeasurements.size();

    qInfo().noquote()
        << "========================================\n";
}




void MainWindow::setupMeasurementHistory()
{
    const QStringList headers =
        {
            "Measurement ID",
            "Timestamp (UTC)",
            "Greenhouse",
            "Station ID",
            "Plant Type",
            "Growth Stage",
            "Air Temperature (°C)",
            "Air Humidity (%)",
            "Soil Moisture (%)",
            "Soil Temperature (°C)",
            "Soil pH",
            "Light Intensity (lux)",
            "Leaf Wetness",
            "Time of Day",
            "Season",
            "Irrigation Event",
            "Source",
            "Risk Status"
        };

    QTableWidget *table =
        ui->historyTableWidget;

    table->setColumnCount(
        headers.size());

    table->setHorizontalHeaderLabels(
        headers);

    table->setRowCount(0);

    table->setAlternatingRowColors(true);

    table->setEditTriggers(
        QAbstractItemView::NoEditTriggers);

    table->setSelectionBehavior(
        QAbstractItemView::SelectRows);

    table->setSelectionMode(
        QAbstractItemView::SingleSelection);

    table->setSortingEnabled(false);

    table->setWordWrap(false);

    table->verticalHeader()->setVisible(false);

    table->horizontalHeader()->setSectionResizeMode(
        QHeaderView::Interactive);

    table->horizontalHeader()->setStretchLastSection(
        false);

    // Initial information.

    ui->historyRecordCountLabel->setText(
        "Total Records: 0");

    ui->historyDataSourceLabel->setText(
        "Data Source: SQLite");

    // Initialize measurement filters.

    setupHistoryFilters();

    updateHistoryStatus(
        "Waiting for measurement data.");
}



void MainWindow::updateHistoryStatus(
    const QString &message,
    bool success)
{
    ui->historyStatusLabel->setText(
        "Status: " + message);

    if (success)
    {
        ui->historyStatusLabel->setStyleSheet(
            "color: #43845C;"
            "font-size: 12px;"
            "font-weight: bold;");
    }
    else
    {
        ui->historyStatusLabel->setStyleSheet(
            "color: #B3261E;"
            "font-size: 12px;"
            "font-weight: bold;");
    }
}


void MainWindow::populateHistoryTable()
{
    QTableWidget *table =
        ui->historyTableWidget;

    const QSignalBlocker blocker(table);

    table->setUpdatesEnabled(false);

    table->setSortingEnabled(false);

    table->clearContents();

    table->setRowCount(
        historyMeasurements.size());

    for (int row = 0;
         row < historyMeasurements.size();
         ++row)
    {
        const Measurement &measurement =
            historyMeasurements.at(row);

        const QStringList values =
            {
                QString::number(measurement.id),

                measurement.timestamp.toUTC().toString(
                    "yyyy-MM-dd HH:mm:ss"),

                measurement.greenhouse,

                measurement.stationId,

                measurement.plantType,

                measurement.growthStage,

                QString::number(
                    measurement.airTemperature, 'f', 2),

                QString::number(
                    measurement.airHumidity, 'f', 2),

                QString::number(
                    measurement.soilMoisture, 'f', 2),

                QString::number(
                    measurement.soilTemperature, 'f', 2),

                QString::number(
                    measurement.soilPh, 'f', 2),

                QString::number(
                    measurement.lightIntensity, 'f', 0),

                measurement.leafWetness == 1
                    ? "Wet" : "Dry",

                measurement.timeOfDay,

                measurement.season,

                measurement.irrigationEvent
                    ? "Yes" : "No",

                measurement.source,

                measurement.risk
            };

        for (int column = 0;
             column < values.size();
             ++column)
        {
            QTableWidgetItem *item =
                new QTableWidgetItem(
                    values.at(column));

            item->setTextAlignment(
                Qt::AlignCenter);

            // Store numeric values as numbers
            // for correct table sorting.

            switch (column)
            {
            case 0:
                item->setData(
                    Qt::DisplayRole,
                    measurement.id);
                break;

            case 6:
                item->setData(
                    Qt::DisplayRole,
                    measurement.airTemperature);
                break;

            case 7:
                item->setData(
                    Qt::DisplayRole,
                    measurement.airHumidity);
                break;

            case 8:
                item->setData(
                    Qt::DisplayRole,
                    measurement.soilMoisture);
                break;

            case 9:
                item->setData(
                    Qt::DisplayRole,
                    measurement.soilTemperature);
                break;

            case 10:
                item->setData(
                    Qt::DisplayRole,
                    measurement.soilPh);
                break;

            case 11:
                item->setData(
                    Qt::DisplayRole,
                    measurement.lightIntensity);
                break;

            default:
                break;
            }

            // Risk status highlighting.

            if (column == 17)
            {
                if (measurement.risk == "Healthy")
                {
                    item->setBackground(
                        QBrush(QColor("#DCEEDC")));

                    item->setForeground(
                        QBrush(QColor("#246344")));
                }
                else if (measurement.risk == "At Risk")
                {
                    item->setBackground(
                        QBrush(QColor("#F8D7DA")));

                    item->setForeground(
                        QBrush(QColor("#842029")));
                }
            }

            table->setItem(
                row,
                column,
                item);
        }
    }

    table->resizeColumnsToContents();

    // Prevent long station IDs from making
    // the table unnecessarily wide.

    table->setColumnWidth(
        3,
        table->horizontalHeader()
            ->sectionSize(2));

    table->setUpdatesEnabled(true);

    table->setSortingEnabled(true);

    table->sortItems(
        1,
        Qt::DescendingOrder);

    table->scrollToTop();
}



void MainWindow::updateMeasurementHistory()
{
    const bool dataAvailable =
        warehouseDataAvailable &&
        !warehouseMeasurements.isEmpty();

    const bool initializeDateRange =
        !ui->historyStartDateEdit->isEnabled();

    updateHistoryDateRange(initializeDateRange);

    ui->historyGreenhouseComboBox->setEnabled(dataAvailable);

    ui->historyPlantTypeComboBox->setEnabled(dataAvailable);

    ui->historyGrowthStageComboBox->setEnabled(dataAvailable);

    ui->historyStartDateEdit->setEnabled(dataAvailable);

    ui->historyEndDateEdit->setEnabled(dataAvailable);

    ui->historyRiskStatusComboBox->setEnabled(dataAvailable);

    ui->applyHistoryFiltersButton->setEnabled(dataAvailable);

    ui->resetHistoryFiltersButton->setEnabled(dataAvailable);

    qDebug() << "Warehouse available:"
             << warehouseDataAvailable;

    qDebug() << "Warehouse records:"
             << warehouseMeasurements.size();

    qDebug() << "Start Date enabled:"
             << ui->historyStartDateEdit->isEnabled();

    qDebug() << "End Date enabled:"
             << ui->historyEndDateEdit->isEnabled();

    qDebug() << "Risk Status enabled:"
             << ui->historyRiskStatusComboBox->isEnabled();

    applyHistoryFilters();
}


void MainWindow::setupHistoryFilters()
{
    const QSignalBlocker greenhouseBlocker(
        ui->historyGreenhouseComboBox);

    const QSignalBlocker plantBlocker(
        ui->historyPlantTypeComboBox);

    const QSignalBlocker growthStageBlocker(
        ui->historyGrowthStageComboBox);

    // Greenhouse filter.

    ui->historyGreenhouseComboBox->clear();

    ui->historyGreenhouseComboBox->addItems(
        QStringList()
        << "All Greenhouses"
        << "Greenhouse 1"
        << "Greenhouse 2"
        << "Greenhouse 3");

    ui->historyGreenhouseComboBox->setCurrentIndex(0);

    // Plant type filter.

    ui->historyPlantTypeComboBox->clear();

    ui->historyPlantTypeComboBox->addItems(
        QStringList()
        << "All Plants"
        << "Tomato"
        << "Cucumber"
        << "Pepper");

    ui->historyPlantTypeComboBox->setCurrentIndex(0);

    // Growth stage filter.

    ui->historyGrowthStageComboBox->clear();

    ui->historyGrowthStageComboBox->addItems(
        QStringList()
        << "All Stages"
        << "Seedling"
        << "Vegetative"
        << "Flowering"
        << "Fruiting");

    ui->historyGrowthStageComboBox->setCurrentIndex(0);

    // These filters will be implemented in Step 7C.

    ui->historyStartDateEdit->setEnabled(false);

    ui->historyEndDateEdit->setEnabled(false);

    ui->historyRiskStatusComboBox->setEnabled(false);

    // Connect filter buttons.

    connect(
        ui->applyHistoryFiltersButton,
        &QPushButton::clicked,
        this,
        &MainWindow::applyHistoryFilters);

    connect(
        ui->resetHistoryFiltersButton,
        &QPushButton::clicked,
        this,
        &MainWindow::resetHistoryFilters);

    ui->applyHistoryFiltersButton->setEnabled(false);

    ui->resetHistoryFiltersButton->setEnabled(false);
}


void MainWindow::applyHistoryFilters()
{
    historyMeasurements.clear();

    if (!warehouseDataAvailable)
    {
        populateHistoryTable();

        ui->historyRecordCountLabel->setText(
            "Total Records: --");

        updateHistoryStatus(
            "Measurement data is not available.",
            false);

        return;
    }

    // Read selected filter values.

    const QString selectedGreenhouse =
        ui->historyGreenhouseComboBox->currentText();

    const QString selectedPlantType =
        ui->historyPlantTypeComboBox->currentText();

    const QString selectedGrowthStage =
        ui->historyGrowthStageComboBox->currentText();

    // Filter stored measurements.

    for (const Measurement &measurement :
         warehouseMeasurements)
    {
        // Greenhouse filter.

        if (selectedGreenhouse != "All Greenhouses" &&
            measurement.greenhouse != selectedGreenhouse)
        {
            continue;
        }

        // Plant type filter.

        if (selectedPlantType != "All Plants" &&
            measurement.plantType != selectedPlantType)
        {
            continue;
        }

        // Growth stage filter.

        if (selectedGrowthStage != "All Stages" &&
            measurement.growthStage != selectedGrowthStage)
        {
            continue;
        }

        // All selected conditions are satisfied.

        historyMeasurements.append(measurement);
    }

    // Update measurement table.

    populateHistoryTable();

    ui->historyRecordCountLabel->setText(
        QString("Total Records: %1")
            .arg(historyMeasurements.size()));

    ui->historyDataSourceLabel->setText(
        "Data Source: SQLite");

    if (historyMeasurements.isEmpty())
    {
        updateHistoryStatus(
            "No measurements match the selected filters.");
    }
    else
    {
        updateHistoryStatus(
            QString("%1 measurements displayed.")
                .arg(historyMeasurements.size()));
    }

    // Print filter results.

    qInfo().noquote()
        << "\n========================================";

    qInfo().noquote()
        << "       HISTORY FILTER RESULTS";

    qInfo().noquote()
        << "========================================";

    qInfo().noquote()
        << "Greenhouse    :"
        << selectedGreenhouse;

    qInfo().noquote()
        << "Plant type    :"
        << selectedPlantType;

    qInfo().noquote()
        << "Growth stage  :"
        << selectedGrowthStage;

    qInfo().noquote()
        << "Total records :"
        << warehouseMeasurements.size();

    qInfo().noquote()
        << "Matched records:"
        << historyMeasurements.size();

    qInfo().noquote()
        << "========================================\n";
}

void MainWindow::resetHistoryFilters()
{
    ui->historyGreenhouseComboBox->setCurrentIndex(0);

    ui->historyPlantTypeComboBox->setCurrentIndex(0);

    ui->historyGrowthStageComboBox->setCurrentIndex(0);

    applyHistoryFilters();
}
void MainWindow::updateHistoryDateRange(
    bool resetSelection)
{
    const QSignalBlocker startBlocker(
        ui->historyStartDateEdit);

    const QSignalBlocker endBlocker(
        ui->historyEndDateEdit);

    const QDate previousStart =
        ui->historyStartDateEdit->date();

    const QDate previousEnd =
        ui->historyEndDateEdit->date();

    const bool fullRangeSelected =
        previousStart ==
            ui->historyStartDateEdit->minimumDate() &&
        previousEnd ==
            ui->historyEndDateEdit->maximumDate();

    QDate minimumDate;
    QDate maximumDate;

    for (const Measurement &measurement :
         warehouseMeasurements)
    {
        if (!measurement.timestamp.isValid())
        {
            continue;
        }

        const QDate date =
            measurement.timestamp.toUTC().date();

        if (!minimumDate.isValid() ||
            date < minimumDate)
        {
            minimumDate = date;
        }

        if (!maximumDate.isValid() ||
            date > maximumDate)
        {
            maximumDate = date;
        }
    }

    if (!warehouseDataAvailable ||
        !minimumDate.isValid() ||
        !maximumDate.isValid())
    {
        ui->historyStartDateEdit->setEnabled(false);
        ui->historyEndDateEdit->setEnabled(false);

        return;
    }

    ui->historyStartDateEdit->setDateRange(
        minimumDate,
        maximumDate);

    ui->historyEndDateEdit->setDateRange(
        minimumDate,
        maximumDate);

    if (resetSelection || fullRangeSelected)
    {
        ui->historyStartDateEdit->setDate(
            minimumDate);

        ui->historyEndDateEdit->setDate(
            maximumDate);
    }
    else
    {
        ui->historyStartDateEdit->setDate(
            qBound(minimumDate,
                   previousStart,
                   maximumDate));

        ui->historyEndDateEdit->setDate(
            qBound(minimumDate,
                   previousEnd,
                   maximumDate));
    }

    ui->historyStartDateEdit->setCalendarPopup(true);
    ui->historyEndDateEdit->setCalendarPopup(true);

    ui->historyStartDateEdit->setEnabled(true);
    ui->historyEndDateEdit->setEnabled(true);

    qDebug() << "Minimum history date:" << minimumDate;
    qDebug() << "Maximum history date:" << maximumDate;
}



void MainWindow::setupKDD()
{
    qInfo().noquote()
        << "\n========================================";

    qInfo().noquote()
        << "       AGRITECH KDD MANAGER";

    qInfo().noquote()
        << "========================================";

    qInfo().noquote()
        << "KDD Manager initialized.";

    qInfo().noquote()
        << "Feature count:"
        << KDDManager::featureCount();

    qInfo().noquote()
        << "----------------------------------------";

    const QStringList features =
        KDDManager::featureNames();

    for (int i = 0; i < features.size(); ++i)
    {
        qInfo().noquote()
            << QString("%1. %2")
                   .arg(i + 1)
                   .arg(features.at(i));
    }

    qInfo().noquote()
        << "----------------------------------------";

    qInfo().noquote()
        << "Healthy class:"
        << KDDManager::encodeRisk("Healthy");

    qInfo().noquote()
        << "At Risk class:"
        << KDDManager::encodeRisk("At Risk");

    qInfo().noquote()
        << "Invalid class:"
        << KDDManager::encodeRisk("Unknown");

    qInfo().noquote()
        << "========================================\n";
}


bool MainWindow::prepareKDDDataset()
{
    // Reset previous KDD results
    kddResult = KDDResult();

    if (!warehouseDataAvailable)
    {
        kddResult.errorMessage =
            "Warehouse data is not available.";

        qWarning().noquote()
            << kddResult.errorMessage;

        return false;
    }

    QString errorMessage;

    // Step 1: Data selection and feature extraction
    const bool selectionSuccessful =
        kddManager.selectDataset(
            warehouseMeasurements,
            kddResult.completeDataset,
            kddResult.statistics,
            &errorMessage
            );

    if (!selectionSuccessful)
    {
        kddResult.errorMessage = errorMessage;

        qWarning().noquote()
            << "KDD selection failed:"
            << errorMessage;

        printKDDStatistics();

        return false;
    }

    printKDDStatistics();

    // Step 2: Configure dataset split
    kddSettings.trainingRatio = 0.80;
    kddSettings.randomSeed = 42;

    // Step 3: Group-based dataset split
    const bool splitSuccessful =
        kddManager.splitDataset(
            kddResult.completeDataset,
            kddSettings,
            kddResult.trainingDataset,
            kddResult.testingDataset,
            kddResult.statistics,
            &errorMessage
            );

    if (!splitSuccessful)
    {
        kddResult.errorMessage = errorMessage;

        qWarning().noquote()
            << "KDD dataset split failed:"
            << errorMessage;

        return false;
    }

    printDatasetSplitStatistics();

    // Step 3.1: Validate dataset split reproducibility
    QString reproducibilityError;

    if (!kddManager.validateSplitReproducibility(
            kddResult.completeDataset,
            kddSettings,
            &reproducibilityError))
    {
        kddResult.success = false;

        kddResult.errorMessage =
            "Dataset split reproducibility failed: " +
            reproducibilityError;

        qWarning().noquote()
            << kddResult.errorMessage;

        return false;
    }

    // Step 4: Calculate normalization parameters
    // using only the training dataset
    const bool fitSuccessful =
        kddManager.fitNormalization(
            kddResult.trainingDataset,
            kddResult.normalization,
            &errorMessage
            );

    if (!fitSuccessful)
    {
        kddResult.errorMessage = errorMessage;

        qWarning().noquote()
            << "Normalization fitting failed:"
            << errorMessage;

        return false;
    }

    // Step 5: Normalize training features
    const bool trainingNormalizationSuccessful =
        kddManager.normalizeFeatures(
            kddResult.trainingDataset.features,
            kddResult.normalization,
            kddResult.normalizedTrainingFeatures,
            &errorMessage
            );

    if (!trainingNormalizationSuccessful)
    {
        kddResult.errorMessage = errorMessage;

        qWarning().noquote()
            << "Training normalization failed:"
            << errorMessage;

        return false;
    }

    // Step 6: Normalize testing features
    // using the same normalization parameters
    const bool testingNormalizationSuccessful =
        kddManager.normalizeFeatures(
            kddResult.testingDataset.features,
            kddResult.normalization,
            kddResult.normalizedTestingFeatures,
            &errorMessage
            );

    if (!testingNormalizationSuccessful)
    {
        kddResult.errorMessage = errorMessage;

        qWarning().noquote()
            << "Testing normalization failed:"
            << errorMessage;

        return false;
    }

    // Step 7: Print normalization results
    printNormalizationStatistics();

    qInfo().noquote()
        << "KDD normalization completed successfully.";

    // Step 8: Validate normalization results
    const bool validationSuccessful =
        kddManager.validateNormalization(
            kddResult,
            &errorMessage
            );

    qInfo().noquote()
        << "\n========================================";

    qInfo().noquote()
        << "    AGRITECH NORMALIZATION VALIDATION";

    qInfo().noquote()
        << "========================================";

    if (!validationSuccessful)
    {
        kddResult.errorMessage = errorMessage;

        qWarning().noquote()
            << "Validation result: FAILED";

        qWarning().noquote()
            << "Error:" << errorMessage;

        qInfo().noquote()
            << "========================================";

        return false;
    }

    const qint64 trainingValueCount =
        static_cast<qint64>(
            kddResult.normalizedTrainingFeatures.rows
            ) *
        kddResult.normalizedTrainingFeatures.cols;

    const qint64 testingValueCount =
        static_cast<qint64>(
            kddResult.normalizedTestingFeatures.rows
            ) *
        kddResult.normalizedTestingFeatures.cols;

    qInfo().noquote()
        << "Matrix dimensions          : PASS";

    qInfo().noquote()
        << "Matrix data types          : PASS";

    qInfo().noquote()
        << "Normalization parameters   : PASS";

    qInfo().noquote()
        << "Training parameter check   : PASS";

    qInfo().noquote()
        << "Numerical feature values   : PASS";

    qInfo().noquote()
        << "Binary feature preservation: PASS";

    qInfo().noquote()
        << "Training range check       : PASS";

    qInfo().noquote()
        << "Finite value check         : PASS";

    qInfo().noquote()
        << "----------------------------------------";

    qInfo().noquote()
        << "Validated training values:"
        << trainingValueCount;

    qInfo().noquote()
        << "Validated testing values :"
        << testingValueCount;

    qInfo().noquote()
        << "Total validated values   :"
        << trainingValueCount + testingValueCount;

    qInfo().noquote()
        << "----------------------------------------";

    qInfo().noquote()
        << "Validation result: PASSED";

    qInfo().noquote()
        << "========================================\n";

    // Step 9: Final KDD validation
    const bool finalValidationSuccessful =
        kddManager.validateKDDResult(
            kddResult,
            &errorMessage
            );

    qInfo().noquote()
        << "\n========================================";

    qInfo().noquote()
        << "      AGRITECH FINAL KDD VALIDATION";

    qInfo().noquote()
        << "========================================";

    if (!finalValidationSuccessful)
    {
        kddResult.success = false;
        kddResult.errorMessage = errorMessage;

        qWarning().noquote()
            << "Final KDD validation: FAILED";

        qWarning().noquote()
            << "Error:" << errorMessage;

        qInfo().noquote()
            << "========================================";

        return false;
    }

    // Step 10: Validate data leakage

    QString dataLeakageError;

    if (!kddManager.validateDataLeakage(
            kddResult,
            &dataLeakageError))
    {
        kddResult.success = false;

        kddResult.errorMessage =
            "Data leakage validation failed: " +
            dataLeakageError;

        qWarning().noquote()
            << kddResult.errorMessage;

        return false;
    }

    kddResult.success = true;
    kddResult.errorMessage.clear();

    qInfo().noquote()
        << "Dataset structure       : PASS";
    qInfo().noquote()
        << "Record consistency      : PASS";

    qInfo().noquote()
        << "Feature consistency     : PASS";

    qInfo().noquote()
        << "Class label validation  : PASS";

    qInfo().noquote()
        << "Class distribution      : PASS";

    qInfo().noquote()
        << "Simulation isolation    : PASS";

    qInfo().noquote()
        << "Original feature values : PASS";

    qInfo().noquote()
        << "Normalization validation: PASS";

    qInfo().noquote()
        << "----------------------------------------";

    qInfo().noquote()
        << "Total valid records:"
        << kddResult.statistics.validRecords;

    qInfo().noquote()
        << "Training records   :"
        << kddResult.statistics.trainingRecords;

    qInfo().noquote()
        << "Testing records    :"
        << kddResult.statistics.testingRecords;

    qInfo().noquote()
        << "Feature count      :"
        << kddResult.statistics.featureCount;

    qInfo().noquote()
        << "----------------------------------------";

    qInfo().noquote()
        << "Final KDD validation: PASSED";

    qInfo().noquote()
        << "KDD result success:"
        << kddResult.success;

    qInfo().noquote()
        << "Dataset is ready for machine learning.";

    qInfo().noquote()
        << "========================================\n";

    return true;


}
void MainWindow::printKDDStatistics() const
{
    const KDDStatistics &statistics =
        kddResult.statistics;

    const KDDDataset &dataset =
        kddResult.completeDataset;

    qInfo().noquote()
        << "\n========================================";

    qInfo().noquote()
        << "       AGRITECH KDD DATASET";

    qInfo().noquote()
        << "========================================";

    qInfo().noquote()
        << "Input records    :"
        << statistics.inputRecords;

    qInfo().noquote()
        << "Valid records    :"
        << statistics.validRecords;

    qInfo().noquote()
        << "Rejected records :"
        << statistics.rejectedRecords;

    qInfo().noquote()
        << "Feature count    :"
        << statistics.featureCount;

    qInfo().noquote()
        << "Healthy records  :"
        << statistics.healthyRecords;

    qInfo().noquote()
        << "At Risk records  :"
        << statistics.atRiskRecords;

    qInfo().noquote()
        << "----------------------------------------";

    qInfo().noquote()
        << "Feature matrix:"
        << dataset.features.rows
        << "x"
        << dataset.features.cols;

    qInfo().noquote()
        << "Label matrix:"
        << dataset.labels.rows
        << "x"
        << dataset.labels.cols;

    qInfo().noquote()
        << "Station IDs:"
        << dataset.stationIds.size();

    if (!dataset.features.empty() &&
        !dataset.labels.empty())
    {
        qInfo().noquote()
            << "----------------------------------------";

        qInfo().noquote()
            << "FIRST FEATURE ROW";

        for (int column = 0;
             column < dataset.features.cols;
             ++column)
        {
            qInfo().noquote()
                << dataset.featureNames.at(column)
                << ":"
                << dataset.features.at<float>(
                       0, column);
        }

        qInfo().noquote()
            << "Class label:"
            << dataset.labels.at<int>(0, 0);
    }

    qInfo().noquote()
        << "========================================\n";
}

void MainWindow::printDatasetSplitStatistics() const
{
    const KDDStatistics &statistics =
        kddResult.statistics;

    qInfo().noquote()
        << "\n========================================";

    qInfo().noquote()
        << "       AGRITECH DATASET SPLIT";

    qInfo().noquote()
        << "========================================";

    qInfo().noquote()
        << "Total records           :"
        << statistics.validRecords;

    qInfo().noquote()
        << "Total simulation groups :"
        << statistics.totalSimulationGroups;

    qInfo().noquote()
        << "Random seed             :"
        << kddSettings.randomSeed;

    qInfo().noquote()
        << "Target training ratio   :"
        << QString::number(
               kddSettings.trainingRatio * 100.0,
               'f',
               2
               ) + "%";

    qInfo().noquote()
        << "Target testing ratio    :"
        << QString::number(
               (1.0 - kddSettings.trainingRatio) * 100.0,
               'f',
               2
               ) + "%";

    qInfo().noquote()
        << "----------------------------------------";

    qInfo().noquote()
        << "TRAINING DATASET";

    qInfo().noquote()
        << "----------------------------------------";

    qInfo().noquote()
        << "Records          :"
        << statistics.trainingRecords;

    qInfo().noquote()
        << "Simulation groups:"
        << statistics.trainingSimulationGroups;

    qInfo().noquote()
        << "Healthy records  :"
        << statistics.trainingHealthyRecords;

    qInfo().noquote()
        << "At Risk records  :"
        << statistics.trainingAtRiskRecords;

    qInfo().noquote()
        << "Actual ratio     :"
        << QString::number(
               statistics.actualTrainingRatio * 100.0,
               'f',
               2
               ) + "%";

    qInfo().noquote()
        << "Feature matrix   :"
        << QString("%1 x %2")
               .arg(kddResult.trainingDataset.features.rows)
               .arg(kddResult.trainingDataset.features.cols);

    qInfo().noquote()
        << "Label matrix     :"
        << QString("%1 x %2")
               .arg(kddResult.trainingDataset.labels.rows)
               .arg(kddResult.trainingDataset.labels.cols);

    qInfo().noquote()
        << "----------------------------------------";

    qInfo().noquote()
        << "TESTING DATASET";

    qInfo().noquote()
        << "----------------------------------------";

    qInfo().noquote()
        << "Records          :"
        << statistics.testingRecords;

    qInfo().noquote()
        << "Simulation groups:"
        << statistics.testingSimulationGroups;

    qInfo().noquote()
        << "Healthy records  :"
        << statistics.testingHealthyRecords;

    qInfo().noquote()
        << "At Risk records  :"
        << statistics.testingAtRiskRecords;

    qInfo().noquote()
        << "Actual ratio     :"
        << QString::number(
               statistics.actualTestingRatio * 100.0,
               'f',
               2
               ) + "%";

    qInfo().noquote()
        << "Feature matrix   :"
        << QString("%1 x %2")
               .arg(kddResult.testingDataset.features.rows)
               .arg(kddResult.testingDataset.features.cols);

    qInfo().noquote()
        << "Label matrix     :"
        << QString("%1 x %2")
               .arg(kddResult.testingDataset.labels.rows)
               .arg(kddResult.testingDataset.labels.cols);

    qInfo().noquote()
        << "========================================\n";
}

void MainWindow::printNormalizationStatistics() const
{
    const cv::Mat &trainingFeatures =
        kddResult.normalizedTrainingFeatures;

    const cv::Mat &testingFeatures =
        kddResult.normalizedTestingFeatures;

    const cv::Mat &minimumValues =
        kddResult.normalization.minimumValues;

    const cv::Mat &maximumValues =
        kddResult.normalization.maximumValues;

    const QStringList featureNames =
        kddResult.completeDataset.featureNames;

    qInfo().noquote()
        << "\n========================================";

    qInfo().noquote()
        << "     AGRITECH MIN-MAX NORMALIZATION";

    qInfo().noquote()
        << "========================================";

    if (trainingFeatures.empty() ||
        testingFeatures.empty() ||
        minimumValues.empty() ||
        maximumValues.empty())
    {
        qWarning().noquote()
            << "Normalization results are not available.";

        return;
    }

    qInfo().noquote()
        << "Training feature matrix:"
        << QString("%1 x %2")
               .arg(trainingFeatures.rows)
               .arg(trainingFeatures.cols);

    qInfo().noquote()
        << "Testing feature matrix :"
        << QString("%1 x %2")
               .arg(testingFeatures.rows)
               .arg(testingFeatures.cols);

    qInfo().noquote()
        << "Minimum values matrix  :"
        << QString("%1 x %2")
               .arg(minimumValues.rows)
               .arg(minimumValues.cols);

    qInfo().noquote()
        << "Maximum values matrix  :"
        << QString("%1 x %2")
               .arg(maximumValues.rows)
               .arg(maximumValues.cols);

    int normalizedFeatureCount = 0;
    int preservedFeatureCount = 0;

    int outsideRangeCount = 0;
    int constantFeatureCount = 0;

    for (int col = 0;
         col < trainingFeatures.cols;
         ++col)
    {
        const bool isNumerical =
            (col >= 0 && col <= 5) ||
            col == 7;

        double trainingMinimum = 0.0;
        double trainingMaximum = 0.0;

        double testingMinimum = 0.0;
        double testingMaximum = 0.0;

        cv::minMaxLoc(
            trainingFeatures.col(col),
            &trainingMinimum,
            &trainingMaximum
            );

        cv::minMaxLoc(
            testingFeatures.col(col),
            &testingMinimum,
            &testingMaximum
            );

        const float originalMinimum =
            minimumValues.at<float>(0, col);

        const float originalMaximum =
            maximumValues.at<float>(0, col);

        qInfo().noquote()
            << "----------------------------------------";

        qInfo().noquote()
            << "Feature:"
            << featureNames.value(col);

        if (isNumerical)
        {
            normalizedFeatureCount++;

            qInfo().noquote()
                << "Operation: Min-Max Normalization";

            qInfo().noquote()
                << "Original training minimum:"
                << QString::number(
                       originalMinimum, 'f', 4
                       );

            qInfo().noquote()
                << "Original training maximum:"
                << QString::number(
                       originalMaximum, 'f', 4
                       );

            if (originalMinimum == originalMaximum)
            {
                constantFeatureCount++;

                qInfo().noquote()
                    << "Constant numerical feature.";
            }

            int featureOutsideRangeCount = 0;

            for (int row = 0;
                 row < testingFeatures.rows;
                 ++row)
            {
                const float value =
                    testingFeatures.at<float>(
                        row, col
                        );

                if (value < 0.0f ||
                    value > 1.0f)
                {
                    featureOutsideRangeCount++;
                }
            }

            outsideRangeCount +=
                featureOutsideRangeCount;

            qInfo().noquote()
                << "Testing values outside [0,1]:"
                << featureOutsideRangeCount;
        }
        else
        {
            preservedFeatureCount++;

            qInfo().noquote()
                << "Operation: Binary Feature Preserved";
        }

        qInfo().noquote()
            << "Normalized training range:"
            << QString("[%1, %2]")
                   .arg(trainingMinimum, 0, 'f', 4)
                   .arg(trainingMaximum, 0, 'f', 4);

        qInfo().noquote()
            << "Normalized testing range :"
            << QString("[%1, %2]")
                   .arg(testingMinimum, 0, 'f', 4)
                   .arg(testingMaximum, 0, 'f', 4);
    }

    qInfo().noquote()
        << "========================================";

    qInfo().noquote()
        << "NORMALIZATION SUMMARY";

    qInfo().noquote()
        << "========================================";

    qInfo().noquote()
        << "Normalized numerical features:"
        << normalizedFeatureCount;

    qInfo().noquote()
        << "Preserved binary features    :"
        << preservedFeatureCount;

    qInfo().noquote()
        << "Constant numerical features  :"
        << constantFeatureCount;

    qInfo().noquote()
        << "Testing values outside [0,1] :"
        << outsideRangeCount;

    qInfo().noquote()
        << "========================================\n";
}
bool MainWindow::runModelAnalysis()
{
    // Clear previous risk prediction
    clearPredictionResults();

    updatePredictionStatus(
        "Run prediction after model analysis."
        );

    // Clear previous analysis result
    modelAnalysisResult =
        ModelAnalysisResult();

    // Release previously trained models
    modelManager.reset();

    if (!kddResult.success)
    {
        modelAnalysisResult.errorMessage =
            "KDD dataset is not ready.";

        updatePredictionStatus(
            "Model analysis failed.",
            false
            );

        qWarning().noquote()
            << modelAnalysisResult.errorMessage;

        return false;
    }

    qInfo().noquote()
        << "\n========================================";

    qInfo().noquote()
        << "     AGRITECH MACHINE LEARNING";

    qInfo().noquote()
        << "========================================";

    qInfo().noquote()
        << "Training records:"
        << kddResult.trainingDataset.features.rows;

    qInfo().noquote()
        << "Testing records :"
        << kddResult.testingDataset.features.rows;

    qInfo().noquote()
        << "Feature count   :"
        << KDDManager::featureCount();

    qInfo().noquote()
        << "----------------------------------------";

    qInfo().noquote()
        << "Starting model training...";

    const bool analysisSuccessful =
        modelManager.trainAllModels(
            kddResult,
            modelSettings,
            modelAnalysisResult
            );

    printModelAnalysisResults();

    if (!analysisSuccessful)
    {
        qWarning().noquote()
            << "Machine learning analysis failed.";

        qWarning().noquote()
            << modelAnalysisResult.errorMessage;

        updatePredictionStatus(
            "Model analysis failed.",
            false
            );

        return false;
    }

    qInfo().noquote()
        << "Machine learning analysis completed successfully.";

    updatePredictionStatus(
        "Waiting for prediction."
        );

    return true;
}

void MainWindow::printModelResult(
    const ModelResult &result) const
{
    qInfo().noquote()
        << "\n========================================";

    qInfo().noquote()
        << result.modelName.toUpper();

    qInfo().noquote()
        << "========================================";

    if (!result.success)
    {
        qWarning().noquote()
            << "Model status: FAILED";

        qWarning().noquote()
            << "Error:"
            << result.errorMessage;

        qInfo().noquote()
            << "========================================";

        return;
    }

    const ModelMetrics &metrics =
        result.metrics;

    const ConfusionMatrix &matrix =
        metrics.confusionMatrix;

    qInfo().noquote()
        << "Model status    : PASSED";

    qInfo().noquote()
        << "Training records:"
        << result.trainingRecords;

    qInfo().noquote()
        << "Testing records :"
        << result.testingRecords;

    qInfo().noquote()
        << "----------------------------------------";

    qInfo().noquote()
        << "PERFORMANCE METRICS";

    qInfo().noquote()
        << "----------------------------------------";

    qInfo().noquote()
        << "Accuracy :"
        << QString::number(
               metrics.accuracy * 100.0,
               'f',
               2
               ) + "%";

    qInfo().noquote()
        << "Precision:"
        << QString::number(
               metrics.precision * 100.0,
               'f',
               2
               ) + "%";

    qInfo().noquote()
        << "Recall   :"
        << QString::number(
               metrics.recall * 100.0,
               'f',
               2
               ) + "%";

    qInfo().noquote()
        << "F1-Score :"
        << QString::number(
               metrics.f1Score * 100.0,
               'f',
               2
               ) + "%";

    qInfo().noquote()
        << "----------------------------------------";

    qInfo().noquote()
        << "CONFUSION MATRIX";

    qInfo().noquote()
        << "----------------------------------------";

    qInfo().noquote()
        << "True Positive :"
        << matrix.truePositive;

    qInfo().noquote()
        << "True Negative :"
        << matrix.trueNegative;

    qInfo().noquote()
        << "False Positive:"
        << matrix.falsePositive;

    qInfo().noquote()
        << "False Negative:"
        << matrix.falseNegative;

    const int totalPredictions =
        matrix.truePositive +
        matrix.trueNegative +
        matrix.falsePositive +
        matrix.falseNegative;

    qInfo().noquote()
        << "Total predictions:"
        << totalPredictions;

    qInfo().noquote()
        << "----------------------------------------";

    qInfo().noquote()
        << "EXECUTION TIME";

    qInfo().noquote()
        << "----------------------------------------";

    qInfo().noquote()
        << "Training time  :"
        << QString::number(
               result.trainingTimeMs,
               'f',
               3
               )
        << "ms";

    qInfo().noquote()
        << "Prediction time:"
        << QString::number(
               result.predictionTimeMs,
               'f',
               3
               )
        << "ms";

    qInfo().noquote()
        << "========================================";
}
void MainWindow::printModelAnalysisResults() const
{
    printModelResult(
        modelAnalysisResult.decisionTreeResult
        );

    printModelResult(
        modelAnalysisResult.knnResult
        );

    printModelResult(
        modelAnalysisResult.svmResult
        );

    qInfo().noquote()
        << "\n========================================";

    qInfo().noquote()
        << "       MODEL ANALYSIS SUMMARY";

    qInfo().noquote()
        << "========================================";

    const QVector<ModelResult> results =
        {
            modelAnalysisResult.decisionTreeResult,
            modelAnalysisResult.knnResult,
            modelAnalysisResult.svmResult
        };

    int successfulModels = 0;

    for (const ModelResult &result : results)
    {
        qInfo().noquote()
            << result.modelName
            << ":"
            << (result.success ? "PASS" : "FAIL");

        if (result.success)
        {
            successfulModels++;
        }
    }

    qInfo().noquote()
        << "----------------------------------------";

    qInfo().noquote()
        << "Total models     :"
        << results.size();

    qInfo().noquote()
        << "Successful models:"
        << successfulModels;

    qInfo().noquote()
        << "Failed models    :"
        << results.size() - successfulModels;

    qInfo().noquote()
        << "----------------------------------------";

    qInfo().noquote()
        << "Overall analysis:"
        << (modelAnalysisResult.success
                ? "PASSED"
                : "FAILED");

    qInfo().noquote()
        << "========================================\n";
}
void MainWindow::setupModelAnalysis()
{
    setupModelComparisonChart();

    resetModelAnalysis();

    ui->analysisSummaryValueLabel->setWordWrap(true);

    ui->modelStatusLabel->setWordWrap(true);

    connect(
        ui->runAnalysisButton,
        &QPushButton::clicked,
        this,
        &MainWindow::executeModelAnalysis
        );

    updateModelRecordCount();

    qInfo().noquote()
        << "Model Analysis GUI initialized.";
}
void MainWindow::updateModelRecordCount()
{
    if (!warehouseDataAvailable)
    {
        ui->modelRecordCountLabel->setText(
            "Available Records: 0"
            );

        ui->runAnalysisButton->setEnabled(false);

        return;
    }

    const int recordCount =
        warehouseMeasurements.size();

    const QLocale locale(QLocale::English);

    ui->modelRecordCountLabel->setText(
        QString("Available Records: %1")
            .arg(locale.toString(recordCount))
        );

    ui->runAnalysisButton->setEnabled(
        recordCount > 0
        );
}
void MainWindow::resetModelAnalysis()
{
    // Release previously trained models
    modelManager.reset();

    // Clear previous analysis result
    modelAnalysisResult =
        ModelAnalysisResult();

    // Clear previous KDD result
    kddResult =
        KDDResult();

    // Reset model performance labels
    ui->decisionTreeValueLabel->setText("--");

    ui->knnValueLabel->setText("--");

    ui->svmValueLabel->setText("--");

    // Reset model selection labels
    ui->bestModelValueLabel->setText("--");

    ui->bestScoreValueLabel->setText("--");

    // Reset analysis summary
    ui->analysisSummaryValueLabel->setText(
        "No model analysis has been performed."
        );

    // Reset model analysis status
    ui->modelStatusLabel->setText(
        "Status: Waiting for model analysis."
        );

    ui->modelStatusLabel->setStyleSheet(
        "color: #54765D;"
        "font-size: 12px;"
        );

    // Clear model comparison chart
    clearModelComparisonChart();

    // Clear previous risk prediction
    clearPredictionResults();

    // Update risk prediction status
    updatePredictionStatus(
        "Run Model Analysis before prediction."
        );

    qInfo().noquote()
        << "MODEL INVALIDATION:"
        << "Models, KDD and prediction results cleared.";
}
void MainWindow::updateModelStatus(
    const QString &message,
    bool success)
{
    ui->modelStatusLabel->setText(
        "Status: " + message
        );

    if (success)
    {
        ui->modelStatusLabel->setStyleSheet(
            "color: #43845C;"
            "font-size: 12px;"
            "font-weight: bold;"
            );
    }
    else
    {
        ui->modelStatusLabel->setStyleSheet(
            "color: #B3261E;"
            "font-size: 12px;"
            "font-weight: bold;"
            );
    }
}
void MainWindow::updateModelAnalysisResults()
{
    if (!modelAnalysisResult.success)
    {
        return;
    }

    const ModelResult &decisionTree =
        modelAnalysisResult.decisionTreeResult;

    const ModelResult &knn =
        modelAnalysisResult.knnResult;

    const ModelResult &svm =
        modelAnalysisResult.svmResult;

    // Decision Tree accuracy
    ui->decisionTreeValueLabel->setText(
        QString::number(
            decisionTree.metrics.accuracy * 100.0,
            'f',
            2
            ) + "%"
        );

    // kNN accuracy
    ui->knnValueLabel->setText(
        QString::number(
            knn.metrics.accuracy * 100.0,
            'f',
            2
            ) + "%"
        );

    // SVM accuracy
    ui->svmValueLabel->setText(
        QString::number(
            svm.metrics.accuracy * 100.0,
            'f',
            2
            ) + "%"
        );

    // Update comparison chart
    updateModelComparisonChart();

    // Select best performing model
    const bool selectionSuccessful =
        modelManager.selectBestModel(
            modelAnalysisResult
            );

    if (!selectionSuccessful)
    {
        ui->bestModelValueLabel->setText(
            "Unavailable"
            );

        ui->bestScoreValueLabel->setText("--");

        ui->analysisSummaryValueLabel->setText(
            modelAnalysisResult.bestModel.errorMessage
            );

        updateModelStatus(
            "Models evaluated, but model selection failed.",
            false
            );

        return;
    }

    const ModelSelectionResult &bestModel =
        modelAnalysisResult.bestModel;

    // Display selected model name
    ui->bestModelValueLabel->setText(
        bestModel.modelName
        );

    // Display best F1-Score
    ui->bestScoreValueLabel->setText(
        QString::number(
            bestModel.metrics.f1Score * 100.0,
            'f',
            2
            ) + "%"
        );

    // Prepare analysis summary
    const QString summary =
        QString(
            "%1 achieved the highest F1-Score "
            "on the current test dataset.\n"
            "Training Records: %2 | "
            "Testing Records: %3"
            )
            .arg(bestModel.modelName)
            .arg(kddResult.statistics.trainingRecords)
            .arg(kddResult.statistics.testingRecords);

    ui->analysisSummaryValueLabel->setText(
        summary
        );

    updateModelStatus(
        "Model analysis and selection completed successfully."
        );
}
void MainWindow::executeModelAnalysis()
{
    // Step 1: Check warehouse availability
    if (!warehouseDataAvailable ||
        warehouseMeasurements.isEmpty())
    {
        resetModelAnalysis();

        updateModelRecordCount();

        updateModelStatus(
            "No measurements available for analysis.",
            false
            );

        return;
    }

    // Step 2: Clear previous analysis
    resetModelAnalysis();

    // Step 3: Disable analysis button
    ui->runAnalysisButton->setEnabled(false);

    ui->runAnalysisButton->setText(
        "Running Analysis..."
        );

    // Step 4: Update status
    updateModelStatus(
        "Preparing dataset and training models..."
        );

    // Step 5: Activate wait cursor
    QApplication::setOverrideCursor(
        Qt::WaitCursor
        );

    // Update visible GUI elements
    ui->runAnalysisButton->repaint();

    ui->modelStatusLabel->repaint();

    ui->decisionTreeValueLabel->repaint();

    ui->knnValueLabel->repaint();

    ui->svmValueLabel->repaint();

    // Step 6: Prepare current KDD dataset
    const bool kddSuccessful =
        prepareKDDDataset();

    bool analysisSuccessful = false;

    // Step 7: Train and evaluate models
    if (kddSuccessful)
    {
        analysisSuccessful =
            runModelAnalysis();
    }

    // Step 8: Restore GUI state
    QApplication::restoreOverrideCursor();

    ui->runAnalysisButton->setText(
        "Run Analysis"
        );

    updateModelRecordCount();

    // Step 9: Handle KDD failure
    if (!kddSuccessful)
    {
        updateModelStatus(
            "Dataset preparation failed.",
            false
            );

        ui->analysisSummaryValueLabel->setText(
            kddResult.errorMessage
            );

        return;
    }

    // Step 10: Handle model analysis failure
    if (!analysisSuccessful)
    {
        updateModelStatus(
            "Model analysis failed.",
            false
            );

        ui->analysisSummaryValueLabel->setText(
            modelAnalysisResult.errorMessage
            );

        return;
    }

    // Step 11: Display analysis results
    updateModelAnalysisResults();
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    setupPlantAnalysis();
    setupRiskPrediction();
    setupReports();

    setWindowTitle(
        "AgriTech - Intelligent Plant Health System"
        );

    setupNavigation();

    setupDataGenerator();

    setupDashboard();

    setupMeasurementHistory();

    setupKDD();

    setupModelAnalysis();
    setupRiskPrediction();
    setupReports();

    if (!initializeDatabase())
    {
        ui->generateDataButton->setEnabled(false);

        resetDashboard();

        updateMeasurementHistory();
    }
    else
    {
        if (refreshWarehouseMeasurements())
        {
            updateDashboard();

            updateMeasurementHistory();
        }
        else
        {
            resetDashboard();

            updateMeasurementHistory();
        }
    }

    updateModelRecordCount();

    navigateToPage(
        ui->dashboardPage,
        ui->dashboardButton
        );
}

bool MainWindow::loadCleanedMeasurements()
{
    if (cleanedMeasurements.isEmpty())
    {
        updateGeneratorStatus(
            "No valid measurements to save.",
            false
            );

        return false;
    }

    QString errorMessage;

    DatabaseStatistics newStatistics;

    const bool loaded =
        databaseManager.loadMeasurements(
            cleanedMeasurements,
            newStatistics,
            &errorMessage
            );

    if (!loaded)
    {
        qWarning().noquote()
            << "Database load error:"
            << errorMessage;

        updateGeneratorStatus(
            "Data cleaned, but database loading failed.",
            false
            );

        QMessageBox::critical(
            this,
            "Database Load Error",
            errorMessage
            );

        return false;
    }

    databaseStatistics =
        newStatistics;

    printDatabaseStatistics();

    if (refreshWarehouseMeasurements())
    {
        updateDashboard();

        updateMeasurementHistory();

        // Invalidate models only when new records
        // have been inserted into the warehouse
        if (databaseStatistics.insertedRecords > 0)
        {
            resetModelAnalysis();

            updateModelStatus(
                "New measurements available. "
                "Run analysis again."
                );
        }

        updateModelRecordCount();
    }
    else
    {
        resetDashboard();

        updateMeasurementHistory();

        resetModelAnalysis();

        updateModelRecordCount();

        updateModelStatus(
            "Warehouse data could not be refreshed.",
            false
            );

        QMessageBox::warning(
            this,
            "Data Refresh Error",
            "Data was saved, but the application "
            "could not refresh the warehouse data."
            );
    }

    return true;
}
void MainWindow::setupModelComparisonChart()
{
    if (modelComparisonChartView != nullptr)
    {
        return;
    }

    QChart *chart = new QChart();

    chart->setBackgroundBrush(
        QColor("#FFFFFF")
        );

    chart->setBackgroundRoundness(0);

    chart->setAnimationOptions(
        QChart::NoAnimation
        );

    chart->legend()->hide();

    modelComparisonChartView =
        new QChartView(
            chart,
            ui->modelComparisonChartFrame
            );

    modelComparisonChartView->setRenderHint(
        QPainter::Antialiasing
        );

    modelComparisonChartView->setSizePolicy(
        QSizePolicy::Expanding,
        QSizePolicy::Expanding
        );

    modelComparisonChartView->setStyleSheet(
        "background-color: white;"
        "border: none;"
        );

    QLayout *chartLayout =
        ui->modelComparisonChartFrame->layout();

    if (chartLayout == nullptr)
    {
        chartLayout = new QVBoxLayout(
            ui->modelComparisonChartFrame
            );
    }

    chartLayout->setContentsMargins(
        0, 0, 0, 0
        );

    chartLayout->setSpacing(0);

    chartLayout->addWidget(
        modelComparisonChartView
        );

    qInfo().noquote()
        << "Model Comparison Chart initialized.";
}

void MainWindow::updateModelComparisonChart()
{
    if (modelComparisonChartView == nullptr)
    {
        return;
    }

    if (!modelAnalysisResult.success)
    {
        clearModelComparisonChart();

        return;
    }

    // Step 1: Read model metrics
    const ModelMetrics &decisionTreeMetrics =
        modelAnalysisResult.decisionTreeResult.metrics;

    const ModelMetrics &knnMetrics =
        modelAnalysisResult.knnResult.metrics;

    const ModelMetrics &svmMetrics =
        modelAnalysisResult.svmResult.metrics;

    // Step 2: Create Decision Tree bar set
    QBarSet *decisionTreeSet =
        new QBarSet("Decision Tree");

    *decisionTreeSet
        << decisionTreeMetrics.accuracy * 100.0
        << decisionTreeMetrics.precision * 100.0
        << decisionTreeMetrics.recall * 100.0
        << decisionTreeMetrics.f1Score * 100.0;

    decisionTreeSet->setColor(
        QColor("#246344")
        );

    decisionTreeSet->setBorderColor(
        QColor("#246344")
        );

    // Step 3: Create kNN bar set
    QBarSet *knnSet =
        new QBarSet("kNN");

    *knnSet
        << knnMetrics.accuracy * 100.0
        << knnMetrics.precision * 100.0
        << knnMetrics.recall * 100.0
        << knnMetrics.f1Score * 100.0;

    knnSet->setColor(
        QColor("#75A87B")
        );

    knnSet->setBorderColor(
        QColor("#75A87B")
        );

    // Step 4: Create SVM bar set
    QBarSet *svmSet =
        new QBarSet("SVM");

    *svmSet
        << svmMetrics.accuracy * 100.0
        << svmMetrics.precision * 100.0
        << svmMetrics.recall * 100.0
        << svmMetrics.f1Score * 100.0;

    svmSet->setColor(
        QColor("#B5A35C")
        );

    svmSet->setBorderColor(
        QColor("#B5A35C")
        );

    // Step 5: Create grouped bar series
    QBarSeries *series =
        new QBarSeries();

    series->append(decisionTreeSet);

    series->append(knnSet);

    series->append(svmSet);

    series->setBarWidth(0.85);

    // Display metric values
    series->setLabelsVisible(true);

    series->setLabelsFormat("@value%");

    series->setLabelsPrecision(4);

    series->setLabelsPosition(
        QAbstractBarSeries::LabelsOutsideEnd
        );

    QFont barLabelFont;

    barLabelFont.setPointSize(8);

    decisionTreeSet->setLabelFont(barLabelFont);

    knnSet->setLabelFont(barLabelFont);

    svmSet->setLabelFont(barLabelFont);

    decisionTreeSet->setLabelColor(
        QColor("#173E2B")
        );

    knnSet->setLabelColor(
        QColor("#173E2B")
        );

    svmSet->setLabelColor(
        QColor("#173E2B")
        );

    // Step 6: Create chart
    QChart *chart = new QChart();

    chart->addSeries(series);

    chart->setBackgroundBrush(
        QColor("#FFFFFF")
        );

    chart->setBackgroundRoundness(0);

    chart->setMargins(
        QMargins(10, 10, 10, 5)
        );

    chart->layout()->setContentsMargins(
        10, 10, 10, 10
        );

    chart->setAnimationOptions(
        QChart::NoAnimation
        );

    // Step 7: Configure X axis
    QStringList categories;

    categories
        << "Accuracy"
        << "Precision"
        << "Recall"
        << "F1-Score";

    QBarCategoryAxis *axisX =
        new QBarCategoryAxis();

    axisX->append(categories);

    axisX->setLabelsColor(
        QColor("#173E2B")
        );

    axisX->setGridLineVisible(false);

    QFont axisFont;

    axisFont.setPointSize(9);

    axisX->setLabelsFont(axisFont);

    chart->addAxis(
        axisX,
        Qt::AlignBottom
        );

    series->attachAxis(axisX);

    // Step 8: Configure Y axis
    QValueAxis *axisY =
        new QValueAxis();

    axisY->setRange(
        0.0,
        100.0
        );

    axisY->setTickCount(5);

    axisY->setLabelFormat("%.0f%%");

    axisY->setLabelsColor(
        QColor("#54765D")
        );

    axisY->setLabelsFont(axisFont);

    axisY->setGridLineColor(
        QColor("#E3EDE3")
        );

    chart->addAxis(
        axisY,
        Qt::AlignLeft
        );

    series->attachAxis(axisY);

    // Step 9: Configure legend
    chart->legend()->setVisible(true);

    chart->legend()->setAlignment(
        Qt::AlignBottom
        );

    chart->legend()->setLabelColor(
        QColor("#173E2B")
        );

    QFont legendFont;

    legendFont.setPointSize(9);

    chart->legend()->setFont(
        legendFont
        );

    // Step 10: Replace previous chart
    QChart *previousChart =
        modelComparisonChartView->chart();

    modelComparisonChartView->setChart(
        chart
        );

    delete previousChart;

    qInfo().noquote()
        << "Model Comparison Chart updated successfully.";
}

void MainWindow::clearModelComparisonChart()
{
    if (modelComparisonChartView == nullptr)
    {
        return;
    }

    QChart *chart = new QChart();

    chart->setBackgroundBrush(
        QColor("#FFFFFF")
        );

    chart->setBackgroundRoundness(0);

    chart->setAnimationOptions(
        QChart::NoAnimation
        );

    chart->setTitle(
        "Run analysis to compare model performance."
        );

    chart->setTitleBrush(
        QColor("#54765D")
        );

    QFont titleFont;

    titleFont.setPointSize(10);

    chart->setTitleFont(
        titleFont
        );

    chart->legend()->hide();

    QChart *previousChart =
        modelComparisonChartView->chart();

    modelComparisonChartView->setChart(
        chart
        );

    delete previousChart;
}

void MainWindow::setupRiskPrediction()
{
    // Air Temperature
    ui->predictionAirTempSpinBox->setRange(
        -50, 70
        );

    // Air Humidity
    ui->predictionAirHumiditySpinBox->setRange(
        0, 100
        );

    // Soil Moisture
    ui->predictionSoilMoistureSpinBox->setRange(
        0, 100
        );

    // Soil Temperature
    ui->predictionSoilTempSpinBox->setRange(
        -30, 70
        );

    // Soil pH
    ui->predictionSoilPhSpinBox->setRange(
        0, 14
        );

    // Light Intensity
    ui->predictionLightSpinBox->setRange(
        0, 200000
        );

    // Leaf Wetness
    ui->predictionLeafWetnessComboBox->clear();

    ui->predictionLeafWetnessComboBox->addItems(
        {"Dry", "Wet"}
        );

    // Time of Day
    ui->predictionTimeOfDayComboBox->clear();

    ui->predictionTimeOfDayComboBox->addItems(
        {"Day", "Night"}
        );

    // Plant Type
    ui->predictionPlantTypeComboBox->clear();

    ui->predictionPlantTypeComboBox->addItems(
        {"Tomato", "Cucumber", "Pepper"}
        );

    // Result label configuration
    ui->riskAssessmentValueLabel->setWordWrap(true);

    ui->predictionStatusLabel->setWordWrap(true);

    // Predict Risk button
    connect(
        ui->predictRiskButton,
        &QPushButton::clicked,
        this,
        &MainWindow::predictPlantRisk
        );

    // Reset Values button
    connect(
        ui->resetPredictionButton,
        &QPushButton::clicked,
        this,
        &MainWindow::resetPredictionValues
        );

    // Reset initial values
    resetPredictionValues();

    // =====================================
    // Input Change Detection
    // =====================================

    // Air Temperature
    connect(
        ui->predictionAirTempSpinBox,
        QOverload<double>::of(
            &QDoubleSpinBox::valueChanged
            ),
        this,
        &MainWindow::onPredictionInputChanged
        );

    // Air Humidity
    connect(
        ui->predictionAirHumiditySpinBox,
        QOverload<double>::of(
            &QDoubleSpinBox::valueChanged
            ),
        this,
        &MainWindow::onPredictionInputChanged
        );

    // Soil Moisture
    connect(
        ui->predictionSoilMoistureSpinBox,
        QOverload<double>::of(
            &QDoubleSpinBox::valueChanged
            ),
        this,
        &MainWindow::onPredictionInputChanged
        );

    // Soil Temperature
    connect(
        ui->predictionSoilTempSpinBox,
        QOverload<double>::of(
            &QDoubleSpinBox::valueChanged
            ),
        this,
        &MainWindow::onPredictionInputChanged
        );

    // Soil pH
    connect(
        ui->predictionSoilPhSpinBox,
        QOverload<double>::of(
            &QDoubleSpinBox::valueChanged
            ),
        this,
        &MainWindow::onPredictionInputChanged
        );

    // Light Intensity
    connect(
        ui->predictionLightSpinBox,
        QOverload<int>::of(
            &QSpinBox::valueChanged
            ),
        this,
        &MainWindow::onPredictionInputChanged
        );

    // Leaf Wetness
    connect(
        ui->predictionLeafWetnessComboBox,
        &QComboBox::currentTextChanged,
        this,
        &MainWindow::onPredictionInputChanged
        );

    // Time of Day
    connect(
        ui->predictionTimeOfDayComboBox,
        &QComboBox::currentTextChanged,
        this,
        &MainWindow::onPredictionInputChanged
        );

    // Plant Type
    connect(
        ui->predictionPlantTypeComboBox,
        &QComboBox::currentTextChanged,
        this,
        &MainWindow::onPredictionInputChanged
        );
}
Measurement MainWindow::readPredictionMeasurements() const
{
    Measurement measurement;

    // Environmental measurements
    measurement.airTemperature =
        ui->predictionAirTempSpinBox->value();

    measurement.airHumidity =
        ui->predictionAirHumiditySpinBox->value();

    measurement.soilMoisture =
        ui->predictionSoilMoistureSpinBox->value();

    measurement.soilTemperature =
        ui->predictionSoilTempSpinBox->value();

    measurement.soilPh =
        ui->predictionSoilPhSpinBox->value();

    measurement.lightIntensity =
        ui->predictionLightSpinBox->value();

    // Leaf Wetness
    const QString leafWetness =
        ui->predictionLeafWetnessComboBox->currentText();

    if (leafWetness == "Wet")
    {
        measurement.leafWetness = 1;
    }
    else if (leafWetness == "Dry")
    {
        measurement.leafWetness = 0;
    }
    else
    {
        measurement.leafWetness = -1;
    }

    // Time of Day
    measurement.timeOfDay =
        ui->predictionTimeOfDayComboBox->currentText();

    // Plant Type
    measurement.plantType =
        ui->predictionPlantTypeComboBox->currentText();

    // Current seasonal assumption
    measurement.season = "Winter";

    return measurement;
}

void MainWindow::clearPredictionResults()
{
    // Reset stored prediction
    predictionResult = PredictionResult();

    // Reset Plant Health Status
    ui->predictedHealthValueLabel->setText("--");

    ui->predictedHealthValueLabel->setStyleSheet(
        "color: #43845C;"
        "font-size: 26px;"
        "font-weight: bold;"
        "background-color: transparent;"
        );

    // Reset Prediction Model
    ui->predictionModelValueLabel->setText("--");

    // Reset Risk Assessment
    ui->riskAssessmentValueLabel->setText(
        "No prediction performed yet."
        );

    ui->riskAssessmentValueLabel->setStyleSheet(
        "color: #54765D;"
        "font-size: 12px;"
        "background-color: transparent;"
        );
}

void MainWindow::resetPredictionValues()
{
    // Default environmental measurements
    ui->predictionAirTempSpinBox->setValue(25.0);

    ui->predictionAirHumiditySpinBox->setValue(65.0);

    ui->predictionSoilMoistureSpinBox->setValue(45.0);

    ui->predictionSoilTempSpinBox->setValue(22.0);

    ui->predictionSoilPhSpinBox->setValue(6.5);

    ui->predictionLightSpinBox->setValue(25000);

    // Default categorical values
    ui->predictionLeafWetnessComboBox->setCurrentText(
        "Dry"
        );

    ui->predictionTimeOfDayComboBox->setCurrentText(
        "Day"
        );

    ui->predictionPlantTypeComboBox->setCurrentText(
        "Tomato"
        );

    // Clear previous prediction
    clearPredictionResults();

    // Reset status
    updatePredictionStatus(
        "Waiting for prediction."
        );
}

void MainWindow::updatePredictionStatus(
    const QString &message,
    bool success)
{
    ui->predictionStatusLabel->setText(
        "Status: " + message
        );

    if (success)
    {
        ui->predictionStatusLabel->setStyleSheet(
            "color: #43845C;"
            "font-size: 12px;"
            "font-weight: bold;"
            "background-color: transparent;"
            );
    }
    else
    {
        ui->predictionStatusLabel->setStyleSheet(
            "color: #B3261E;"
            "font-size: 12px;"
            "font-weight: bold;"
            "background-color: transparent;"
            );
    }
}

void MainWindow::displayPredictionResult()
{
    if (!predictionResult.success)
    {
        return;
    }

    // Display predicted plant health
    ui->predictedHealthValueLabel->setText(
        predictionResult.predictedRisk
        );

    // Display selected model
    ui->predictionModelValueLabel->setText(
        predictionResult.modelName
        );

    // Display risk assessment
    ui->riskAssessmentValueLabel->setText(
        predictionResult.riskAssessment
        );

    // Healthy classification
    if (predictionResult.predictedClass == 0)
    {
        ui->predictedHealthValueLabel->setStyleSheet(
            "color: #43845C;"
            "font-size: 26px;"
            "font-weight: bold;"
            "background-color: transparent;"
            );

        ui->riskAssessmentValueLabel->setStyleSheet(
            "color: #246344;"
            "font-size: 12px;"
            "background-color: transparent;"
            );
    }

    // At Risk classification
    else if (predictionResult.predictedClass == 1)
    {
        ui->predictedHealthValueLabel->setStyleSheet(
            "color: #B3261E;"
            "font-size: 26px;"
            "font-weight: bold;"
            "background-color: transparent;"
            );

        ui->riskAssessmentValueLabel->setStyleSheet(
            "color: #B3261E;"
            "font-size: 12px;"
            "background-color: transparent;"
            );
    }

    // Update prediction status
    updatePredictionStatus(
        "Risk prediction completed successfully. "
        "Season: Winter."
        );
}

void MainWindow::predictPlantRisk()
{
    clearPredictionResults();

    // Check warehouse data availability
    if (!warehouseDataAvailable ||
        warehouseMeasurements.isEmpty())
    {
        updatePredictionStatus(
            "No measurement data available.",
            false
            );

        return;
    }

    // Check model analysis
    if (!modelAnalysisResult.success)
    {
        updatePredictionStatus(
            "Run Model Analysis before prediction.",
            false
            );

        return;
    }

    // Check selected model
    if (!modelAnalysisResult.bestModel.success)
    {
        updatePredictionStatus(
            "No prediction model has been selected.",
            false
            );

        return;
    }

    // Check KDD dataset
    if (!kddResult.success)
    {
        updatePredictionStatus(
            "KDD dataset is not ready.",
            false
            );

        return;
    }

    const ModelType selectedModel =
        modelAnalysisResult.bestModel.modelType;

    // Check model training status
    if (!modelManager.isModelTrained(selectedModel))
    {
        updatePredictionStatus(
            "Selected model is not trained.",
            false
            );

        return;
    }

    // Read environmental measurements
    const Measurement measurement =
        readPredictionMeasurements();

    // Validate training ranges
    const QStringList rangeWarnings =
        validatePredictionTrainingRange(measurement);

    // Disable prediction button
    ui->predictRiskButton->setEnabled(false);

    updatePredictionStatus(
        "Performing risk prediction..."
        );

    // Perform prediction
    const bool predictionSuccessful =
        modelManager.predictRisk(
            measurement,
            kddResult,
            modelAnalysisResult,
            predictionResult
            );

    // Enable prediction button
    ui->predictRiskButton->setEnabled(true);

    // Check prediction result
    if (!predictionSuccessful)
    {
        updatePredictionStatus(
            predictionResult.errorMessage,
            false
            );

        qWarning().noquote()
            << "Risk Prediction Error:"
            << predictionResult.errorMessage;

        return;
    }

    // Display prediction result
    displayPredictionResult();

    // Display training range warnings
    if (!rangeWarnings.isEmpty())
    {
        ui->predictionStatusLabel->setText(
            "Warning: " +
            rangeWarnings.join(" | ")
            );

        ui->predictionStatusLabel->setStyleSheet(
            "color: #B7791F;"
            "font-weight: bold;"
            "font-size: 12px;"
            "background-color: transparent;"
            );

        qDebug().noquote()
            << "TRAINING RANGE WARNING:";

        for (const QString &warning : rangeWarnings)
        {
            qDebug().noquote() << warning;
        }
    }
}





void MainWindow::onPredictionInputChanged()
{
    qDebug() << "Prediction input changed.";

    qDebug() << "Previous prediction success:"
             << predictionResult.success;

    if (!predictionResult.success)
    {
        return;
    }

    clearPredictionResults();

    updatePredictionStatus(
        "Input values changed. Run prediction again."
        );

    qDebug() << "Previous prediction cleared.";
}

QStringList MainWindow::validatePredictionTrainingRange(
    const Measurement &measurement
    ) const
{
    QStringList warnings;

    // Check KDD dataset availability
    if (!kddResult.success)
    {
        warnings.append(
            "Training dataset is not available."
            );

        return warnings;
    }

    // Extract prediction features
    cv::Mat features;

    if (!KDDManager::extractFeatures(
            measurement,
            features))
    {
        warnings.append(
            "Prediction features could not be extracted."
            );

        return warnings;
    }

    // Get training normalization parameters
    const cv::Mat &minimumValues =
        kddResult.normalization.minimumValues;

    const cv::Mat &maximumValues =
        kddResult.normalization.maximumValues;

    const QStringList featureNames =
        KDDManager::featureNames();

    // Validate matrix dimensions
    if (minimumValues.empty() ||
        maximumValues.empty() ||
        minimumValues.rows != 1 ||
        maximumValues.rows != 1 ||
        minimumValues.cols != features.cols ||
        maximumValues.cols != features.cols ||
        minimumValues.type() != CV_32F ||
        maximumValues.type() != CV_32F ||
        featureNames.size() != features.cols)
    {
        warnings.append(
            "Training range information is unavailable."
            );

        return warnings;
    }

    // Numerical feature indexes
    const QVector<int> numericalIndexes =
        {
            0, 1, 2, 3, 4, 5, 7
        };

    // Compare input values with training ranges
    for (int index : numericalIndexes)
    {
        const float value =
            features.at<float>(0, index);

        const float minimum =
            minimumValues.at<float>(0, index);

        const float maximum =
            maximumValues.at<float>(0, index);

        if (value < minimum || value > maximum)
        {
            warnings.append(
                QString(
                    "%1: %2 "
                    "(Training range: %3 - %4)"
                    )
                    .arg(featureNames.at(index))
                    .arg(value, 0, 'f', 2)
                    .arg(minimum, 0, 'f', 2)
                    .arg(maximum, 0, 'f', 2)
                );
        }
    }

    return warnings;
}

// =====================================================
// PLANT IMAGE ANALYSIS
// =====================================================

void MainWindow::setupPlantAnalysis()
{
    ui->originalImageLabel->setAlignment(
        Qt::AlignCenter);

    ui->analyzedImageLabel->setAlignment(
        Qt::AlignCenter);

    ui->originalImageLabel->setScaledContents(false);

    ui->analyzedImageLabel->setScaledContents(false);

    ui->leafAnalysisSummaryValueLabel->setWordWrap(true);

    ui->plantImageStatusLabel->setWordWrap(true);

    connect(
        ui->uploadImageButton,
        &QPushButton::clicked,
        this,
        &MainWindow::uploadPlantImage
        );

    connect(
        ui->analyzeImageButton,
        &QPushButton::clicked,
        this,
        &MainWindow::analyzePlantImage
        );

    connect(
        ui->clearImageButton,
        &QPushButton::clicked,
        this,
        &MainWindow::clearPlantImage
        );

    clearPlantImage();

    qInfo() << "Plant Analysis GUI initialized.";
}

QImage MainWindow::convertMatToQImage(
    const cv::Mat &image
    )
{
    if (image.empty())
    {
        return QImage();
    }

    cv::Mat rgbImage;

    if (image.type() == CV_8UC3)
    {
        cv::cvtColor(
            image,
            rgbImage,
            cv::COLOR_BGR2RGB
            );

        return QImage(
                   rgbImage.data,
                   rgbImage.cols,
                   rgbImage.rows,
                   static_cast<int>(rgbImage.step),
                   QImage::Format_RGB888
                   ).copy();
    }

    if (image.type() == CV_8UC1)
    {
        return QImage(
                   image.data,
                   image.cols,
                   image.rows,
                   static_cast<int>(image.step),
                   QImage::Format_Grayscale8
                   ).copy();
    }

    return QImage();
}

void MainWindow::uploadPlantImage()
{
    const QString filePath =
        QFileDialog::getOpenFileName(
            this,
            "Select Plant Image",
            QString(),
            "Image Files (*.png *.jpg *.jpeg *.bmp *.tif *.tiff)"
            );

    if (filePath.isEmpty())
    {
        return;
    }

    QString errorMessage;

    cv::Mat newImage;

    if (!plantAnalysisManager.loadImage(
            filePath,
            newImage,
            &errorMessage))
    {
        updatePlantImageStatus(
            errorMessage,
            false
            );

        return;
    }

    const QImage image =
        convertMatToQImage(newImage);

    if (image.isNull())
    {
        updatePlantImageStatus(
            "Unable to display the selected image.",
            false
            );

        return;
    }

    uploadedPlantImage = newImage;

    uploadedPlantImagePath = filePath;

    clearPlantAnalysisResults();

    ui->originalImageLabel->setPixmap(
        QPixmap::fromImage(image).scaled(
            ui->originalImageLabel->contentsRect().size(),
            Qt::KeepAspectRatio,
            Qt::SmoothTransformation
            )
        );

    ui->analyzeImageButton->setEnabled(true);

    ui->clearImageButton->setEnabled(true);

    updatePlantImageStatus(
        QString("Image loaded: %1 (%2 x %3)")
            .arg(QFileInfo(filePath).fileName())
            .arg(uploadedPlantImage.cols)
            .arg(uploadedPlantImage.rows)
        );

    qInfo().noquote()
        << "Plant image loaded:"
        << uploadedPlantImagePath;
}

void MainWindow::analyzePlantImage()
{
    if (uploadedPlantImage.empty())
    {
        updatePlantImageStatus(
            "Please upload a plant image first.",
            false
            );

        return;
    }

    clearPlantAnalysisResults();

    ui->analyzeImageButton->setEnabled(false);

    ui->uploadImageButton->setEnabled(false);

    ui->clearImageButton->setEnabled(false);

    updatePlantImageStatus(
        "Analyzing plant image..."
        );

    QApplication::setOverrideCursor(
        Qt::WaitCursor
        );

    const bool successful =
        plantAnalysisManager.analyzeImage(
            uploadedPlantImage,
            plantAnalysisResult
            );

    QApplication::restoreOverrideCursor();

    ui->analyzeImageButton->setEnabled(true);

    ui->uploadImageButton->setEnabled(true);

    ui->clearImageButton->setEnabled(true);

    if (!successful)
    {
        updatePlantImageStatus(
            plantAnalysisResult.errorMessage,
            false
            );

        return;
    }

    displayPlantAnalysisResults();

    updatePlantImageStatus(
        "Plant image analysis completed successfully."
        );
}

void MainWindow::displayPlantAnalysisResults()
{
    if (!plantAnalysisResult.success)
    {
        return;
    }

    const QImage analyzedImage =
        convertMatToQImage(
            plantAnalysisResult.analyzedImage
            );

    if (!analyzedImage.isNull())
    {
        ui->analyzedImageLabel->setPixmap(
            QPixmap::fromImage(analyzedImage).scaled(
                ui->analyzedImageLabel->contentsRect().size(),
                Qt::KeepAspectRatio,
                Qt::SmoothTransformation
                )
            );
    }

    ui->greenAreaValueLabel->setText(
        QString("%1%")
            .arg(
                plantAnalysisResult.greenPercentage,
                0,
                'f',
                2
                )
        );

    ui->yellowAreaValueLabel->setText(
        QString("%1%")
            .arg(
                plantAnalysisResult.yellowPercentage,
                0,
                'f',
                2
                )
        );

    ui->brownAreaValueLabel->setText(
        QString("%1%")
            .arg(
                plantAnalysisResult.brownPercentage,
                0,
                'f',
                2
                )
        );

    ui->greenAreaValueLabel->setStyleSheet(
        "color: #246344;"
        "font-size: 24px;"
        "font-weight: bold;"
        "background: transparent;"
        );

    ui->yellowAreaValueLabel->setStyleSheet(
        "color: #B59B24;"
        "font-size: 24px;"
        "font-weight: bold;"
        "background: transparent;"
        );

    ui->brownAreaValueLabel->setStyleSheet(
        "color: #895333;"
        "font-size: 24px;"
        "font-weight: bold;"
        "background: transparent;"
        );

    ui->leafAnalysisSummaryValueLabel->setText(
        plantAnalysisResult.summary
        );

    updateLeafColorChart();
}

void MainWindow::updateLeafColorChart()
{
    QLayout *chartLayout =
        ui->leafColorChartFrame->layout();

    if (chartLayout == nullptr)
    {
        QVBoxLayout *newLayout =
            new QVBoxLayout(
                ui->leafColorChartFrame
                );

        newLayout->setContentsMargins(
            0, 0, 0, 0
            );

        newLayout->setSpacing(0);

        chartLayout = newLayout;
    }

    // Remove previous chart.

    while (chartLayout->count() > 0)
    {
        QLayoutItem *item =
            chartLayout->takeAt(0);

        if (item->widget())
        {
            delete item->widget();
        }

        delete item;
    }

    QtCharts::QChart *chart =
        new QtCharts::QChart();

    chart->setBackgroundVisible(false);

    chart->setMargins(
        QMargins(0, 0, 0, 0)
        );

    chart->setAnimationOptions(
        QtCharts::QChart::NoAnimation
        );

    chart->setTitle(
        "Leaf Color Distribution"
        );

    chart->setTitleBrush(
        QBrush(QColor("#173E2B"))
        );

    if (plantAnalysisResult.success)
    {
        QtCharts::QPieSeries *series =
            new QtCharts::QPieSeries();

        series->setHoleSize(0.45);

        series->setPieSize(0.85);

        auto addSlice =
            [series](
                const QString &name,
                double percentage,
                const QColor &color)
        {
            if (percentage <= 0.0)
            {
                return;
            }

            QtCharts::QPieSlice *slice =
                series->append(
                    QString("%1: %2%")
                        .arg(name)
                        .arg(percentage, 0, 'f', 2),
                    percentage
                    );

            slice->setBrush(
                QBrush(color)
                );

            slice->setBorderColor(
                QColor("#FFFFFF")
                );

            slice->setBorderWidth(1);

            slice->setLabelVisible(false);
        };

        addSlice(
            "Green",
            plantAnalysisResult.greenPercentage,
            QColor("#43845C")
            );

        addSlice(
            "Yellow",
            plantAnalysisResult.yellowPercentage,
            QColor("#D9C443")
            );

        addSlice(
            "Brown",
            plantAnalysisResult.brownPercentage,
            QColor("#895333")
            );

        chart->addSeries(series);

        chart->legend()->setVisible(true);

        chart->legend()->setAlignment(
            Qt::AlignRight
            );

        chart->legend()->setLabelColor(
            QColor("#173E2B")
            );
    }
    else
    {
        QtCharts::QPieSeries *series =
            new QtCharts::QPieSeries();

        series->setHoleSize(0.45);

        series->setPieSize(0.85);

        QtCharts::QPieSlice *slice =
            series->append("No Data", 100);

        slice->setBrush(
            QBrush(QColor("#E3EDE3"))
            );

        slice->setBorderColor(
            QColor("#FFFFFF")
            );

        chart->addSeries(series);

        chart->legend()->setVisible(false);

        chart->setTitle(
            "No Analysis Data"
            );
    }

    QtCharts::QChartView *chartView =
        new QtCharts::QChartView(chart);

    chartView->setRenderHint(
        QPainter::Antialiasing
        );

    chartView->setStyleSheet(
        "background: transparent;"
        "border: none;"
        );

    chartView->setSizePolicy(
        QSizePolicy::Expanding,
        QSizePolicy::Expanding
        );

    chartLayout->addWidget(chartView);
}


void MainWindow::clearPlantAnalysisResults()
{
    plantAnalysisResult =
        PlantAnalysisResult();

    ui->analyzedImageLabel->clear();

    ui->analyzedImageLabel->setText(
        "Analyzed Image"
        );

    ui->greenAreaValueLabel->setText("--");

    ui->yellowAreaValueLabel->setText("--");

    ui->brownAreaValueLabel->setText("--");

    ui->leafAnalysisSummaryValueLabel->setText(
        "No plant image analysis performed yet."
        );

    updateLeafColorChart();
}

void MainWindow::clearPlantImage()
{
    uploadedPlantImage.release();

    uploadedPlantImagePath.clear();

    ui->originalImageLabel->clear();

    ui->originalImageLabel->setText(
        "Original Image"
        );

    clearPlantAnalysisResults();

    ui->analyzeImageButton->setEnabled(false);

    ui->clearImageButton->setEnabled(false);

    ui->uploadImageButton->setEnabled(true);

    updatePlantImageStatus(
        "Waiting for plant image."
        );
}


void MainWindow::updatePlantImageStatus(
    const QString &message,
    bool success
    )
{
    ui->plantImageStatusLabel->setText(
        "Status: " + message
        );

    if (success)
    {
        ui->plantImageStatusLabel->setStyleSheet(
            "color: #246344;"
            "font-size: 12px;"
            "font-weight: bold;"
            "background: transparent;"
            );
    }
    else
    {
        ui->plantImageStatusLabel->setStyleSheet(
            "color: #B83232;"
            "font-size: 12px;"
            "font-weight: bold;"
            "background: transparent;"
            );
    }
}
// =====================================================
// REPORTS AND ANALYTICS
// =====================================================

void MainWindow::setupReports()
{
    ui->reportTopicComboBox->clear();

    ui->reportTopicComboBox->addItems(
        ReportManager::reportTopics()
        );

    ui->reportGreenhouseComboBox->clear();

    ui->reportGreenhouseComboBox->addItems(
        QStringList{
            "All Greenhouses",
            "Greenhouse 1",
            "Greenhouse 2",
            "Greenhouse 3"
        }
        );

    ui->reportSummaryValueLabel->setWordWrap(true);

    ui->reportTableWidget->setEditTriggers(
        QAbstractItemView::NoEditTriggers
        );

    ui->reportTableWidget->setSelectionBehavior(
        QAbstractItemView::SelectRows
        );

    ui->reportTableWidget->setAlternatingRowColors(
        true
        );

    ui->reportTableWidget->verticalHeader()
        ->setVisible(false);

    ui->reportTableWidget->horizontalHeader()
        ->setSectionResizeMode(QHeaderView::Stretch);

    connect(
        ui->generateReportButton,
        &QPushButton::clicked,
        this,
        &MainWindow::generateReport
        );

    connect(
        ui->exportReportButton,
        &QPushButton::clicked,
        this,
        &MainWindow::exportReport
        );

    connect(
        ui->reportTopicComboBox,
        &QComboBox::currentTextChanged,
        this,
        [this](const QString &topic)
        {
            clearReportResults();

            const bool modelReport =
                topic == "Feature Importance" ||
                topic == "Prediction Performance" ||
                topic == "Model Comparison";

            ui->reportGreenhouseComboBox->setEnabled(
                !modelReport
                );
        }
        );

    connect(
        ui->reportGreenhouseComboBox,
        &QComboBox::currentTextChanged,
        this,
        [this](const QString &)
        {
            clearReportResults();
        }
        );

    clearReportResults();
}

// =====================================================
// Generate Report
// =====================================================

void MainWindow::generateReport()
{
    clearReportResults();

    const QString topic =
        ui->reportTopicComboBox->currentText();

    const QString greenhouse =
        ui->reportGreenhouseComboBox->currentText();

    ui->generateReportButton->setEnabled(false);

    updateReportStatus("Generating report...");

    QApplication::setOverrideCursor(
        Qt::WaitCursor
        );

    if (topic == "Feature Importance")
    {
        currentReport =
            generateFeatureImportanceReport();
    }
    else
    {
        currentReport =
            reportManager.generateReport(
                topic,
                greenhouse,
                warehouseMeasurements,
                modelAnalysisResult
                );
    }

    QApplication::restoreOverrideCursor();

    ui->generateReportButton->setEnabled(true);

    if (!currentReport.success)
    {
        updateReportStatus(
            currentReport.errorMessage,
            false
            );

        return;
    }

    displayReportResults();

    ui->exportReportButton->setEnabled(true);
}

// =====================================================
// Display Report Results
// =====================================================

void MainWindow::displayReportResults()
{
    if (!currentReport.success)
    {
        return;
    }

    ui->reportChartTitleLabel->setText(
        currentReport.title
        );

    populateReportTable();

    updateReportChart();

    updateReportStatus(
        currentReport.summary
        );
}

// =====================================================
// Populate Report Table
// =====================================================

void MainWindow::populateReportTable()
{
    QTableWidget *table =
        ui->reportTableWidget;

    table->setSortingEnabled(false);

    table->clear();

    table->setColumnCount(
        currentReport.headers.size()
        );

    table->setHorizontalHeaderLabels(
        currentReport.headers
        );

    table->setRowCount(
        currentReport.rows.size()
        );

    for (int row = 0;
         row < currentReport.rows.size();
         ++row)
    {
        const QStringList &values =
            currentReport.rows[row];

        for (int column = 0;
             column < values.size() &&
             column < table->columnCount();
             ++column)
        {
            QTableWidgetItem *item =
                new QTableWidgetItem(
                    values[column]
                    );

            item->setTextAlignment(
                Qt::AlignCenter
                );

            table->setItem(
                row,
                column,
                item
                );
        }
    }

    table->horizontalHeader()
        ->setSectionResizeMode(
            QHeaderView::Stretch
            );
}

// =====================================================
// Update Report Chart
// =====================================================

void MainWindow::updateReportChart()
{
    QLayout *layout =
        ui->reportChartFrame->layout();

    if (layout == nullptr)
    {
        QVBoxLayout *newLayout =
            new QVBoxLayout(
                ui->reportChartFrame
                );

        newLayout->setContentsMargins(
            0, 0, 0, 0
            );

        newLayout->setSpacing(0);

        layout = newLayout;
    }

    // Remove previous chart.

    while (layout->count() > 0)
    {
        QLayoutItem *item =
            layout->takeAt(0);

        delete item->widget();

        delete item;
    }

    QtCharts::QChart *chart =
        new QtCharts::QChart();

    chart->setBackgroundVisible(false);

    chart->setMargins(
        QMargins(0, 0, 0, 0)
        );

    chart->setAnimationOptions(
        QtCharts::QChart::NoAnimation
        );

    chart->legend()->setVisible(false);

    if (currentReport.success &&
        !currentReport.categories.isEmpty() &&
        !currentReport.seriesValues.isEmpty())
    {
        const QVector<QColor> colors = {
            QColor("#246344"),
            QColor("#75A87B"),
            QColor("#B5A35C"),
            QColor("#B83232")
        };

        double maximumValue = 0.0;
        double minimumValue = 0.0;

        for (const QVector<double> &values :
             currentReport.seriesValues)
        {
            for (double value : values)
            {
                maximumValue =
                    std::max(maximumValue, value);

                minimumValue =
                    std::min(minimumValue, value);
            }
        }

        const bool lineChart =
            currentReport.title ==
            "Soil Moisture After Irrigation";

        // =============================================
        // Line Chart
        // =============================================

        if (lineChart)
        {
            QtCharts::QLineSeries *series =
                new QtCharts::QLineSeries();

            series->setName(
                "Average Soil Moisture"
                );

            QPen pen(QColor("#246344"));

            pen.setWidth(3);

            series->setPen(pen);

            series->setPointsVisible(true);

            const QVector<double> &values =
                currentReport.seriesValues[0];

            for (int i = 0;
                 i < values.size() &&
                 i < currentReport.categories.size();
                 ++i)
            {
                series->append(
                    currentReport.categories[i]
                        .toDouble(),
                    values[i]
                    );
            }

            chart->addSeries(series);

            QtCharts::QValueAxis *axisX =
                new QtCharts::QValueAxis();

            axisX->setTitleText(
                "Minutes After Irrigation"
                );

            axisX->setRange(0, 120);

            axisX->setTickCount(5);

            axisX->setLabelFormat("%.0f");

            QtCharts::QValueAxis *axisY =
                new QtCharts::QValueAxis();

            axisY->setTitleText(
                currentReport.yAxisTitle
                );

            axisY->setRange(0, 100);

            axisY->setTickCount(5);

            axisY->setLabelFormat("%.0f");

            chart->addAxis(
                axisX,
                Qt::AlignBottom
                );

            chart->addAxis(
                axisY,
                Qt::AlignLeft
                );

            series->attachAxis(axisX);

            series->attachAxis(axisY);
        }

        // =============================================
        // Bar Chart
        // =============================================

        else
        {
            QtCharts::QBarSeries *series =
                new QtCharts::QBarSeries();

            for (int i = 0;
                 i < currentReport.seriesValues.size();
                 ++i)
            {
                QtCharts::QBarSet *barSet =
                    new QtCharts::QBarSet(
                        currentReport.seriesNames.value(i)
                        );

                barSet->setColor(
                    colors[i % colors.size()]
                    );

                for (double value :
                     currentReport.seriesValues[i])
                {
                    *barSet << value;
                }

                series->append(barSet);
            }

            series->setBarWidth(0.8);

            chart->addSeries(series);

            QtCharts::QBarCategoryAxis *axisX =
                new QtCharts::QBarCategoryAxis();

            axisX->append(
                currentReport.categories
                );

            if (currentReport.categories.size() > 5)
            {
                axisX->setLabelsAngle(-45);
            }

            QtCharts::QValueAxis *axisY =
                new QtCharts::QValueAxis();

            axisY->setTitleText(
                currentReport.yAxisTitle
                );

            axisY->setLabelFormat("%.0f");

            axisY->setTickCount(5);

            if (currentReport.yAxisTitle.contains("%"))
            {
                axisY->setRange(0, 100);
            }
            else
            {
                axisY->setRange(
                    minimumValue * 1.15,
                    std::max(
                        1.0,
                        maximumValue * 1.15
                        )
                    );
            }

            chart->addAxis(
                axisX,
                Qt::AlignBottom
                );

            chart->addAxis(
                axisY,
                Qt::AlignLeft
                );

            series->attachAxis(axisX);

            series->attachAxis(axisY);

            chart->legend()->setVisible(
                currentReport.seriesNames.size() > 1
                );

            chart->legend()->setAlignment(
                Qt::AlignBottom
                );
        }
    }
    else
    {
        chart->setTitle(
            "No Report Data"
            );
    }

    QtCharts::QChartView *chartView =
        new QtCharts::QChartView(chart);

    chartView->setRenderHint(
        QPainter::Antialiasing
        );

    chartView->setStyleSheet(
        "background: transparent;"
        "border: none;"
        );

    chartView->setSizePolicy(
        QSizePolicy::Expanding,
        QSizePolicy::Expanding
        );

    layout->addWidget(chartView);
}

// =====================================================
// Export Report
// =====================================================

void MainWindow::exportReport()
{
    if (!currentReport.success)
    {
        updateReportStatus(
            "Generate a report first.",
            false
            );

        return;
    }

    QString defaultName =
        currentReport.title.toLower();

    defaultName.replace(" ", "_");

    defaultName += ".csv";

    QString filePath =
        QFileDialog::getSaveFileName(
            this,
            "Export Report",
            defaultName,
            "CSV Files (*.csv)"
            );

    if (filePath.isEmpty())
    {
        return;
    }

    if (!filePath.endsWith(
            ".csv",
            Qt::CaseInsensitive))
    {
        filePath += ".csv";
    }

    QString errorMessage;

    if (!reportManager.exportCsv(
            currentReport,
            filePath,
            &errorMessage))
    {
        updateReportStatus(
            errorMessage,
            false
            );

        return;
    }

    QMessageBox::information(
        this,
        "Report Export",
        "Report exported successfully."
        );
}

// =====================================================
// Clear Report Results
// =====================================================

void MainWindow::clearReportResults()
{
    currentReport = ReportResult();

    ui->reportTableWidget->clear();

    ui->reportTableWidget->setRowCount(0);

    ui->reportTableWidget->setColumnCount(0);

    ui->reportChartTitleLabel->setText(
        "Report Visualization"
        );

    ui->exportReportButton->setEnabled(false);

    updateReportChart();

    updateReportStatus(
        "Select a report topic and generate a report."
        );
}

// =====================================================
// Report Status
// =====================================================

void MainWindow::updateReportStatus(
    const QString &message,
    bool success)
{
    ui->reportSummaryValueLabel->setText(
        message
        );

    ui->reportSummaryValueLabel->setToolTip(
        message
        );

    if (success)
    {
        ui->reportSummaryValueLabel->setStyleSheet(
            "color: #246344;"
            "font-size: 12px;"
            "background: transparent;"
            );
    }
    else
    {
        ui->reportSummaryValueLabel->setStyleSheet(
            "color: #B83232;"
            "font-size: 12px;"
            "font-weight: bold;"
            "background: transparent;"
            );
    }
}
ReportResult MainWindow::generateFeatureImportanceReport()
{
    ReportResult result;

    result.title = "Feature Importance";

    QVector<double> importanceValues;

    if (!modelManager.calculateFeatureImportance(
            kddResult,
            importanceValues))
    {
        result.errorMessage =
            "Run Model Analysis first.";

        return result;
    }

    const QStringList featureNames =
        kddResult.testingDataset.featureNames;

    if (featureNames.size() !=
        importanceValues.size())
    {
        result.errorMessage =
            "Feature count mismatch.";

        return result;
    }

    QVector<QPair<QString, double>> features;

    for (int i = 0;
         i < featureNames.size();
         ++i)
    {
        features.append(
            qMakePair(
                featureNames[i],
                importanceValues[i]
                )
            );
    }

    std::sort(
        features.begin(),
        features.end(),
        [](const QPair<QString, double> &a,
           const QPair<QString, double> &b)
        {
            return a.second > b.second;
        }
        );

    result.headers = QStringList{
        "Rank",
        "Feature",
        "F1-Score Decrease (pp)"
    };

    result.seriesNames = QStringList{
        "Feature Importance"
    };

    result.seriesValues.resize(1);

    result.yAxisTitle =
        "F1-Score Decrease (pp)";

    for (int i = 0;
         i < features.size();
         ++i)
    {
        result.categories.append(
            features[i].first
            );

        result.seriesValues[0].append(
            features[i].second
            );

        result.rows.append(QStringList{
            QString::number(i + 1),
            features[i].first,
            QString::number(
                features[i].second,
                'f',
                2
                )
        });
    }

    if (features.isEmpty())
    {
        result.errorMessage =
            "No feature importance data.";

        return result;
    }

    result.summary = QString(
                         "Permutation feature importance calculated "
                         "using the Decision Tree model. "
                         "Highest observed importance: %1 "
                         "(%2 percentage points). "
                         "Based on the current evaluation dataset."
                         )
                         .arg(features.first().first)
                         .arg(features.first().second, 0, 'f', 2);

    result.success = true;

    return result;
}
