#pragma once

#include "SDTypes.h"
#include "stable-diffusion.h"
#include <functional>
#include <mutex>
#include <QString>
#include <QImage>

class SDBackend {
public:
    using ProgressCallback = std::function<void(int step, int total_steps, float time)>;
    using PreviewCallback = std::function<void(int step, const QImage& preview)>;
    using LogCallback = std::function<void(int level, const QString& message)>;

    SDBackend();
    ~SDBackend();

    // Model management
    bool loadModel(const SDModelConfig& config, QString& errorOut);
    void unloadModel();
    bool isModelLoaded() const;
    QString loadedModelVersion() const;

    // ControlNet management
    bool loadControlNet(const QString& path);
    bool unloadControlNet();
    bool hasControlNet() const;

    // Generation
    SDGenerationResult generate(const SDGenerationParams& params,
                                ProgressCallback progressCb = nullptr,
                                PreviewCallback previewCb = nullptr,
                                LogCallback logCb = nullptr);
    void cancel();

    // Preprocessing
    static QImage preprocessCanny(const QImage& input,
                                  float highThresh = 0.08f,
                                  float lowThresh = 0.08f,
                                  bool invert = false);

    // Upscaling (Extras)
    static QImage upscaleImage(const SDUpscaleParams& params,
                               QString& errorOut,
                               ProgressCallback progressCb = nullptr,
                               LogCallback logCb = nullptr);

    // Helpers
    static sd_tensor_t* qimageToSdTensor(const QImage& img);
    static QImage sdTensorToQImage(const sd_tensor_t* tensor);

private:
    sd_ctx_t* ctx_ = nullptr;
    mutable std::mutex ctxMutex_;
    QString currentModelPath_;
    QString currentControlNetPath_;
    QString currentBackend_ = "vulkan";
    int currentThreads_ = 8;
};
