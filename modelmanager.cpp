#include "modelmanager.h"

#include <cmath>
#include <QElapsedTimer>
#include <QStringList>
#include <QDebug>
#include <algorithm>
#include <random>
#include <vector>
#include <numeric>

ModelManager::ModelManager()
{
}

QString ModelManager::modelName(
    ModelType modelType)
{
    switch (modelType)
    {
    case ModelType::DecisionTree:
        return "Decision Tree";

    case ModelType::KNN:
        return "k-Nearest Neighbors";

    case ModelType::SVM:
        return "Support Vector Machine";

    default:
        return "Unknown Model";
    }
}

void ModelManager::reset()
{
    decisionTreeModel.release();

    knnModel.release();

    svmModel.release();
}

bool ModelManager::isModelTrained(
    ModelType modelType) const
{
    switch (modelType)
    {
    case ModelType::DecisionTree:

        return !decisionTreeModel.empty() &&
               decisionTreeModel->isTrained();

    case ModelType::KNN:

        return !knnModel.empty() &&
               knnModel->isTrained();

    case ModelType::SVM:

        return !svmModel.empty() &&
               svmModel->isTrained();

    default:

        return false;
    }
}

double ModelManager::safeDivide(
    double numerator,
    double denominator)
{
    if (denominator == 0.0)
    {
        return 0.0;
    }

    return numerator / denominator;
}

