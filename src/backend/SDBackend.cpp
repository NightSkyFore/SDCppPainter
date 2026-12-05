#include "SDBackend.h"
#include <QDebug>
#include <cstring>
#include <vector>
#include <string>

namespace {

struct CallbackState {
    SDBackend::ProgressCallback progressCb;
    SDBackend::PreviewCallback previewCb;
    SDBackend::LogCallback logCb;
};

thread_local CallbackState* g_activeCallbacks = nullptr;

void globalProgressCallback(int step, int steps, float time, void* data) {
    auto* cb = static_cast<CallbackState*>(data);
    if (cb && cb->progressCb) {
        cb->progressCb(step, steps, time);
    }
}

void globalPreviewCallback(int step, int frame_count, const sd_tensor_t* const* frames, bool is_noisy, void* data) {
    Q_UNUSED(is_noisy);
    auto* cb = static_cast<CallbackState*>(data);
    if (cb && cb->previewCb && frame_count > 0 && frames && frames[0]) {
        QImage preview = SDBackend::sdTensorToQImage(frames[0]);
        if (!preview.isNull()) {
            cb->previewCb(step, preview);
        }
    }
}

void globalLogCallback(enum sd_log_level_t level, const char* text, void* data) {
    auto* cb = static_cast<CallbackState*>(data);
    if (cb && cb->logCb && text) {
        cb->logCb(static_cast<int>(level), QString::fromUtf8(text).trimmed());
    }
}

} // namespace

SDBackend::SDBackend() = default;

SDBackend::~SDBackend() {
    unloadModel();
}

bool SDBackend::loadModel(const SDModelConfig& config, QString& errorOut) {
    std::lock_guard<std::mutex> lock(ctxMutex_);
    unloadModel();

    if (config.model_path.trimmed().isEmpty()) {
        errorOut = "Model path cannot be empty.";
        return false;
    }
    sd_ctx_opt_t* ctx_opt = sd_ctx_opt_create();
    if (!ctx_opt) {
        errorOut = "Failed to allocate SD context options.";
        return false;
    }

    // Set model parameters
    sd_opt_set_string(ctx_opt, "model_path", config.model_path.toUtf8().constData());
    sd_opt_set_int(ctx_opt, "n_threads", config.n_threads > 0 ? config.n_threads : 8);

    if (!config.vae_path.trimmed().isEmpty()) {
        sd_opt_set_string(ctx_opt, "vae_path", config.vae_path.toUtf8().constData());
    }

    if (!config.control_net_path.trimmed().isEmpty()) {
        sd_opt_set_string(ctx_opt, "control_net_path", config.control_net_path.toUtf8().constData());
    }

    // Prioritize Vulkan backend
    QString backend = config.backend.toLower();
    if (backend == "vulkan") {
        sd_opt_set_string(ctx_opt, "backend", "vulkan");
    } else {
        sd_opt_set_string(ctx_opt, "backend", "cpu");
    }

    // optimization for vae memory
    sd_status_t vae_status = sd_opt_set_bool(
        ctx_opt,
        "vae_conv_direct",
        true
        );
    if (vae_status != SD_STATUS_OK) {
        qWarning() << sd_get_last_error();
        return false;
    }

    sd_status_t status = sd_ctx_create(ctx_opt, &ctx_);
    sd_opt_free(ctx_opt);

    if (status != SD_STATUS_OK || !ctx_) {
        const char* lastErr = sd_get_last_error();
        errorOut = QString("Failed to load model: %1").arg(lastErr ? lastErr : "Unknown error");
        ctx_ = nullptr;
        return false;
    }

    currentModelPath_ = config.model_path;
    currentControlNetPath_ = config.control_net_path;
    return true;
}

void SDBackend::unloadModel() {
    if (ctx_) {
        sd_ctx_free(ctx_);
        ctx_ = nullptr;
    }
    currentModelPath_.clear();
    currentControlNetPath_.clear();
}

bool SDBackend::isModelLoaded() const {
    std::lock_guard<std::mutex> lock(ctxMutex_);
    return ctx_ != nullptr;
}

