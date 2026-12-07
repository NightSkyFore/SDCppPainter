#pragma once

#include <QJsonObject>
#include <QString>
#include <QStringList>

class AppConfig {
public:
    // Config directory & file paths
    static QString getConfigDirPath();
    static QString getConfigFilePath();

    // Ensures directory exists and empty config.json exists if missing
    static void ensureConfigExists();

    // Read / Write full config.json object
    static QJsonObject loadConfig();
    static bool saveConfig(const QJsonObject& obj);

    // Read / Write checkpoint_path
    static QString getCheckpointPath();
    static bool setCheckpointPath(const QString& path);

    // Read / Write lora_path
    static QString getLoraPath();
    static bool setLoraPath(const QString& path);

    // Read / Write adetailer_path
    static QString getAdetailerPath();
    static bool setAdetailerPath(const QString& path);

    // Read / Write upscaler_path
    static QString getUpscalerPath();
    static bool setUpscalerPath(const QString& path);

    // Scan directory for checkpoint files (*.safetensors, *.gguf, *.ckpt, *.bin)
    static QStringList getCheckpointsInDirectory(const QString& dirPath);

    // Scan directory for ADetailer YOLOv8 detector files (*.safetensors)
    static QStringList getDetectorsInDirectory(const QString& dirPath);

    // Scan directory for Upscaler files (*.safetensors, *.pth, *.bin, *.onnx)
    static QStringList getUpscalersInDirectory(const QString& dirPath);
};