bool ModelManager::calculateMetrics(
    const cv::Mat &actualLabels,
    const cv::Mat &predictedLabels,
    ModelMetrics &metrics,
    QString *errorMessage)
{
    metrics = ModelMetrics();

    if (errorMessage)
    {
        errorMessage->clear();
    }

    auto fail = [&](const QString &message)
    {
        metrics = ModelMetrics();

        if (errorMessage)
        {
            *errorMessage = message;
        }

        return false;
    };

    // Step 1: Validate input matrices
    if (actualLabels.empty() ||
        predictedLabels.empty())
    {
        return fail(
            "Actual or predicted label matrix is empty."
            );
    }

    if (actualLabels.dims != 2 ||
        predictedLabels.dims != 2)
    {
        return fail(
            "Invalid label matrix dimensions."
            );
    }

    if (actualLabels.cols != 1 ||
        predictedLabels.cols != 1)
    {
        return fail(
            "Label matrices must contain one column."
            );
    }

    if (actualLabels.rows != predictedLabels.rows)
    {
        return fail(
            "Actual and predicted label counts do not match."
            );
    }

    // Step 2: Validate matrix data types
    if (actualLabels.type() != CV_32S)
    {
        return fail(
            "Actual labels must use CV_32S."
            );
    }

    if (predictedLabels.type() != CV_32S &&
        predictedLabels.type() != CV_32F)
    {
        return fail(
            "Predicted labels must use CV_32S or CV_32F."
            );
    }

    ConfusionMatrix matrix;

    // Step 3: Compare actual and predicted labels
    for (int row = 0;
         row < actualLabels.rows;
         ++row)
    {
        const int actual =
            actualLabels.at<int>(row, 0);

        if (actual != 0 && actual != 1)
        {
            return fail(
                QString("Invalid actual label at row %1.")
                    .arg(row)
                );
        }

        double predictedValue = 0.0;

        if (predictedLabels.type() == CV_32F)
        {
            predictedValue =
                predictedLabels.at<float>(row, 0);
        }
        else
        {
            predictedValue =
                predictedLabels.at<int>(row, 0);
        }

        if (!std::isfinite(predictedValue) ||
            (predictedValue != 0.0 &&
             predictedValue != 1.0))
        {
            return fail(
                QString("Invalid predicted label at row %1.")
                    .arg(row)
                );
        }

        const int predicted =
            static_cast<int>(predictedValue);

        // True Positive
        if (actual == 1 && predicted == 1)
        {
            matrix.truePositive++;
        }

        // True Negative
        else if (actual == 0 && predicted == 0)
        {
            matrix.trueNegative++;
        }

        // False Positive
        else if (actual == 0 && predicted == 1)
        {
            matrix.falsePositive++;
        }

        // False Negative
        else if (actual == 1 && predicted == 0)
        {
            matrix.falseNegative++;
        }
    }

    // Step 4: Validate confusion matrix
    const int totalRecords =
        matrix.truePositive +
        matrix.trueNegative +
        matrix.falsePositive +
        matrix.falseNegative;

    if (totalRecords != actualLabels.rows)
    {
        return fail(
            "Confusion matrix record count mismatch."
            );
    }

    const double tp = matrix.truePositive;
    const double tn = matrix.trueNegative;
    const double fp = matrix.falsePositive;
    const double fn = matrix.falseNegative;

    // Step 5: Calculate Accuracy
    metrics.accuracy =
        safeDivide(
            tp + tn,
            tp + tn + fp + fn
            );

    // Step 6: Calculate Precision
    metrics.precision =
        safeDivide(
            tp,
            tp + fp
            );

    // Step 7: Calculate Recall
    metrics.recall =
        safeDivide(
            tp,
            tp + fn
            );

    // Step 8: Calculate F1-Score
    metrics.f1Score =
        safeDivide(
            2.0 * tp,
            2.0 * tp + fp + fn
            );

    // Step 9: Store confusion matrix
    metrics.confusionMatrix = matrix;

    return true;
}
bool ModelManager::validateModelDataset(
    const cv::Mat &features,
    const cv::Mat &labels,
    QString *errorMessage)
{
    if (errorMessage)
    {
        errorMessage->clear();
    }

    auto fail = [&](const QString &message)
    {
        if (errorMessage)
        {
            *errorMessage = message;
        }

        return false;
    };

    // Validate matrix availability
    if (features.empty() ||
        labels.empty())
    {
        return fail(
            "Feature or label matrix is empty."
            );
    }

    // Validate matrix dimensions
    if (features.dims != 2 ||
        labels.dims != 2)
    {
        return fail(
            "Invalid dataset dimensions."
            );
    }

    // Validate matrix types
    if (features.type() != CV_32F ||
        labels.type() != CV_32S)
    {
        return fail(
            "Invalid dataset matrix types."
            );
    }

    // Validate feature count
    if (features.cols !=
        KDDManager::featureCount())
    {
        return fail(
            "Invalid feature count."
            );
    }

    // Validate label matrix
    if (labels.cols != 1 ||
        features.rows != labels.rows)
    {
        return fail(
            "Feature and label count mismatch."
            );
    }

    int healthyCount = 0;
    int atRiskCount = 0;

    // Validate every dataset record
    for (int row = 0;
         row < features.rows;
         ++row)
    {
        const int label =
            labels.at<int>(row, 0);

        if (label == 0)
        {
            healthyCount++;
        }
        else if (label == 1)
        {
            atRiskCount++;
        }
        else
        {
            return fail(
                QString("Invalid label at row %1.")
                    .arg(row)
                );
        }

        for (int col = 0;
             col < features.cols;
             ++col)
        {
            const float value =
                features.at<float>(row, col);

            if (!std::isfinite(value))
            {
                return fail(
                    QString("Invalid feature at "
                            "row %1, column %2.")
                        .arg(row)
                        .arg(col)
                    );
            }
        }
    }

    // Both classes must be available
    if (healthyCount == 0 ||
        atRiskCount == 0)
    {
        return fail(
            "Dataset must contain both classes."
            );
    }

    return true;
}
bool ModelManager::trainDecisionTree(
    const KDDResult &kddResult,
    const ModelSettings &settings,
    ModelResult &result)
{
    // Step 1: Initialize result
    result = ModelResult();

    result.modelType =
        ModelType::DecisionTree;

    result.modelName =
        modelName(ModelType::DecisionTree);

    decisionTreeModel.release();

    auto fail = [&](const QString &message)
    {
        result.success = false;
        result.errorMessage = message;

        decisionTreeModel.release();

        return false;
    };

    // Step 2: Validate KDD result
    if (!kddResult.success)
    {
        return fail(
            "KDD dataset is not ready."
            );
    }

    // Step 3: Select original features
    const cv::Mat &trainingFeatures =
        kddResult.trainingDataset.features;

    const cv::Mat &trainingLabels =
        kddResult.trainingDataset.labels;

    const cv::Mat &testingFeatures =
        kddResult.testingDataset.features;

    const cv::Mat &testingLabels =
        kddResult.testingDataset.labels;

    QString errorMessage;

    // Step 4: Validate training dataset
    if (!validateModelDataset(
            trainingFeatures,
            trainingLabels,
            &errorMessage))
    {
        return fail(
            "Training dataset error: " +
            errorMessage
            );
    }

    // Step 5: Validate testing dataset
    if (!validateModelDataset(
            testingFeatures,
            testingLabels,
            &errorMessage))
    {
        return fail(
            "Testing dataset error: " +
            errorMessage
            );
    }

    // Step 6: Validate model settings
    if (settings.decisionTreeMaxDepth <= 0 ||
        settings.decisionTreeMinSampleCount <= 0 ||
        settings.decisionTreeMinSampleCount >
            trainingFeatures.rows)
    {
        return fail(
            "Invalid Decision Tree settings."
            );
    }

    result.trainingRecords =
        trainingFeatures.rows;

    result.testingRecords =
        testingFeatures.rows;

    try
    {
        // Step 7: Set random seed
        cv::setRNGSeed(
            settings.randomSeed
            );

        // Step 8: Create Decision Tree model
        decisionTreeModel =
            cv::ml::DTrees::create();

        // Step 9: Configure model
        decisionTreeModel->setMaxDepth(
            settings.decisionTreeMaxDepth
            );

        decisionTreeModel->setMinSampleCount(
            settings.decisionTreeMinSampleCount
            );

        decisionTreeModel->setMaxCategories(2);

        decisionTreeModel->setCVFolds(0);

        decisionTreeModel->setUseSurrogates(false);

        // Step 10: Define variable types
        cv::Mat variableTypes(
            1,
            trainingFeatures.cols + 1,
            CV_8U,
            cv::Scalar(cv::ml::VAR_ORDERED)
            );

        // Binary and one-hot encoded features
        for (int col = 0;
             col < trainingFeatures.cols;
             ++col)
        {
            if (col == 6 || col >= 8)
            {
                variableTypes.at<uchar>(0, col) =
                    cv::ml::VAR_CATEGORICAL;
            }
        }

        // Target variable is categorical
        variableTypes.at<uchar>(
            0,
            trainingFeatures.cols
            ) = cv::ml::VAR_CATEGORICAL;

        // Step 11: Create training data
        cv::Ptr<cv::ml::TrainData> trainingData =
            cv::ml::TrainData::create(
                trainingFeatures,
                cv::ml::ROW_SAMPLE,
                trainingLabels,
                cv::noArray(),
                cv::noArray(),
                cv::noArray(),
                variableTypes
                );

        QElapsedTimer timer;

        // Step 12: Train model
        timer.start();

        const bool trainingSuccessful =
            decisionTreeModel->train(
                trainingData
                );

        result.trainingTimeMs =
            static_cast<double>(
                timer.nsecsElapsed()
                ) / 1000000.0;

        if (!trainingSuccessful ||
            !decisionTreeModel->isTrained())
        {
            return fail(
                "Decision Tree training failed."
                );
        }

        // Step 13: Predict testing dataset
        cv::Mat predictedLabels;

        timer.restart();

        decisionTreeModel->predict(
            testingFeatures,
            predictedLabels
            );

        result.predictionTimeMs =
            static_cast<double>(
                timer.nsecsElapsed()
                ) / 1000000.0;

        // Step 14: Calculate performance metrics
        if (!calculateMetrics(
                testingLabels,
                predictedLabels,
                result.metrics,
                &errorMessage))
        {
            return fail(
                "Decision Tree evaluation failed: " +
                errorMessage
                );
        }

        // Step 15: Complete model result
        result.success = true;
        result.errorMessage.clear();

        return true;
    }
    catch (const cv::Exception &exception)
    {
        return fail(
            QString("OpenCV Decision Tree error: %1")
                .arg(
                    QString::fromUtf8(
                        exception.what()
                        )
                    )
            );
    }
}

