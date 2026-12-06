#include "SDWorkerThread.h"

SDWorker::SDWorker(QObject* parent)
    : QObject(parent) {
}

SDWorker::~SDWorker() = default;

void SDWorker::loadModel(const SDModelConfig& config) {
    isBusy_ = true;
    emit statusChanged("Loading model checkpoint...");
    QString error;
    bool ok = backend_.loadModel(config, error);
    QString versionName = ok ? backend_.loadedModelVersion() : "";
    isBusy_ = false;
    emit modelLoaded(ok, error, versionName);
    emit statusChanged(ok ? QString("Model loaded: %1").arg(versionName) : "Failed to load model.");
}

void SDWorker::unloadModel() {
    backend_.unloadModel();
    emit statusChanged("Model unloaded.");
}

void SDWorker::generate(const SDGenerationParams& params) {
    isBusy_ = true;
    emit statusChanged("Generating image(s)...");

    auto progressCb = [this](int step, int totalSteps, float time) {
        emit generationProgress(step, totalSteps, time);
    };

    auto previewCb = [this](int step, const QImage& preview) {
        emit previewReady(preview, step);
    };

    auto logCb = [this](int level, const QString& msg) {
        emit logEmitted(level, msg);
    };

    SDGenerationResult result = backend_.generate(params, progressCb, previewCb, logCb);
    isBusy_ = false;

    emit generationFinished(result);
    emit statusChanged(result.success ? "Generation completed." : "Generation failed.");
}

void SDWorker::cancelGeneration() {
    backend_.cancel();
    emit statusChanged("Cancelling generation...");
}

void SDWorker::upscale(const SDUpscaleParams& params) {
    isBusy_ = true;
    emit statusChanged("Upscaling image...");

    auto progressCb = [this](int step, int totalSteps, float time) {
        emit upscaleProgress(step, totalSteps, time);
    };

    auto logCb = [this](int level, const QString& msg) {
        emit logEmitted(level, msg);
    };

    QString error;
    QImage upscaled = SDBackend::upscaleImage(params, error, progressCb, logCb);
    bool ok = !upscaled.isNull();
    isBusy_ = false;
    emit upscaleFinished(ok, upscaled, error);
    emit statusChanged(ok ? "Upscale completed." : "Upscale failed.");
}

void SDWorker::runCanny(const QImage& img, float high, float low, bool invert) {
    emit statusChanged("Preprocessing Canny edges...");
    QImage edges = SDBackend::preprocessCanny(img, high, low, invert);
    emit cannyFinished(edges);
    emit statusChanged("Canny preprocessing completed.");
}

// ================= SDWorkerThread =================

SDWorkerThread::SDWorkerThread(QObject* parent)
    : QObject(parent) {
    worker_ = new SDWorker();
    worker_->moveToThread(&workerThread_);

    // Connect control slots
    connect(this, &SDWorkerThread::sigLoadModel, worker_, &SDWorker::loadModel);
    connect(this, &SDWorkerThread::sigUnloadModel, worker_, &SDWorker::unloadModel);
    connect(this, &SDWorkerThread::sigGenerate, worker_, &SDWorker::generate);
    connect(this, &SDWorkerThread::sigCancel, worker_, &SDWorker::cancelGeneration, Qt::DirectConnection);
    connect(this, &SDWorkerThread::sigUpscale, worker_, &SDWorker::upscale);
    connect(this, &SDWorkerThread::sigRunCanny, worker_, &SDWorker::runCanny);

    // Forward worker signals
    connect(worker_, &SDWorker::modelLoaded, this, &SDWorkerThread::modelLoaded);
    connect(worker_, &SDWorker::generationProgress, this, &SDWorkerThread::generationProgress);
    connect(worker_, &SDWorker::previewReady, this, &SDWorkerThread::previewReady);
    connect(worker_, &SDWorker::generationFinished, this, &SDWorkerThread::generationFinished);
    connect(worker_, &SDWorker::upscaleProgress, this, &SDWorkerThread::upscaleProgress);
    connect(worker_, &SDWorker::upscaleFinished, this, &SDWorkerThread::upscaleFinished);
    connect(worker_, &SDWorker::cannyFinished, this, &SDWorkerThread::cannyFinished);
    connect(worker_, &SDWorker::logEmitted, this, &SDWorkerThread::logEmitted);
    connect(worker_, &SDWorker::statusChanged, this, &SDWorkerThread::statusChanged);

    connect(&workerThread_, &QThread::finished, worker_, &QObject::deleteLater);

    workerThread_.start();
}

SDWorkerThread::~SDWorkerThread() {
    workerThread_.quit();
    workerThread_.wait();
}

void SDWorkerThread::requestLoadModel(const SDModelConfig& config) {
    emit sigLoadModel(config);
}

void SDWorkerThread::requestUnloadModel() {
    emit sigUnloadModel();
}

void SDWorkerThread::requestGenerate(const SDGenerationParams& params) {
    emit sigGenerate(params);
}

void SDWorkerThread::requestCancel() {
    emit sigCancel();
}

void SDWorkerThread::requestUpscale(const SDUpscaleParams& params) {
    emit sigUpscale(params);
}

void SDWorkerThread::requestCanny(const QImage& img, float high, float low, bool invert) {
    emit sigRunCanny(img, high, low, invert);
}
