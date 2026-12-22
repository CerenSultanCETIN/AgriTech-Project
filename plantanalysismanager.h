#ifndef PLANTANALYSISMANAGER_H
#define PLANTANALYSISMANAGER_H

#include <QString>
#include <opencv2/core.hpp>

struct PlantAnalysisResult
{
    cv::Mat originalImage;
    cv::Mat analyzedImage;

    int imageWidth = 0;
    int imageHeight = 0;

    int totalPixels = 0;
    int leafPixels = 0;

    int greenPixels = 0;
    int yellowPixels = 0;
    int brownPixels = 0;

    double greenPercentage = 0.0;
    double yellowPercentage = 0.0;
    double brownPercentage = 0.0;

    double leafCoveragePercentage = 0.0;

    QString summary;

    bool success = false;
    QString errorMessage;
};

class PlantAnalysisManager
{
public:
    PlantAnalysisManager() = default;

    bool loadImage(
        const QString &filePath,
        cv::Mat &image,
        QString *errorMessage = nullptr
        ) const;

    bool analyzeImage(
        const cv::Mat &image,
        PlantAnalysisResult &result
        ) const;

private:
    static double calculatePercentage(
        int pixelCount,
        int totalPixelCount
        );

    static QString createSummary(
        const PlantAnalysisResult &result
        );
};

#endif // PLANTANALYSISMANAGER_H