bool ModelManager::trainKNN(
    const KDDResult &kddResult,
    const ModelSettings &settings,
    ModelResult &result)
{
    // Step 1: Initialize result
    result = ModelResult();

    result.modelType =
        ModelType::KNN;

    result.modelName =
        modelName(ModelType::KNN);

    knnModel.release();

    auto fail = [&](const QString &message)
    {
        result.success = false;
        result.errorMessage = message;

        knnModel.release();

        return false;
    };

    // Step 2: Validate KDD result
    if (!kddResult.success)
    {
        return fail(
            "KDD dataset is not ready."
            );
    }

    // Step 3: Select normalized features
    const cv::Mat &trainingFeatures =
        kddResult.normalizedTrainingFeatures;

    const cv::Mat &trainingLabels =
        kddResult.trainingDataset.labels;

    const cv::Mat &testingFeatures =
        kddResult.normalizedTestingFeatures;

    const cv::Mat &testingLabels =
        kddResult.testingDataset.labels;

    QString errorMessage;

    // Step 4: Validate training dataset
    if (!validateModelDataset(
            trainingFeatures,
            trainingLabels,
            &errorMessage))
    {
        return fail(
            "Training dataset error: " +
            errorMessage
            );
    }

    // Step 5: Validate testing dataset
    if (!validateModelDataset(
            testingFeatures,
            testingLabels,
            &errorMessage))
    {
        return fail(
            "Testing dataset error: " +
            errorMessage
            );
    }

    // Step 6: Validate K parameter
    if (settings.knnK <= 0 ||
        settings.knnK > trainingFeatures.rows ||
        settings.knnK % 2 == 0)
    {
        return fail(
            "Invalid kNN K value."
            );
    }

    result.trainingRecords =
        trainingFeatures.rows;

    result.testingRecords =
        testingFeatures.rows;

    try
    {
        // Step 7: Create kNN model
        knnModel =
            cv::ml::KNearest::create();

        // Step 8: Configure model
        knnModel->setDefaultK(
            settings.knnK
            );

        knnModel->setIsClassifier(
            true
            );

        knnModel->setAlgorithmType(
            cv::ml::KNearest::BRUTE_FORCE
            );

        // Step 9: Convert training labels
        cv::Mat floatTrainingLabels;

        trainingLabels.convertTo(
            floatTrainingLabels,
            CV_32F
            );

        QElapsedTimer timer;

        // Step 10: Train model
        timer.start();

        const bool trainingSuccessful =
            knnModel->train(
                trainingFeatures,
                cv::ml::ROW_SAMPLE,
                floatTrainingLabels
                );

        result.trainingTimeMs =
            static_cast<double>(
                timer.nsecsElapsed()
                ) / 1000000.0;

        if (!trainingSuccessful ||
            !knnModel->isTrained())
        {
            return fail(
                "kNN training failed."
                );
        }

        // Step 11: Predict testing dataset
        cv::Mat predictedLabels;

        timer.restart();

        knnModel->findNearest(
            testingFeatures,
            settings.knnK,
            predictedLabels
            );

        result.predictionTimeMs =
            static_cast<double>(
                timer.nsecsElapsed()
                ) / 1000000.0;

        // Step 12: Calculate performance metrics
        if (!calculateMetrics(
                testingLabels,
                predictedLabels,
                result.metrics,
                &errorMessage))
        {
            return fail(
                "kNN evaluation failed: " +
                errorMessage
                );
        }

        // Step 13: Complete model result
        result.success = true;

        result.errorMessage.clear();

        return true;
    }
    catch (const cv::Exception &exception)
    {
        return fail(
            QString("OpenCV kNN error: %1")
                .arg(
                    QString::fromUtf8(
                        exception.what()
                        )
                    )
            );
    }
}
bool ModelManager::trainSVM(
    const KDDResult &kddResult,
    const ModelSettings &settings,
    ModelResult &result)
{
    // Step 1: Initialize result
    result = ModelResult();

    result.modelType =
        ModelType::SVM;

    result.modelName =
        modelName(ModelType::SVM);

    svmModel.release();

    auto fail = [&](const QString &message)
    {
        result.success = false;
        result.errorMessage = message;

        svmModel.release();

        return false;
    };

    // Step 2: Validate KDD result
    if (!kddResult.success)
    {
        return fail(
            "KDD dataset is not ready."
            );
    }

    // Step 3: Select normalized features
    const cv::Mat &trainingFeatures =
        kddResult.normalizedTrainingFeatures;

    const cv::Mat &trainingLabels =
        kddResult.trainingDataset.labels;

    const cv::Mat &testingFeatures =
        kddResult.normalizedTestingFeatures;

    const cv::Mat &testingLabels =
        kddResult.testingDataset.labels;

    QString errorMessage;

    // Step 4: Validate training dataset
    if (!validateModelDataset(
            trainingFeatures,
            trainingLabels,
            &errorMessage))
    {
        return fail(
            "Training dataset error: " +
            errorMessage
            );
    }

    // Step 5: Validate testing dataset
    if (!validateModelDataset(
            testingFeatures,
            testingLabels,
            &errorMessage))
    {
        return fail(
            "Testing dataset error: " +
            errorMessage
            );
    }

    // Step 6: Validate SVM settings
    if (!std::isfinite(settings.svmC) ||
        !std::isfinite(settings.svmGamma) ||
        !std::isfinite(settings.svmEpsilon) ||
        settings.svmC <= 0.0 ||
        settings.svmGamma <= 0.0 ||
        settings.svmMaxIterations <= 0 ||
        settings.svmEpsilon <= 0.0)
    {
        return fail(
            "Invalid SVM settings."
            );
    }

    result.trainingRecords =
        trainingFeatures.rows;

    result.testingRecords =
        testingFeatures.rows;

    try
    {
        // Step 7: Set random seed
        cv::setRNGSeed(
            settings.randomSeed
            );

        // Step 8: Create SVM model
        svmModel =
            cv::ml::SVM::create();

        // Step 9: Configure classification type
        svmModel->setType(
            cv::ml::SVM::C_SVC
            );

        // Step 10: Configure kernel
        svmModel->setKernel(
            cv::ml::SVM::RBF
            );

        // Step 11: Configure hyperparameters
        svmModel->setC(
            settings.svmC
            );

        svmModel->setGamma(
            settings.svmGamma
            );

        // Step 12: Configure termination criteria
        svmModel->setTermCriteria(
            cv::TermCriteria(
                cv::TermCriteria::MAX_ITER |
                    cv::TermCriteria::EPS,
                settings.svmMaxIterations,
                settings.svmEpsilon
                )
            );

        QElapsedTimer timer;

        // Step 13: Train model
        timer.start();

        const bool trainingSuccessful =
            svmModel->train(
                trainingFeatures,
                cv::ml::ROW_SAMPLE,
                trainingLabels
                );

        result.trainingTimeMs =
            static_cast<double>(
                timer.nsecsElapsed()
                ) / 1000000.0;

        if (!trainingSuccessful ||
            !svmModel->isTrained())
        {
            return fail(
                "SVM training failed."
                );
        }

        // Step 14: Predict testing dataset
        cv::Mat predictedLabels;

        timer.restart();

        svmModel->predict(
            testingFeatures,
            predictedLabels
            );

        result.predictionTimeMs =
            static_cast<double>(
                timer.nsecsElapsed()
                ) / 1000000.0;

        // Step 15: Calculate performance metrics
        if (!calculateMetrics(
                testingLabels,
                predictedLabels,
                result.metrics,
                &errorMessage))
        {
            return fail(
                "SVM evaluation failed: " +
                errorMessage
                );
        }

        // Step 16: Complete model result
        result.success = true;

        result.errorMessage.clear();

        return true;
    }
    catch (const cv::Exception &exception)
    {
        return fail(
            QString("OpenCV SVM error: %1")
                .arg(
                    QString::fromUtf8(
                        exception.what()
                        )
                    )
            );
    }
}
bool ModelManager::trainAllModels(
    const KDDResult &kddResult,
    const ModelSettings &settings,
    ModelAnalysisResult &result)
{
    // Step 1: Initialize analysis result
    result = ModelAnalysisResult();

    // Step 2: Release previously trained models
    reset();

    // Step 3: Validate KDD result
    if (!kddResult.success)
    {
        result.errorMessage =
            "KDD dataset is not ready.";

        return false;
    }

    // Step 4: Train Decision Tree
    const bool decisionTreeSuccessful =
        trainDecisionTree(
            kddResult,
            settings,
            result.decisionTreeResult
            );

    // Step 5: Train kNN
    const bool knnSuccessful =
        trainKNN(
            kddResult,
            settings,
            result.knnResult
            );

    // Step 6: Train SVM
    const bool svmSuccessful =
        trainSVM(
            kddResult,
            settings,
            result.svmResult
            );

    // Step 7: Evaluate overall result
    if (!decisionTreeSuccessful ||
        !knnSuccessful ||
        !svmSuccessful)
    {
        QStringList errors;

        if (!decisionTreeSuccessful)
        {
            errors.append(
                "Decision Tree: " +
                result.decisionTreeResult.errorMessage
                );
        }

        if (!knnSuccessful)
        {
            errors.append(
                "kNN: " +
                result.knnResult.errorMessage
                );
        }

        if (!svmSuccessful)
        {
            errors.append(
                "SVM: " +
                result.svmResult.errorMessage
                );
        }

        result.errorMessage =
            errors.join("\n");

        result.success = false;

        // Prevent use of partially completed analysis
        reset();

        return false;
    }

    // Step 8: Complete analysis
    result.success = true;

    result.errorMessage.clear();

    return true;
}

