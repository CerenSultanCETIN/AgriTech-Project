#include "plantanalysismanager.h"

#include <QFile>
#include <QByteArray>
#include <QDebug>

#include <opencv2/imgproc.hpp>
#include <opencv2/imgcodecs.hpp>

#include <vector>

// =====================================================
// Load Image
// =====================================================

bool PlantAnalysisManager::loadImage(
    const QString &filePath,
    cv::Mat &image,
    QString *errorMessage
    ) const
{
    image.release();

    if (errorMessage)
    {
        errorMessage->clear();
    }

    if (filePath.isEmpty())
    {
        if (errorMessage)
        {
            *errorMessage = "Image path is empty.";
        }

        return false;
    }

    QFile file(filePath);

    if (!file.open(QIODevice::ReadOnly))
    {
        if (errorMessage)
        {
            *errorMessage =
                "Unable to open image file.";
        }

        return false;
    }

    const QByteArray imageData =
        file.readAll();

    file.close();

    if (imageData.isEmpty())
    {
        if (errorMessage)
        {
            *errorMessage =
                "Image file is empty.";
        }

        return false;
    }

    try
    {
        const std::vector<unsigned char> buffer(
            imageData.begin(),
            imageData.end()
            );

        image = cv::imdecode(
            buffer,
            cv::IMREAD_COLOR
            );

        if (image.empty())
        {
            if (errorMessage)
            {
                *errorMessage =
                    "Unsupported or invalid image.";
            }

            return false;
        }
    }
    catch (const cv::Exception &exception)
    {
        if (errorMessage)
        {
            *errorMessage =
                QString::fromUtf8(
                    exception.what());
        }

        return false;
    }

    return true;
}

// =====================================================
// Calculate Percentage
// =====================================================

double PlantAnalysisManager::calculatePercentage(
    int pixelCount,
    int totalPixelCount
    )
{
    if (totalPixelCount <= 0)
    {
        return 0.0;
    }

    return 100.0 *
           static_cast<double>(pixelCount) /
           static_cast<double>(totalPixelCount);
}

// =====================================================
// Create Analysis Summary
// =====================================================

QString PlantAnalysisManager::createSummary(
    const PlantAnalysisResult &result
    )
{
    QString assessment;

    if (result.greenPercentage >= 85.0)
    {
        assessment =
            "The detected leaf area is "
            "predominantly green.";
    }
    else if (result.greenPercentage >= 60.0)
    {
        assessment =
            "The detected leaf area contains "
            "visible color variations.";
    }
    else
    {
        assessment =
            "The detected leaf area contains "
            "substantial non-green regions.";
    }

    if (result.yellowPercentage >= 15.0)
    {
        assessment +=
            "\nSignificant yellow regions "
            "were detected.";
    }

    if (result.brownPercentage >= 10.0)
    {
        assessment +=
            "\nSignificant brown regions "
            "were detected.";
    }

    assessment += QString(
                      "\nGreen: %1% | Yellow: %2% | Brown: %3%"
                      )
                      .arg(result.greenPercentage, 0, 'f', 2)
                      .arg(result.yellowPercentage, 0, 'f', 2)
                      .arg(result.brownPercentage, 0, 'f', 2);

    assessment +=
        "\nColor-based assessment only; "
        "not a disease diagnosis.";

    return assessment;
}

// =====================================================
// Analyze Plant Image
// =====================================================

