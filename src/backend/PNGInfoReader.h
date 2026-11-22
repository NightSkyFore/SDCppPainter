#pragma once

#include "SDTypes.h"
#include <QString>
#include <QImage>

struct ParsedPNGInfo {
    QString rawText;
    QString prompt;
    QString negativePrompt;
    int steps = 20;
    QString sampler = "Euler";
    float cfgScale = 7.0f;
    int64_t seed = -1;
    int width = 512;
    int height = 512;
    QString model;
    float denoisingStrength = 0.75f;
    int clipSkip = 1;
};

class PNGInfoReader {
public:
    static ParsedPNGInfo readInfo(const QString& filePath);
    static ParsedPNGInfo parseRawText(const QString& raw);
    static bool saveImageWithInfo(const QString& filePath, const QImage& image, const QString& infoText);
    static QString formatWebUIInfo(const SDGenerationParams& params, int64_t actualSeed, const QString& modelName);
};