bool ModelManager::isBetterModel(
    const ModelResult &candidate,
    const ModelResult &currentBest)
{
    const double epsilon = 1e-9;

    // Primary criterion: F1-Score
    const double f1Difference =
        candidate.metrics.f1Score -
        currentBest.metrics.f1Score;

    if (std::abs(f1Difference) > epsilon)
    {
        return f1Difference > 0.0;
    }

    // Secondary criterion: Recall
    const double recallDifference =
        candidate.metrics.recall -
        currentBest.metrics.recall;

    if (std::abs(recallDifference) > epsilon)
    {
        return recallDifference > 0.0;
    }

    // Third criterion: Accuracy
    const double accuracyDifference =
        candidate.metrics.accuracy -
        currentBest.metrics.accuracy;

    if (std::abs(accuracyDifference) > epsilon)
    {
        return accuracyDifference > 0.0;
    }

    return false;
}

bool ModelManager::selectBestModel(
    ModelAnalysisResult &result) const
{
    // Clear previous selection
    result.bestModel =
        ModelSelectionResult();

    auto fail = [&](const QString &message)
    {
        result.bestModel.success = false;

        result.bestModel.errorMessage = message;

        return false;
    };

    // Check analysis status
    if (!result.success)
    {
        return fail(
            "Model analysis has not been completed."
            );
    }

    // Collect model results
    const QVector<const ModelResult *> models =
        {
            &result.decisionTreeResult,
            &result.knnResult,
            &result.svmResult
        };

    const ModelResult *bestModel = nullptr;

    // Compare available models
    for (const ModelResult *model : models)
    {
        if (model == nullptr)
        {
            continue;
        }

        if (!model->success)
        {
            continue;
        }

        if (!isModelTrained(model->modelType))
        {
            continue;
        }

        if (!std::isfinite(model->metrics.f1Score) ||
            !std::isfinite(model->metrics.recall) ||
            !std::isfinite(model->metrics.accuracy))
        {
            continue;
        }

        if (bestModel == nullptr ||
            isBetterModel(*model, *bestModel))
        {
            bestModel = model;
        }
    }

    // Check selection result
    if (bestModel == nullptr)
    {
        return fail(
            "No valid trained model is available."
            );
    }

    // Store selected model information
    result.bestModel.modelType =
        bestModel->modelType;

    result.bestModel.modelName =
        bestModel->modelName;

    result.bestModel.metrics =
        bestModel->metrics;

    result.bestModel.success = true;

    result.bestModel.errorMessage.clear();

    // Print selection results
    qInfo().noquote()
        << "\n========== MODEL SELECTION ==========";

    qInfo().noquote()
        << "Selection Criterion: F1-Score";

    qInfo().noquote()
        << "Selected Model:"
        << result.bestModel.modelName;

    qInfo().noquote()
        << "Accuracy:"
        << QString::number(
               result.bestModel.metrics.accuracy * 100.0,
               'f',
               2
               ) + "%";

    qInfo().noquote()
        << "Precision:"
        << QString::number(
               result.bestModel.metrics.precision * 100.0,
               'f',
               2
               ) + "%";

    qInfo().noquote()
        << "Recall:"
        << QString::number(
               result.bestModel.metrics.recall * 100.0,
               'f',
               2
               ) + "%";

    qInfo().noquote()
        << "F1-Score:"
        << QString::number(
               result.bestModel.metrics.f1Score * 100.0,
               'f',
               2
               ) + "%";

    qInfo().noquote()
        << "Model Selection: SUCCESS";

    qInfo().noquote()
        << "=====================================\n";

    return true;
}
bool ModelManager::predictRisk(
    const Measurement &measurement,
    const KDDResult &kddResult,
    const ModelAnalysisResult &analysisResult,
    PredictionResult &result) const
{
    // Clear previous prediction result
    result = PredictionResult();

    auto fail = [&](const QString &message)
    {
        result.success = false;

        result.errorMessage = message;

        return false;
    };

    // Step 1: Check KDD status
    if (!kddResult.success)
    {
        return fail(
            "KDD dataset is not ready."
            );
    }

    // Step 2: Check model analysis status
    if (!analysisResult.success)
    {
        return fail(
            "Run model analysis before prediction."
            );
    }

    // Step 3: Check model selection status
    if (!analysisResult.bestModel.success)
    {
        return fail(
            "No prediction model has been selected."
            );
    }

    // Step 4: Get selected model information
    const ModelType selectedModel =
        analysisResult.bestModel.modelType;

    result.modelType = selectedModel;

    result.modelName =
        modelName(selectedModel);

    result.plantType =
        measurement.plantType;

    // Step 5: Check trained model
    if (!isModelTrained(selectedModel))
    {
        return fail(
            "Selected prediction model is not trained."
            );
    }

    try
    {
        // Step 6: Extract input features
        cv::Mat rawFeatures;

        const bool extractionSuccessful =
            KDDManager::extractFeatures(
                measurement,
                rawFeatures
                );

        if (!extractionSuccessful)
        {
            return fail(
                "Invalid environmental measurements."
                );
        }

        // Step 7: Validate feature matrix
        if (rawFeatures.empty() ||
            rawFeatures.rows != 1 ||
            rawFeatures.cols != KDDManager::featureCount() ||
            rawFeatures.type() != CV_32F)
        {
            return fail(
                "Invalid prediction feature matrix."
                );
        }

        // Step 8: Prepare model input
        cv::Mat predictionFeatures;

        if (selectedModel == ModelType::DecisionTree)
        {
            // Decision Tree uses raw features
            predictionFeatures = rawFeatures;
        }
        else
        {
            // kNN and SVM use normalized features
            KDDManager kddManager;

            QString normalizationError;

            const bool normalizationSuccessful =
                kddManager.normalizeFeatures(
                    rawFeatures,
                    kddResult.normalization,
                    predictionFeatures,
                    &normalizationError
                    );

            if (!normalizationSuccessful)
            {
                return fail(
                    "Prediction normalization failed: " +
                    normalizationError
                    );
            }
        }

        // Step 9: Perform prediction
        float predictedValue = -1.0f;

        QElapsedTimer timer;

        timer.start();

        switch (selectedModel)
        {
        case ModelType::DecisionTree:
        {
            predictedValue =
                decisionTreeModel->predict(
                    predictionFeatures
                    );

            break;
        }

        case ModelType::KNN:
        {
            cv::Mat predictedLabels;

            predictedValue =
                knnModel->findNearest(
                    predictionFeatures,
                    knnModel->getDefaultK(),
                    predictedLabels
                    );

            break;
        }

        case ModelType::SVM:
        {
            predictedValue =
                svmModel->predict(
                    predictionFeatures
                    );

            break;
        }

        default:
        {
            return fail(
                "Unsupported prediction model."
                );
        }
        }

        result.predictionTimeMs =
            static_cast<double>(
                timer.nsecsElapsed()
                ) / 1000000.0;

        // Step 10: Validate predicted class
        if (!std::isfinite(predictedValue) ||
            (predictedValue != 0.0f &&
             predictedValue != 1.0f))
        {
            return fail(
                "Invalid predicted class."
                );
        }

        result.predictedClass =
            static_cast<int>(predictedValue);

        // Step 11: Interpret prediction
        if (result.predictedClass == 0)
        {
            result.predictedRisk =
                "Healthy";

            result.riskAssessment =
                QString(
                    "Plant Type: %1\n"
                    "Environmental conditions are "
                    "classified as Healthy."
                    ).arg(measurement.plantType);
        }
        else
        {
            result.predictedRisk =
                "At Risk";

            result.riskAssessment =
                QString(
                    "Plant Type: %1\n"
                    "Environmental conditions indicate "
                    "potential plant health risk."
                    ).arg(measurement.plantType);
        }

        // Step 12: Complete prediction
        result.success = true;

        result.errorMessage.clear();

        // Print prediction results
        qInfo().noquote()
            << "\n========== RISK PREDICTION ==========";

        qInfo().noquote()
            << "Plant Type:"
            << result.plantType;

        qInfo().noquote()
            << "Season:"
            << measurement.season;

        qInfo().noquote()
            << "Selected Model:"
            << result.modelName;

        qInfo().noquote()
            << "Input Features:"
            << predictionFeatures.cols;

        qInfo().noquote()
            << "Predicted Class:"
            << result.predictedClass;

        qInfo().noquote()
            << "Predicted Risk:"
            << result.predictedRisk;

        qInfo().noquote()
            << "Prediction Time:"
            << QString::number(
                   result.predictionTimeMs,
                   'f',
                   4
                   )
            << "ms";

        qInfo().noquote()
            << "Prediction Status: SUCCESS";

        qInfo().noquote()
            << "=====================================\n";

        return true;
    }
    catch (const cv::Exception &exception)
    {
        return fail(
            QString("OpenCV prediction error: %1")
                .arg(
                    QString::fromUtf8(
                        exception.what()
                        )
                    )
            );
    }
}