bool PlantAnalysisManager::analyzeImage(
    const cv::Mat &image,
    PlantAnalysisResult &result
    ) const
{
    result = PlantAnalysisResult();

    if (image.empty())
    {
        result.errorMessage =
            "No image available for analysis.";

        return false;
    }

    if (image.type() != CV_8UC3)
    {
        result.errorMessage =
            "Unsupported image format.";

        return false;
    }

    try
    {
        result.originalImage = image.clone();

        result.imageWidth = image.cols;
        result.imageHeight = image.rows;

        result.totalPixels =
            static_cast<int>(image.total());

        // Step 1: Convert BGR image to HSV.

        cv::Mat hsvImage;

        cv::cvtColor(
            image,
            hsvImage,
            cv::COLOR_BGR2HSV
            );

        // Step 2: Detect green regions.

        cv::Mat greenMask;

        cv::inRange(
            hsvImage,
            cv::Scalar(36, 40, 30),
            cv::Scalar(95, 255, 255),
            greenMask
            );

        // Step 3: Detect yellow regions.

        cv::Mat yellowMask;

        cv::inRange(
            hsvImage,
            cv::Scalar(20, 60, 100),
            cv::Scalar(35, 255, 255),
            yellowMask
            );

        // Step 4: Detect brown regions.

        cv::Mat brownMask;
        cv::Mat darkBrownMask;

        cv::inRange(
            hsvImage,
            cv::Scalar(5, 50, 20),
            cv::Scalar(19, 255, 200),
            brownMask
            );

        cv::inRange(
            hsvImage,
            cv::Scalar(0, 40, 15),
            cv::Scalar(19, 255, 99),
            darkBrownMask
            );

        cv::bitwise_or(
            brownMask,
            darkBrownMask,
            brownMask
            );

        // Step 5: Create candidate leaf mask.

        cv::Mat leafMask;

        cv::bitwise_or(
            greenMask,
            yellowMask,
            leafMask
            );

        cv::bitwise_or(
            leafMask,
            brownMask,
            leafMask
            );

        // Step 6: Remove isolated noise.

        const cv::Mat kernel =
            cv::getStructuringElement(
                cv::MORPH_ELLIPSE,
                cv::Size(3, 3)
                );

        cv::morphologyEx(
            leafMask,
            leafMask,
            cv::MORPH_OPEN,
            kernel
            );

        // Restrict color masks to candidate leaf area.

        cv::bitwise_and(
            greenMask,
            leafMask,
            greenMask
            );

        cv::bitwise_and(
            yellowMask,
            leafMask,
            yellowMask
            );

        cv::bitwise_and(
            brownMask,
            leafMask,
            brownMask
            );

        // Step 7: Count pixels.

        result.greenPixels =
            cv::countNonZero(greenMask);

        result.yellowPixels =
            cv::countNonZero(yellowMask);

        result.brownPixels =
            cv::countNonZero(brownMask);

        result.leafPixels =
            result.greenPixels +
            result.yellowPixels +
            result.brownPixels;

        if (result.leafPixels == 0)
        {
            result.errorMessage =
                "No suitable leaf color "
                "regions detected.";

            return false;
        }

        // Step 8: Calculate color percentages.

        result.greenPercentage =
            calculatePercentage(
                result.greenPixels,
                result.leafPixels
                );

        result.yellowPercentage =
            calculatePercentage(
                result.yellowPixels,
                result.leafPixels
                );

        result.brownPercentage =
            calculatePercentage(
                result.brownPixels,
                result.leafPixels
                );

        result.leafCoveragePercentage =
            calculatePercentage(
                result.leafPixels,
                result.totalPixels
                );

        // Step 9: Create analyzed image.

        cv::Mat colorOverlay(
            image.size(),
            CV_8UC3,
            cv::Scalar(0, 0, 0)
            );

        // OpenCV color order: BGR.

        colorOverlay.setTo(
            cv::Scalar(60, 180, 60),
            greenMask
            );

        colorOverlay.setTo(
            cv::Scalar(0, 220, 255),
            yellowMask
            );

        colorOverlay.setTo(
            cv::Scalar(40, 85, 150),
            brownMask
            );

        cv::Mat blendedImage;

        cv::addWeighted(
            image,
            0.40,
            colorOverlay,
            0.60,
            0.0,
            blendedImage
            );

        // Preserve original background.

        result.analyzedImage =
            image.clone();

        blendedImage.copyTo(
            result.analyzedImage,
            leafMask
            );

        // Step 10: Generate analysis summary.

        result.summary =
            createSummary(result);

        result.success = true;

        // Console output.

        qInfo().noquote()
            << "\n========================================";

        qInfo().noquote()
            << "       AGRITECH PLANT ANALYSIS";

        qInfo().noquote()
            << "========================================";

        qInfo().noquote()
            << "Image width :"
            << result.imageWidth;

        qInfo().noquote()
            << "Image height:"
            << result.imageHeight;

        qInfo().noquote()
            << "Total pixels:"
            << result.totalPixels;

        qInfo().noquote()
            << "Leaf color pixels:"
            << result.leafPixels;

        qInfo().noquote()
            << "----------------------------------------";

        qInfo().noquote()
            << "Green area :"
            << QString::number(
                   result.greenPercentage,
                   'f', 2) + "%";

        qInfo().noquote()
            << "Yellow area:"
            << QString::number(
                   result.yellowPercentage,
                   'f', 2) + "%";

        qInfo().noquote()
            << "Brown area :"
            << QString::number(
                   result.brownPercentage,
                   'f', 2) + "%";

        qInfo().noquote()
            << "Leaf color coverage:"
            << QString::number(
                   result.leafCoveragePercentage,
                   'f', 2) + "%";

        qInfo().noquote()
            << "----------------------------------------";

        qInfo().noquote()
            << result.summary;

        qInfo().noquote()
            << "Plant analysis: COMPLETED";

        qInfo().noquote()
            << "========================================\n";

        return true;
    }
    catch (const cv::Exception &exception)
    {
        result.success = false;

        result.errorMessage =
            QString::fromUtf8(
                exception.what());

        return false;
    }
}
