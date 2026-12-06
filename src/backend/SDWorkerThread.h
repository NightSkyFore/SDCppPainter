#pragma once

#include "SDBackend.h"
#include <QObject>
#include <QThread>
#include <memory>
#include <atomic>

class SDWorker : public QObject {
    Q_OBJECT

public:
    explicit SDWorker(QObject* parent = nullptr);
    ~SDWorker() override;

public slots:
    void loadModel(const SDModelConfig& config);
    void unloadModel();
    void generate(const SDGenerationParams& params);
    void cancelGeneration();
    void upscale(const SDUpscaleParams& params);
    void runCanny(const QImage& img, float high, float low, bool invert);

signals:
    void modelLoaded(bool success, const QString& error, const QString& versionName);
    void generationProgress(int step, int totalSteps, float time);
    void previewReady(const QImage& preview, int step);
    void generationFinished(const SDGenerationResult& result);
    void upscaleProgress(int step, int totalSteps, float time);
    void upscaleFinished(bool success, const QImage& result, const QString& error);
    void cannyFinished(const QImage& result);
    void logEmitted(int level, const QString& message);
    void statusChanged(const QString& statusText);

private:
    SDBackend backend_;
    std::atomic<bool> isBusy_{false};
};

class SDWorkerThread : public QObject {
    Q_OBJECT

public:
    explicit SDWorkerThread(QObject* parent = nullptr);
    ~SDWorkerThread() override;

    void requestLoadModel(const SDModelConfig& config);
    void requestUnloadModel();
    void requestGenerate(const SDGenerationParams& params);
    void requestCancel();
    void requestUpscale(const SDUpscaleParams& params);
    void requestCanny(const QImage& img, float high = 0.08f, float low = 0.08f, bool invert = false);

signals:
    void sigLoadModel(const SDModelConfig& config);
    void sigUnloadModel();
    void sigGenerate(const SDGenerationParams& params);
    void sigCancel();
    void sigUpscale(const SDUpscaleParams& params);
    void sigRunCanny(const QImage& img, float high, float low, bool invert);

    // Forwarded signals from worker
    void modelLoaded(bool success, const QString& error, const QString& versionName);
    void generationProgress(int step, int totalSteps, float time);
    void previewReady(const QImage& preview, int step);
    void generationFinished(const SDGenerationResult& result);
    void upscaleProgress(int step, int totalSteps, float time);
    void upscaleFinished(bool success, const QImage& result, const QString& error);
    void cannyFinished(const QImage& result);
    void logEmitted(int level, const QString& message);
    void statusChanged(const QString& statusText);

private:
    QThread workerThread_;
    SDWorker* worker_ = nullptr;
};