QString SDBackend::loadedModelVersion() const {
    std::lock_guard<std::mutex> lock(ctxMutex_);
    if (!ctx_) return QString();
    const char* ver = sd_get_model_version_name(ctx_);
    return ver ? QString::fromUtf8(ver) : "Unknown";
}

bool SDBackend::loadControlNet(const QString& path) {
    std::lock_guard<std::mutex> lock(ctxMutex_);
    if (!ctx_) return false;
    if (path.isEmpty()) return false;
    if (sd_ctx_load_control_net(ctx_, path.toUtf8().constData())) {
        currentControlNetPath_ = path;
        return true;
    }
    return false;
}

bool SDBackend::unloadControlNet() {
    std::lock_guard<std::mutex> lock(ctxMutex_);
    if (!ctx_) return false;
    if (sd_ctx_unload_control_net(ctx_)) {
        currentControlNetPath_.clear();
        return true;
    }
    return false;
}

bool SDBackend::hasControlNet() const {
    std::lock_guard<std::mutex> lock(ctxMutex_);
    return ctx_ && sd_ctx_has_control_net(ctx_);
}

SDGenerationResult SDBackend::generate(const SDGenerationParams& params,
                                      ProgressCallback progressCb,
                                      PreviewCallback previewCb,
                                      LogCallback logCb) {
    std::lock_guard<std::mutex> lock(ctxMutex_);
    SDGenerationResult result;

    if (!ctx_) {
        result.error_message = "No model loaded. Please load a checkpoint first.";
        return result;
    }

    // Configure callbacks
    CallbackState state;
    state.progressCb = progressCb;
    state.previewCb = previewCb;
    state.logCb = logCb;
    g_activeCallbacks = &state;

    sd_set_log_callback(globalLogCallback, &state);
    sd_set_progress_callback(globalProgressCallback, &state);

    if (previewCb) {
        sd_set_preview_callback(globalPreviewCallback, "proj", 1, true, false, &state);
    } else {
        sd_set_preview_callback(nullptr, "none", 1, false, false, nullptr);
    }

    sd_img_gen_opt_t* img_opt = sd_img_gen_opt_create();
    if (!img_opt) {
        result.error_message = "Failed to allocate image generation options.";
        g_activeCallbacks = nullptr;
        return result;
    }

    // Basic parameters
    sd_opt_set_string(img_opt, "prompt", params.prompt.toUtf8().constData());
    if (!params.negative_prompt.isEmpty()) {
        sd_opt_set_string(img_opt, "negative_prompt", params.negative_prompt.toUtf8().constData());
    }

    sd_opt_set_int(img_opt, "width", params.width > 0 ? params.width : 512);
    sd_opt_set_int(img_opt, "height", params.height > 0 ? params.height : 512);
    sd_opt_set_int(img_opt, "sample.steps", params.steps > 0 ? params.steps : 20);
    sd_opt_set_float(img_opt, "sample.guidance.txt_cfg", params.cfg_scale);
    sd_opt_set_int(img_opt, "seed", params.seed);
    sd_opt_set_int(img_opt, "batch_count", params.batch_count > 0 ? params.batch_count : 1);
    sd_opt_set_int(img_opt, "clip_skip", params.clip_skip > 0 ? params.clip_skip : 1);

    if (!params.sample_method.isEmpty()) {
        sd_opt_set_string(img_opt, "sample.method", params.sample_method.toUtf8().constData());
    }
    if (!params.sample_scheduler.isEmpty() && params.sample_scheduler != "auto") {
        sd_opt_set_string(img_opt, "sample.scheduler", params.sample_scheduler.toUtf8().constData());
    }

    // optimization for vae tiling
    sd_status_t vae_opt_status = sd_opt_set_bool(
        img_opt,
        "vae_tiling.enabled",
        true
        );
    if (vae_opt_status != SD_STATUS_OK) {
        qWarning() << sd_get_last_error();
        return result;
    }

    // Img2Img parameters
    if (params.is_img2img && !params.init_image.isNull()) {
        sd_tensor_t* init_tensor = qimageToSdTensor(params.init_image);
        if (init_tensor) {
            sd_opt_set_tensor(img_opt, "init_image", init_tensor);
            sd_tensor_free(init_tensor);
        }
        sd_opt_set_float(img_opt, "strength", params.strength);

        if (!params.mask_image.isNull()) {
            sd_tensor_t* mask_tensor = qimageToSdTensor(params.mask_image);
            if (mask_tensor) {
                sd_opt_set_tensor(img_opt, "mask_image", mask_tensor);
                sd_tensor_free(mask_tensor);
            }
        }
    }

    // LoRA models
    std::vector<sd_lora_t> loras;
    std::vector<std::string> loraPaths;
    loras.reserve(params.loras.size());
    loraPaths.reserve(params.loras.size());
    for (const auto& lora : params.loras) {
        if (!lora.path.trimmed().isEmpty()) {
            loraPaths.push_back(lora.path.toStdString());
            sd_lora_t item;
            item.path = loraPaths.back().c_str();
            item.multiplier = lora.multiplier;
            item.is_high_noise = false;
            loras.push_back(item);
        }
    }
    if (!loras.empty()) {
        sd_opt_set_loras(img_opt, "loras", loras.data(), loras.size());
    }

    // ControlNet
    if (params.controlnet.enabled && !params.controlnet.control_image.isNull()) {
        if (!params.controlnet.model_path.trimmed().isEmpty() &&
            params.controlnet.model_path != currentControlNetPath_) {
            sd_ctx_load_control_net(ctx_, params.controlnet.model_path.toUtf8().constData());
            currentControlNetPath_ = params.controlnet.model_path;
        }

        sd_tensor_t* cnet_tensor = qimageToSdTensor(params.controlnet.control_image);
        if (cnet_tensor) {
            sd_opt_set_tensor(img_opt, "control_image", cnet_tensor);
            sd_tensor_free(cnet_tensor);
        }
        sd_opt_set_float(img_opt, "control_strength", params.controlnet.strength);
        if (!params.controlnet.control_type.isEmpty()) {
            sd_opt_set_string(img_opt, "control_type", params.controlnet.control_type.toUtf8().constData());
        }
    }

    // Generate
    sd_result_t* sd_res = nullptr;
    sd_status_t gen_status = sd_generate_image(ctx_, img_opt, &sd_res);
    sd_opt_free(img_opt);

    // Disable preview callback
    sd_set_preview_callback(nullptr, "none", 1, false, false, nullptr);
    sd_set_progress_callback(nullptr, nullptr);
    sd_set_log_callback(nullptr, nullptr);
    g_activeCallbacks = nullptr;

    if (gen_status != SD_STATUS_OK || !sd_res) {
        const char* err = sd_get_last_error();
        result.error_message = QString("Generation failed: %1").arg(err ? err : "Unknown error");
        result.success = false;
        return result;
    }

    // Collect images and generation info
    size_t count = sd_result_get_image_count(sd_res);
    for (size_t i = 0; i < count; ++i) {
        const sd_tensor_t* tensor = sd_result_get_image(sd_res, i);
        if (tensor) {
            QImage img = sdTensorToQImage(tensor);
            if (!img.isNull()) {
                result.images.append(img);
            }
        }
        const char* info = sd_result_get_generation_info(sd_res, i);
        result.generation_infos.append(info ? QString::fromUtf8(info) : QString());
    }

    sd_result_free(sd_res);
    result.success = !result.images.isEmpty();
    return result;
}

