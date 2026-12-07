#include "SDBackend.h"
#include <QDebug>
#include <QStringList>
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <memory>
#include <vector>
#include <string>

namespace {

struct CallbackState {
    SDBackend::ProgressCallback progressCb;
    SDBackend::PreviewCallback previewCb;
    SDBackend::LogCallback logCb;
};

std::mutex g_terminalMutex;
bool g_progressLineOpen = false;

void flushProgressLineLocked() {
    if (g_progressLineOpen) {
        std::fputc('\n', stdout);
        std::fflush(stdout);
        g_progressLineOpen = false;
    }
}

void printProgressToTerminal(int step, int steps, float time) {
    if (steps <= 0 || step <= 0) {
        return;
    }

    constexpr int barWidth = 40;
    const int clamped = std::clamp(step, 0, steps);
    const int filled = static_cast<int>(static_cast<double>(clamped) / steps * barWidth);
    const int head = (filled < barWidth) ? 1 : 0;
    const std::string bar = std::string(filled, '=')
                          + std::string(head, '>')
                          + std::string(barWidth - filled - head, ' ');

    const int percent = static_cast<int>(static_cast<double>(clamped) / steps * 100.0);
    const char* unit = "s/it";
    float speed = time;
    if (speed > 0.0f && speed < 1.0f) {
        speed = 1.0f / speed;
        unit = "it/s";
    }

    std::lock_guard<std::mutex> lock(g_terminalMutex);
    const char* end = (clamped >= steps) ? "\n" : "";
    std::fprintf(stdout, "\r  |%s| \t%d/%d (%3d%%) - %.2f %s\033[K%s",
                 bar.c_str(), clamped, steps, percent, speed, unit, end);
    std::fflush(stdout);
    g_progressLineOpen = (clamped < steps);
}

void globalProgressCallback(int step, int steps, float time, void* data) {
    printProgressToTerminal(step, steps, time);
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
#if defined(SD_BUILD_DEBUG)
    constexpr sd_log_level_t kMinLogLevel = SD_LOG_DEBUG;
#else
    constexpr sd_log_level_t kMinLogLevel = SD_LOG_INFO;
#endif
    if (level < kMinLogLevel || !text) return;

    QString msg = QString::fromUtf8(text).trimmed();
    if (msg.isEmpty()) return;

    const char* levelTag = "INFO";
    switch (level) {
        case SD_LOG_DEBUG:   levelTag = "DEBUG"; break;
        case SD_LOG_VERBOSE: levelTag = "VERBOSE"; break;
        case SD_LOG_INFO:    levelTag = "INFO"; break;
        case SD_LOG_WARN:    levelTag = "WARN"; break;
        case SD_LOG_ERROR:   levelTag = "ERROR"; break;
    }

    {
        std::lock_guard<std::mutex> lock(g_terminalMutex);
        flushProgressLineLocked();
        FILE* stream = (level == SD_LOG_WARN || level == SD_LOG_ERROR) ? stderr : stdout;
        std::fprintf(stream, "[%s] %s\n", levelTag, msg.toUtf8().constData());
        std::fflush(stream);
    }

    auto* cb = static_cast<CallbackState*>(data);
    if (cb && cb->logCb) {
        cb->logCb(static_cast<int>(level), msg);
    }
}

// Registers stable-diffusion.cpp callbacks for a single operation and resets them on scope exit.
struct SdCallbackGuard {
    SdCallbackGuard(CallbackState& state, bool enableProgress, bool enablePreview) {
        sd_set_log_callback(globalLogCallback, &state);
        if (enableProgress) {
            sd_set_progress_callback(globalProgressCallback, &state);
        } else {
            sd_set_progress_callback(nullptr, nullptr);
        }
        if (enablePreview && state.previewCb) {
            sd_set_preview_callback(globalPreviewCallback, "proj", 1, true, false, &state);
        } else {
            sd_set_preview_callback(nullptr, "none", 1, false, false, nullptr);
        }
    }