bool ModelManager::calculateFeatureImportance(
    const KDDResult &kddResult,
    QVector<double> &importanceValues
    ) const
{
    importanceValues.clear();

    if (!kddResult.success ||
        !isModelTrained(ModelType::DecisionTree))
    {
        return false;
    }

    const cv::Mat &features =
        kddResult.testingDataset.features;

    const cv::Mat &labels =
        kddResult.testingDataset.labels;

    if (features.empty() ||
        labels.empty() ||
        features.rows != labels.rows)
    {
        return false;
    }

    try
    {
        cv::Mat baselinePredictions;

        decisionTreeModel->predict(
            features,
            baselinePredictions
            );

        baselinePredictions.convertTo(
            baselinePredictions,
            CV_32S
            );

        ModelMetrics baselineMetrics;

        if (!calculateMetrics(
                labels,
                baselinePredictions,
                baselineMetrics))
        {
            return false;
        }

        const int repeatCount = 5;

        std::mt19937 randomEngine(42);

        QVector<double> calculatedValues;

        for (int column = 0;
             column < features.cols;
             ++column)
        {
            double totalImportance = 0.0;

            for (int repeat = 0;
                 repeat < repeatCount;
                 ++repeat)
            {
                cv::Mat shuffledFeatures =
                    features.clone();

                std::vector<int> indices(
                    features.rows
                    );

                std::iota(
                    indices.begin(),
                    indices.end(),
                    0
                    );

                std::shuffle(
                    indices.begin(),
                    indices.end(),
                    randomEngine
                    );

                for (int row = 0;
                     row < features.rows;
                     ++row)
                {
                    shuffledFeatures.at<float>(
                        row,
                        column
                        ) = features.at<float>(
                            indices[row],
                            column
                            );
                }

                cv::Mat predictions;

                decisionTreeModel->predict(
                    shuffledFeatures,
                    predictions
                    );

                predictions.convertTo(
                    predictions,
                    CV_32S
                    );

                ModelMetrics shuffledMetrics;

                if (!calculateMetrics(
                        labels,
                        predictions,
                        shuffledMetrics))
                {
                    return false;
                }

                totalImportance +=
                    baselineMetrics.f1Score -
                    shuffledMetrics.f1Score;
            }

            const double importance =
                (totalImportance / repeatCount)
                * 100.0;

            calculatedValues.append(importance);
        }

        importanceValues = calculatedValues;

        return true;
    }
    catch (const cv::Exception &)
    {
        return false;
    }
}
