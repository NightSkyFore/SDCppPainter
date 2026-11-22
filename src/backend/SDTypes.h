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
