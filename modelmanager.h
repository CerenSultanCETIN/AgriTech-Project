#ifndef MODELMANAGER_H
#define MODELMANAGER_H

#include <QString>
#include <QVector>

#include <opencv2/core.hpp>
#include <opencv2/ml.hpp>

#include "kddmanager.h"

enum class ModelType
{
    DecisionTree,
    KNN,
    SVM
};

struct ConfusionMatrix
{
    int truePositive = 0;
    int trueNegative = 0;
    int falsePositive = 0;
    int falseNegative = 0;
};

struct ModelMetrics
{
    double accuracy = 0.0;
    double precision = 0.0;
    double recall = 0.0;
    double f1Score = 0.0;

    ConfusionMatrix confusionMatrix;
};

struct ModelSettings
{
    int randomSeed = 42;

    int decisionTreeMaxDepth = 10;
    int decisionTreeMinSampleCount = 10;

    int knnK = 5;

    double svmC = 1.0;
    double svmGamma = 0.0625;

    int svmMaxIterations = 10000;
    double svmEpsilon = 1e-6;
};

struct ModelResult
{
    ModelType modelType = ModelType::DecisionTree;

    QString modelName;

    ModelMetrics metrics;

    int trainingRecords = 0;
    int testingRecords = 0;

    double trainingTimeMs = 0.0;
    double predictionTimeMs = 0.0;

    bool success = false;

    QString errorMessage;
};

struct ModelSelectionResult
{
    ModelType modelType = ModelType::DecisionTree;

    QString modelName;

    ModelMetrics metrics;

    bool success = false;

    QString errorMessage;
};

struct ModelAnalysisResult
{
    ModelResult decisionTreeResult;

    ModelResult knnResult;

    ModelResult svmResult;

    ModelSelectionResult bestModel;

    bool success = false;

    QString errorMessage;
};

// Risk Prediction Result
struct PredictionResult
{
    ModelType modelType = ModelType::DecisionTree;

    QString modelName;

    QString plantType;

    int predictedClass = -1;

    QString predictedRisk;

    QString riskAssessment;

    double predictionTimeMs = 0.0;

    bool success = false;

    QString errorMessage;
};

class ModelManager
{
public:

    ModelManager();

    static QString modelName(
        ModelType modelType
        );

    void reset();

    bool isModelTrained(
        ModelType modelType
        ) const;

    static bool calculateMetrics(
        const cv::Mat &actualLabels,
        const cv::Mat &predictedLabels,
        ModelMetrics &metrics,
        QString *errorMessage = nullptr
        );

    bool trainDecisionTree(
        const KDDResult &kddResult,
        const ModelSettings &settings,
        ModelResult &result
        );

    bool trainKNN(
        const KDDResult &kddResult,
        const ModelSettings &settings,
        ModelResult &result
        );

    bool trainSVM(
        const KDDResult &kddResult,
        const ModelSettings &settings,
        ModelResult &result
        );

    bool trainAllModels(
        const KDDResult &kddResult,
        const ModelSettings &settings,
        ModelAnalysisResult &result
        );

    bool selectBestModel(
        ModelAnalysisResult &result
        ) const;

    // Risk Prediction
    bool predictRisk(
        const Measurement &measurement,
        const KDDResult &kddResult,
        const ModelAnalysisResult &analysisResult,
        PredictionResult &result
        ) const;

    bool calculateFeatureImportance(
        const KDDResult &kddResult,
        QVector<double> &importanceValues
        ) const;

private:

    cv::Ptr<cv::ml::DTrees> decisionTreeModel;

    cv::Ptr<cv::ml::KNearest> knnModel;

    cv::Ptr<cv::ml::SVM> svmModel;

    static double safeDivide(
        double numerator,
        double denominator
        );

    static bool validateModelDataset(
        const cv::Mat &features,
        const cv::Mat &labels,
        QString *errorMessage = nullptr
        );

    static bool isBetterModel(
        const ModelResult &candidate,
        const ModelResult &currentBest
        );
};

#endif // MODELMANAGER_H
