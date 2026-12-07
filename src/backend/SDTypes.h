#pragma once

#include <QString>
#include <QImage>
#include <QList>
#include <QStringList>
#include <vector>
#include <cstdint>

struct SDLoraConfig {
    QString path;
    float multiplier = 1.0f;
};

struct SDControlNetConfig {
    bool enabled = false;
    QString model_path;
    QString control_type = "canny"; // canny, depth, openpose, scribble, normal, segment, tile, repaint
    float strength = 1.0f;
    QImage control_image;
};

struct SDADetailerSlotConfig {
    bool enabled = false;
    QString model_path;
    QString prompt;
    QString negative_prompt;

    // Detection
    float confidence = 0.3f;
    float nms_threshold = 0.45f;
    int input_size = 640;
    int mask_k_largest = 0;
    QString mask_filter_method = "area"; // area, confidence
    float mask_min_ratio = 0.0f;
    float mask_max_ratio = 1.0f;
    QString sort_by = "none"; // none, left_to_right, center_to_edge, area

    // Mask preprocessing
    int x_offset = 0;
    int y_offset = 0;
    int dilate_erode = 4;
    QString mask_mode = "none"; // none, merge, merge_invert

    // Inpainting
    int mask_blur = 4;
    float denoising_strength = 0.4f;
    bool inpaint_only_masked = true;
    int inpaint_padding = 32;

    bool use_inpaint_width_height = false;
    int inpaint_width = 512;
    int inpaint_height = 512;

    bool use_steps = false;
    int steps = 20;

    bool use_cfg_scale = false;
    float cfg_scale = 7.0f;

    bool use_sampler = false;
    QString sample_method = "euler";
    QString sample_scheduler = "discrete";
};

struct SDADetailerConfig {
    bool enabled = false;
    std::vector<SDADetailerSlotConfig> config_slots;
};

struct SDHiresConfig {
    bool enabled = false;
    QString upscaler = "Latent"; // Latent, Latent (antialiased), Latent (bicubic), etc., Lanczos, Nearest, Model
    QString model_path;          // Required when upscaler == "Model"
    int upscale_tile_size = 128;
    int steps = 0;               // 0 = inherit base steps
    float denoising_strength = 0.7f;
    float scale = 2.0f;
    int target_width = 0;        // 0 = compute from base width * scale
    int target_height = 0;       // 0 = compute from base height * scale
};

struct SDModelConfig {
    QString model_path;
    QString vae_path;
    QString control_net_path;
    QString backend = "vulkan"; // "vulkan" or "cpu"
    int n_threads = 8;
    QString wtype = "auto";
};

struct SDGenerationParams {
    QString prompt;
    QString negative_prompt;
    int width = 512;
    int height = 512;
    int steps = 20;
    float cfg_scale = 7.0f;
    int64_t seed = -1;
    int batch_count = 1;
    int clip_skip = 1;
    QString sample_method = "euler"; // euler, euler_a, dpm++2m, dpm++2m_karras, dpm++sde_karras, ddim, lcm
    QString sample_scheduler = "auto";

    // Img2Img specific
    bool is_img2img = false;
    QImage init_image;
    QImage mask_image;
    float strength = 0.75f; // Denoising strength for img2img

    // Plugins / Extensions
    std::vector<SDLoraConfig> loras;
    SDControlNetConfig controlnet;
    SDADetailerConfig adetailer;
    SDHiresConfig hires;
};

struct SDGenerationResult {
    bool success = false;
    QList<QImage> images;
    QStringList generation_infos;
    QString error_message;
};

struct SDUpscaleParams {
    QString model_path;
    QImage input_image;
    int tile_size = 128;
    int n_threads = 8;
    QString backend = "vulkan";
};