    ~SdCallbackGuard() {
        sd_set_preview_callback(nullptr, "none", 1, false, false, nullptr);
        sd_set_progress_callback(nullptr, nullptr);
        sd_set_log_callback(nullptr, nullptr);
        std::lock_guard<std::mutex> lock(g_terminalMutex);
        flushProgressLineLocked();
    }
};

void printGenerationParams(const SDGenerationParams& params, const QString& modelPath) {
    std::lock_guard<std::mutex> lock(g_terminalMutex);
    flushProgressLineLocked();
    std::fprintf(stdout, "\n========== Image Generation Params ==========\n");
    std::fprintf(stdout, "Mode            : %s\n", params.is_img2img ? "img2img" : "txt2img");
    std::fprintf(stdout, "Model           : %s\n", modelPath.toUtf8().constData());
    std::fprintf(stdout, "Size            : %dx%d  (Batch: %d)\n",
                 params.width > 0 ? params.width : 512,
                 params.height > 0 ? params.height : 512,
                 params.batch_count > 0 ? params.batch_count : 1);
    std::fprintf(stdout, "Steps           : %d\n", params.steps > 0 ? params.steps : 20);
    std::fprintf(stdout, "CFG Scale       : %.2f\n", params.cfg_scale);
    std::fprintf(stdout, "Sampler         : %s  (Scheduler: %s)\n",
                 params.sample_method.isEmpty() ? "default" : params.sample_method.toUtf8().constData(),
                 params.sample_scheduler.isEmpty() ? "auto" : params.sample_scheduler.toUtf8().constData());
    std::fprintf(stdout, "Seed            : %lld\n", static_cast<long long>(params.seed));
    std::fprintf(stdout, "Clip Skip       : %d\n", params.clip_skip > 0 ? params.clip_skip : 1);
    std::fprintf(stdout, "VAE Tiling      : enabled\n");
    std::fprintf(stdout, "Prompt          : %s\n", params.prompt.toUtf8().constData());
    std::fprintf(stdout, "Negative Prompt : %s\n", params.negative_prompt.toUtf8().constData());

    if (params.is_img2img) {
        std::fprintf(stdout, "Init Image      : %dx%d  (Strength: %.2f)\n",
                     params.init_image.width(), params.init_image.height(), params.strength);
        if (!params.mask_image.isNull()) {
            std::fprintf(stdout, "Mask Image      : %dx%d\n",
                         params.mask_image.width(), params.mask_image.height());
        }
    }

    if (!params.loras.empty()) {
        std::fprintf(stdout, "LoRAs (%zu)      :\n", params.loras.size());
        for (size_t i = 0; i < params.loras.size(); ++i) {
            std::fprintf(stdout, "  [%zu] %s (weight: %.2f)\n",
                         i + 1,
                         params.loras[i].path.toUtf8().constData(),
                         params.loras[i].multiplier);
        }
    }

    if (params.controlnet.enabled && !params.controlnet.control_image.isNull()) {
        std::fprintf(stdout, "ControlNet      : %s (type: %s, strength: %.2f, image: %dx%d)\n",
                     params.controlnet.model_path.toUtf8().constData(),
                     params.controlnet.control_type.toUtf8().constData(),
                     params.controlnet.strength,
                     params.controlnet.control_image.width(),
                     params.controlnet.control_image.height());
    }

    if (params.adetailer.enabled) {
        int passIndex = 0;
        for (const auto& slot : params.adetailer.config_slots) {
            ++passIndex;
            if (!slot.enabled || slot.model_path.trimmed().isEmpty()) {
                continue;
            }
            std::fprintf(stdout, "ADetailer [%d]   : %s (conf: %.2f, strength: %.2f, blur: %d, pad: %d)\n",
                         passIndex,
                         slot.model_path.toUtf8().constData(),
                         slot.confidence,
                         slot.denoising_strength,
                         slot.mask_blur,
                         slot.inpaint_padding);
        }
    }

    if (params.hires.enabled) {
        if (params.hires.target_width > 0 || params.hires.target_height > 0) {
            std::fprintf(stdout, "Hires.fix       : %s (target: %dx%d, steps: %d, strength: %.2f)\n",
                         params.hires.upscaler.toUtf8().constData(),
                         params.hires.target_width,
                         params.hires.target_height,
                         params.hires.steps,
                         params.hires.denoising_strength);
        } else {
            std::fprintf(stdout, "Hires.fix       : %s (scale: %.2fx, steps: %d, strength: %.2f)\n",
                         params.hires.upscaler.toUtf8().constData(),
                         params.hires.scale,
                         params.hires.steps,
                         params.hires.denoising_strength);
        }
        if (params.hires.upscaler == "Model") {
            std::fprintf(stdout, "Hires Model     : %s (tile_size: %d)\n",
                         params.hires.model_path.toUtf8().constData(),
                         params.hires.upscale_tile_size);
        }
    }
    std::fprintf(stdout, "=============================================\n");
    std::fflush(stdout);
}

QString buildAdetailArgs(const SDADetailerSlotConfig& slot) {
    QStringList args;
    args << QString("input_size=%1").arg(slot.input_size)
         << QString("confidence=%1").arg(slot.confidence, 0, 'f', 4)
         << QString("nms=%1").arg(slot.nms_threshold, 0, 'f', 4)
         << QString("mask_k_largest=%1").arg(slot.mask_k_largest)
         << QString("mask_filter_method=%1").arg(slot.mask_filter_method)
         << QString("mask_min_ratio=%1").arg(slot.mask_min_ratio, 0, 'f', 4)
         << QString("mask_max_ratio=%1").arg(slot.mask_max_ratio, 0, 'f', 4)
         << QString("sort_by=%1").arg(slot.sort_by)
         << QString("x_offset=%1").arg(slot.x_offset)
         << QString("y_offset=%1").arg(slot.y_offset)
         << QString("dilate_erode=%1").arg(slot.dilate_erode)
         << QString("mask_mode=%1").arg(slot.mask_mode)
         << QString("mask_blur=%1").arg(slot.mask_blur)
         << QString("inpaint_padding=%1").arg(slot.inpaint_padding)
         << QString("inpaint_only_masked=%1").arg(slot.inpaint_only_masked ? "true" : "false")
         << QString("denoising_strength=%1").arg(slot.denoising_strength, 0, 'f', 4);
    if (slot.use_inpaint_width_height) {
        args << QString("inpaint_width=%1").arg(slot.inpaint_width)
             << QString("inpaint_height=%1").arg(slot.inpaint_height);
    }
    if (slot.use_steps) {
        args << QString("steps=%1").arg(slot.steps);
    }
    if (slot.use_cfg_scale) {
        args << QString("cfg_scale=%1").arg(slot.cfg_scale, 0, 'f', 3);
    }
    if (slot.use_sampler) {
        args << QString("sample_method=%1").arg(slot.sample_method)
             << QString("scheduler=%1").arg(slot.sample_scheduler);
    }
    return args.join(',');
}

void printUpscaleParams(const SDUpscaleParams& params) {
    std::lock_guard<std::mutex> lock(g_terminalMutex);
    flushProgressLineLocked();
    std::fprintf(stdout, "\n========== Image Upscale Params ==========\n");
    std::fprintf(stdout, "Upscaler Model  : %s\n", params.model_path.toUtf8().constData());
    std::fprintf(stdout, "Input Size      : %dx%d\n",
                 params.input_image.width(), params.input_image.height());
    std::fprintf(stdout, "Tile Size       : %d\n", params.tile_size > 0 ? params.tile_size : 128);
    std::fprintf(stdout, "Backend         : %s  (Threads: %d)\n",
                 params.backend == "cpu" ? "cpu" : "vulkan",
                 params.n_threads > 0 ? params.n_threads : 8);
    std::fprintf(stdout, "==========================================\n");
    std::fflush(stdout);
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
        const char* lastErr = sd_get_last_error();
        errorOut = QString("Failed to set vae_conv_direct: %1").arg(lastErr ? lastErr : "Unknown error");
        sd_opt_free(ctx_opt);
        return false;
    }