void SDBackend::cancel() {
    std::lock_guard<std::mutex> lock(ctxMutex_);
    if (ctx_) {
        sd_cancel_generation(ctx_, SD_CANCEL_ALL);
    }
}

QImage SDBackend::preprocessCanny(const QImage& input,
                                  float highThresh,
                                  float lowThresh,
                                  bool invert) {
    return QImage();
    // if (input.isNull()) return QImage();

    // sd_tensor_t* in_tensor = qimageToSdTensor(input);
    // if (!in_tensor) return QImage();

    // sd_tensor_t* out_tensor = nullptr;
    // sd_status_t st = sd_preprocess_canny(in_tensor, highThresh, lowThresh, 0.5f, 1.0f, invert, &out_tensor);
    // sd_tensor_free(in_tensor);

    // if (st != SD_STATUS_OK || !out_tensor) {
    //     return QImage();
    // }

    // QImage out_img = sdTensorToQImage(out_tensor);
    // sd_tensor_free(out_tensor);
    // return out_img;
}

QImage SDBackend::upscaleImage(const SDUpscaleParams& params, QString& errorOut) {
    if (params.model_path.trimmed().isEmpty()) {
        errorOut = "Upscaler model path cannot be empty.";
        return QImage();
    }
    if (params.input_image.isNull()) {
        errorOut = "Input image is null.";
        return QImage();
    }

    sd_upscaler_opt_t* load_opt = sd_upscaler_opt_create();
    if (!load_opt) {
        errorOut = "Failed to allocate upscaler load options.";
        return QImage();
    }

    sd_opt_set_string(load_opt, "model_path", params.model_path.toUtf8().constData());
    sd_opt_set_int(load_opt, "n_threads", params.n_threads > 0 ? params.n_threads : 8);
    sd_opt_set_int(load_opt, "tile_size", params.tile_size > 0 ? params.tile_size : 128);
    sd_opt_set_string(load_opt, "backend", params.backend == "cpu" ? "cpu" : "vulkan");

    sd_upscaler_t* upscaler = nullptr;
    sd_status_t st = sd_upscaler_create(load_opt, &upscaler);
    sd_opt_free(load_opt);

    if (st != SD_STATUS_OK || !upscaler) {
        const char* err = sd_get_last_error();
        errorOut = QString("Failed to load upscaler: %1").arg(err ? err : "Unknown error");
        return QImage();
    }

    sd_upscale_opt_t* opt = sd_upscale_opt_create();
    sd_tensor_t* in_tensor = qimageToSdTensor(params.input_image);
    sd_opt_set_tensor(opt, "image", in_tensor);
    sd_tensor_free(in_tensor);

    sd_result_t* res = nullptr;
    st = sd_upscale(upscaler, opt, &res);
    sd_opt_free(opt);

    QImage out_image;
    if (st == SD_STATUS_OK && res && sd_result_get_image_count(res) > 0) {
        const sd_tensor_t* out_tensor = sd_result_get_image(res, 0);
        if (out_tensor) {
            out_image = sdTensorToQImage(out_tensor);
        }
    } else {
        const char* err = sd_get_last_error();
        errorOut = QString("Upscale failed: %1").arg(err ? err : "Unknown error");
    }

    if (res) sd_result_free(res);
    sd_upscaler_free(upscaler);
    return out_image;
}

