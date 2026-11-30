#pragma once

#include <QString>
#include <QStringList>
#include <vector>

struct LoraItem {
    QString loraType = "Default";   // Category, e.g. "General", "Style", "Person"
    QString collection;             // Optional collection name, e.g. "GuoHua", "Genshin"
    QString name;                   // LoRA display name
    QString filename;               // File name, e.g. "MoXinV1.safetensors"
    float weight = 1.0f;            // Default 1.0, minimum of weightScope
    QString weightScope;            // Optional range, e.g. "0.1~0.85"
    QString CfgScale;               // Optional CFG scale, e.g. "1.5", "3~11"
    QStringList triggerWords;       // List of trigger words / prompts
};

class LoraLoader {
public:
    // Load from directory: looks for lora.txt, then lora.json, else scans folder
    static std::vector<LoraItem> loadFromPath(const QString& loraDirPath);

    // Parsers
    static std::vector<LoraItem> parseLoraTxt(const QString& filePath);
    static std::vector<LoraItem> parseLoraJson(const QString& filePath);
    static std::vector<LoraItem> scanDirectory(const QString& dirPath);

    // Weight helper: extracts minimum value from weightScope string
    static float parseMinWeight(const QString& scope, float defaultVal = 1.0f);
};