    CallbackState loadCallbacks;
    SdCallbackGuard callbackGuard(loadCallbacks, false, false);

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
    currentBackend_ = (backend == "vulkan") ? "vulkan" : "cpu";
    currentThreads_ = config.n_threads > 0 ? config.n_threads : 8;
    return true;
}

void SDBackend::unloadModel() {
    if (ctx_) {
        sd_ctx_free(ctx_);
        ctx_ = nullptr;
    }
    currentModelPath_.clear();
    currentControlNetPath_.clear();
    currentBackend_ = "vulkan";
    currentThreads_ = 8;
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
    SdCallbackGuard callbackGuard(state, true, static_cast<bool>(previewCb));

    printGenerationParams(params, currentModelPath_);

    std::unique_ptr<sd_img_gen_opt_t, decltype(&sd_opt_free)> img_opt_guard(sd_img_gen_opt_create(), sd_opt_free);
    sd_img_gen_opt_t* img_opt = img_opt_guard.get();
    if (!img_opt) {
        result.error_message = "Failed to allocate image generation options.";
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
        const char* err = sd_get_last_error();
        result.error_message = QString("Failed to enable VAE tiling: %1").arg(err ? err : "Unknown error");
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

    // Hires.fix
    if (params.hires.enabled) {
        const QString upscaler = params.hires.upscaler.trimmed().isEmpty() ? QString("Latent") : params.hires.upscaler.trimmed();
        if (upscaler == "Model" && params.hires.model_path.trimmed().isEmpty()) {
            result.error_message = "Hires.fix Model upscaler selected, but no upscaler model path was specified.";
            return result;
        }

        sd_opt_set_bool(img_opt, "hires.enabled", true);
        sd_opt_set_string(img_opt, "hires.upscaler", upscaler.toUtf8().constData());
        sd_opt_set_int(img_opt, "hires.steps", params.hires.steps > 0 ? params.hires.steps : 0);
        sd_opt_set_float(img_opt, "hires.denoising_strength", params.hires.denoising_strength);

        if (params.hires.target_width > 0 || params.hires.target_height > 0) {
            if (params.hires.target_width > 0) {
                sd_opt_set_int(img_opt, "hires.target_width", params.hires.target_width);
            }
            if (params.hires.target_height > 0) {
                sd_opt_set_int(img_opt, "hires.target_height", params.hires.target_height);
            }
        } else {
            sd_opt_set_float(img_opt, "hires.scale", params.hires.scale > 0.0f ? params.hires.scale : 2.0f);
        }

        if (upscaler == "Model") {
            sd_opt_set_string(img_opt, "hires.model_path", params.hires.model_path.trimmed().toUtf8().constData());
            sd_opt_set_int(img_opt, "hires.upscale_tile_size",
                           params.hires.upscale_tile_size > 0 ? params.hires.upscale_tile_size : 128);
        }
    }

    // Generate
    sd_result_t* sd_res = nullptr;
    sd_status_t gen_status = sd_generate_image(ctx_, img_opt, &sd_res);
    img_opt_guard.reset();

    if (gen_status != SD_STATUS_OK || !sd_res) {
        if (sd_res) {
            sd_result_free(sd_res);
        }
        const char* err = sd_get_last_error();
        result.error_message = QString("Generation failed: %1").arg(err ? err : "Unknown error");
        result.success = false;
        return result;
    }

    std::unique_ptr<sd_result_t, decltype(&sd_result_free)> sd_res_guard(sd_res, sd_result_free);

    // Prepare active ADetailer passes (loaded once per generation batch, freed after use)
    using AdetailerPtr = std::unique_ptr<sd_adetailer_t, decltype(&sd_adetailer_free)>;
    struct ActiveADetailPass {
        const SDADetailerSlotConfig* slot = nullptr;
        AdetailerPtr detector{nullptr, sd_adetailer_free};
    };
    std::vector<ActiveADetailPass> activePasses;
    if (params.adetailer.enabled) {
        for (const auto& slot : params.adetailer.config_slots) {
            if (!slot.enabled || slot.model_path.trimmed().isEmpty()) {
                continue;
            }
            std::unique_ptr<sd_adetailer_opt_t, decltype(&sd_opt_free)> load_opt(sd_adetailer_opt_create(), sd_opt_free);
            if (!load_opt) {
                result.error_message = "Failed to allocate ADetailer options.";
                return result;
            }
            sd_opt_set_string(load_opt.get(), "model_path", slot.model_path.trimmed().toUtf8().constData());
            sd_opt_set_int(load_opt.get(), "n_threads", currentThreads_);
            sd_opt_set_string(load_opt.get(), "backend", currentBackend_.toUtf8().constData());

            sd_adetailer_t* raw_det = nullptr;
            sd_status_t det_status = sd_adetailer_create(load_opt.get(), &raw_det);
            if (det_status != SD_STATUS_OK || !raw_det) {
                const char* err = sd_get_last_error();
                result.error_message = QString("ADetailer load failed (%1): %2")
                                           .arg(slot.model_path, err ? err : "Unknown error");
                return result;
            }
            ActiveADetailPass pass;
            pass.slot = &slot;
            pass.detector = AdetailerPtr(raw_det, sd_adetailer_free);
            activePasses.push_back(std::move(pass));
        }
    }

    // Collect images and run ADetailer passes if active
    size_t count = sd_result_get_image_count(sd_res);
    for (size_t i = 0; i < count; ++i) {
        const sd_tensor_t* tensor = sd_result_get_image(sd_res, i);
        const char* base_info = sd_result_get_generation_info(sd_res, i);
        QString finalInfo = base_info ? QString::fromUtf8(base_info) : QString();

        std::unique_ptr<sd_result_t, decltype(&sd_result_free)> current_ad_res(nullptr, sd_result_free);
        const sd_tensor_t* current_tensor = tensor;

        for (const auto& pass : activePasses) {
            if (!current_tensor) {
                break;
            }
            std::unique_ptr<sd_adetail_opt_t, decltype(&sd_opt_free)> ad_opt(sd_adetail_opt_create(), sd_opt_free);
            if (!ad_opt) {
                result.error_message = "Failed to allocate ADetailer pass options.";
                return result;
            }

            sd_opt_set_tensor(ad_opt.get(), "image", current_tensor);
            sd_opt_set_string(ad_opt.get(), "prompt", params.prompt.toUtf8().constData());
            if (!params.negative_prompt.isEmpty()) {
                sd_opt_set_string(ad_opt.get(), "negative_prompt", params.negative_prompt.toUtf8().constData());
            }
            sd_opt_set_int(ad_opt.get(), "sample.steps", params.steps > 0 ? params.steps : 20);
            sd_opt_set_float(ad_opt.get(), "sample.guidance.txt_cfg", params.cfg_scale);
            sd_opt_set_int(ad_opt.get(), "seed", params.seed >= 0 ? params.seed + static_cast<int64_t>(i) : params.seed);
            sd_opt_set_int(ad_opt.get(), "clip_skip", params.clip_skip > 0 ? params.clip_skip : 1);
            sd_opt_set_bool(ad_opt.get(), "vae_tiling.enabled", true);

            if (!params.sample_method.isEmpty()) {
                sd_opt_set_string(ad_opt.get(), "sample.method", params.sample_method.toUtf8().constData());
            }
            if (!params.sample_scheduler.isEmpty() && params.sample_scheduler != "auto") {
                sd_opt_set_string(ad_opt.get(), "sample.scheduler", params.sample_scheduler.toUtf8().constData());
            }
            if (!loras.empty()) {
                sd_opt_set_loras(ad_opt.get(), "loras", loras.data(), loras.size());
            }

            if (!pass.slot->prompt.isEmpty()) {
                sd_opt_set_string(ad_opt.get(), "adetail.prompt", pass.slot->prompt.toUtf8().constData());
            }
            if (!pass.slot->negative_prompt.isEmpty()) {
                sd_opt_set_string(ad_opt.get(), "adetail.negative_prompt", pass.slot->negative_prompt.toUtf8().constData());
            }
            QString adArgs = buildAdetailArgs(*pass.slot);
            sd_opt_set_string(ad_opt.get(), "adetail.args", adArgs.toUtf8().constData());

            sd_result_t* next_res = nullptr;
            sd_status_t ad_status = sd_adetail(pass.detector.get(), ctx_, ad_opt.get(), &next_res);
            if (ad_status != SD_STATUS_OK || !next_res || sd_result_get_image_count(next_res) == 0) {
                if (next_res) {
                    sd_result_free(next_res);
                }
                const char* err = sd_get_last_error();
                result.error_message = QString("ADetailer failed: %1").arg(err ? err : "Unknown error");
                result.success = false;
                return result;
            }

            current_ad_res.reset(next_res);
            current_tensor = sd_result_get_image(current_ad_res.get(), 0);
            const char* ad_info = sd_result_get_generation_info(current_ad_res.get(), 0);
            if (ad_info && *ad_info) {
                finalInfo = QString::fromUtf8(ad_info);
            }
        }

        if (current_tensor) {
            QImage img = sdTensorToQImage(current_tensor);
            if (!img.isNull()) {
                result.images.append(img);
            }
        }
        result.generation_infos.append(finalInfo);
    }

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
    if (input.isNull()) return QImage();

    sd_tensor_t* in_tensor = qimageToSdTensor(input);
    if (!in_tensor) return QImage();

    sd_tensor_t* out_tensor = nullptr;
    sd_status_t st = sd_preprocess_canny(in_tensor, highThresh, lowThresh, 0.5f, 1.0f, invert, &out_tensor);
    sd_tensor_free(in_tensor);

    if (st != SD_STATUS_OK || !out_tensor) {
        return QImage();
    }

    QImage out_img = sdTensorToQImage(out_tensor);
    sd_tensor_free(out_tensor);
    return out_img;
}

QImage SDBackend::upscaleImage(const SDUpscaleParams& params,
                                QString& errorOut,
                                ProgressCallback progressCb,
                                LogCallback logCb) {
    if (params.model_path.trimmed().isEmpty()) {
        errorOut = "Upscaler model path cannot be empty.";
        return QImage();
    }
    if (params.input_image.isNull()) {
        errorOut = "Input image is null.";
        return QImage();
    }

    CallbackState state;
    state.progressCb = progressCb;
    state.logCb = logCb;
    SdCallbackGuard callbackGuard(state, true, false);

    printUpscaleParams(params);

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