sd_tensor_t* SDBackend::qimageToSdTensor(const QImage& img) {
    if (img.isNull()) return nullptr;

    QImage rgb = img.convertToFormat(QImage::Format_RGB888);
    int width = rgb.width();
    int height = rgb.height();

    int64_t shape[3] = {3, width, height};
    size_t byte_size = static_cast<size_t>(width) * height * 3;

    return sd_tensor_create(SD_TENSOR_U8, 3, shape, rgb.constBits(), byte_size);
}

QImage SDBackend::sdTensorToQImage(const sd_tensor_t* tensor) {
    if (!tensor) return QImage();

    int channels = static_cast<int>(sd_tensor_dim(tensor, 0));
    int width = static_cast<int>(sd_tensor_dim(tensor, 1));
    int height = static_cast<int>(sd_tensor_dim(tensor, 2));
    const uint8_t* data = static_cast<const uint8_t*>(sd_tensor_data(tensor));

    if (!data || width <= 0 || height <= 0) return QImage();

    if (channels == 3) {
        QImage qimg(data, width, height, width * 3, QImage::Format_RGB888);
        return qimg.copy(); // Deep copy so tensor memory can be safely released
    } else if (channels == 4) {
        QImage qimg(data, width, height, width * 4, QImage::Format_RGBA8888);
        return qimg.copy();
    } else if (channels == 1) {
        QImage qimg(data, width, height, width, QImage::Format_Grayscale8);
        return qimg.copy();
    }

    return QImage();
}
