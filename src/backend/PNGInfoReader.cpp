#include "PNGInfoReader.h"
#include <QImageReader>
#include <QImageWriter>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QFileInfo>

ParsedPNGInfo PNGInfoReader::readInfo(const QString& filePath) {
    ParsedPNGInfo info;
    QImageReader reader(filePath);
    if (!reader.canRead()) {
        return info;
    }

    // Try reading text keys from PNG metadata
    QStringList keys = reader.textKeys();
    QString foundText;
    for (const QString& key : keys) {
        if (key.compare("parameters", Qt::CaseInsensitive) == 0 ||
            key.compare("Comment", Qt::CaseInsensitive) == 0 ||
            key.compare("Description", Qt::CaseInsensitive) == 0) {
            foundText = reader.text(key);
            break;
        }
    }

    if (foundText.isEmpty() && !keys.isEmpty()) {
        foundText = reader.text(keys.first());
    }

    if (!foundText.isEmpty()) {
        info = parseRawText(foundText);
    }

    // Also get the image dimensions directly
    QSize sz = reader.size();
    if (info.width <= 0) info.width = sz.width();
    if (info.height <= 0) info.height = sz.height();

    return info;
}

ParsedPNGInfo PNGInfoReader::parseRawText(const QString& raw) {
    ParsedPNGInfo info;
    info.rawText = raw;

    // Check if JSON format
    QJsonDocument doc = QJsonDocument::fromJson(raw.toUtf8());
    if (!doc.isNull() && doc.isObject()) {
        QJsonObject root = doc.object();
        info.prompt = root.value("prompt").toString();
        info.negativePrompt = root.value("negative_prompt").toString();
        info.width = root.value("width").toInt(512);
        info.height = root.value("height").toInt(512);
        info.seed = root.value("seed").toVariant().toLongLong();
        info.model = root.value("model").toString();

        if (root.contains("sample_params")) {
            QJsonObject sp = root.value("sample_params").toObject();
            info.sampler = sp.value("sample_method").toString("euler");
            info.steps = sp.value("sample_steps").toInt(20);
            info.cfgScale = static_cast<float>(sp.value("cfg_scale").toDouble(7.0));
        }
        return info;
    }

    // AUTOMATIC1111 WebUI format
    // Positive prompt is followed optionally by "\nNegative prompt: ..."
    // followed by "\nSteps: ..., Sampler: ..., CFG scale: ..., Seed: ..., Size: ...x..."
    QString text = raw.trimmed();

    int negIndex = text.indexOf("Negative prompt:");
    int stepsIndex = text.indexOf(QRegularExpression("\\bSteps:\\s*\\d+"));

    if (negIndex != -1) {
        info.prompt = text.left(negIndex).trimmed();
        if (stepsIndex != -1 && stepsIndex > negIndex) {
            int negStart = negIndex + QString("Negative prompt:").length();
            info.negativePrompt = text.mid(negStart, stepsIndex - negStart).trimmed();
        } else {
            info.negativePrompt = text.mid(negIndex + QString("Negative prompt:").length()).trimmed();
        }
    } else if (stepsIndex != -1) {
        info.prompt = text.left(stepsIndex).trimmed();
    } else {
        info.prompt = text;
    }

    // Parse params line
    if (stepsIndex != -1) {
        QString paramsLine = text.mid(stepsIndex);

        auto matchInt = [&](const QString& pattern, int defaultVal) {
            QRegularExpression re(pattern, QRegularExpression::CaseInsensitiveOption);
            QRegularExpressionMatch m = re.match(paramsLine);
            return m.hasMatch() ? m.captured(1).toInt() : defaultVal;
        };

        auto matchLong = [&](const QString& pattern, int64_t defaultVal) {
            QRegularExpression re(pattern, QRegularExpression::CaseInsensitiveOption);
            QRegularExpressionMatch m = re.match(paramsLine);
            return m.hasMatch() ? m.captured(1).toLongLong() : defaultVal;
        };

        auto matchFloat = [&](const QString& pattern, float defaultVal) {
            QRegularExpression re(pattern, QRegularExpression::CaseInsensitiveOption);
            QRegularExpressionMatch m = re.match(paramsLine);
            return m.hasMatch() ? m.captured(1).toFloat() : defaultVal;
        };

        auto matchString = [&](const QString& pattern, const QString& defaultVal) {
            QRegularExpression re(pattern, QRegularExpression::CaseInsensitiveOption);
            QRegularExpressionMatch m = re.match(paramsLine);
            return m.hasMatch() ? m.captured(1).trimmed() : defaultVal;
        };

        info.steps = matchInt("Steps:\\s*(\\d+)", 20);
        info.sampler = matchString("Sampler:\\s*([^,]+)", "Euler");
        info.cfgScale = matchFloat("CFG scale:\\s*([0-9.]+)", 7.0f);
        info.seed = matchLong("Seed:\\s*([0-9-]+)", -1);
        info.model = matchString("Model:\\s*([^,]+)", "");
        info.denoisingStrength = matchFloat("Denoising strength:\\s*([0-9.]+)", 0.75f);
        info.clipSkip = matchInt("Clip skip:\\s*(\\d+)", 1);

        QRegularExpression sizeRe("Size:\\s*(\\d+)x(\\d+)", QRegularExpression::CaseInsensitiveOption);
        QRegularExpressionMatch sizeMatch = sizeRe.match(paramsLine);
        if (sizeMatch.hasMatch()) {
            info.width = sizeMatch.captured(1).toInt();
            info.height = sizeMatch.captured(2).toInt();
        }
    }

    return info;
}

bool PNGInfoReader::saveImageWithInfo(const QString& filePath, const QImage& image, const QString& infoText) {
    QImage img = image;
    if (!infoText.isEmpty()) {
        img.setText("parameters", infoText);
    }
    QImageWriter writer(filePath, "PNG");
    return writer.write(img);
}

QString PNGInfoReader::formatWebUIInfo(const SDGenerationParams& params, int64_t actualSeed, const QString& modelName) {
    QString out = params.prompt;
    if (!params.negative_prompt.isEmpty()) {
        out += "\nNegative prompt: " + params.negative_prompt;
    }

    QString paramsLine = QString("\nSteps: %1, Sampler: %2, CFG scale: %3, Seed: %4, Size: %5x%6")
        .arg(params.steps)
        .arg(params.sample_method)
        .arg(params.cfg_scale)
        .arg(actualSeed)
        .arg(params.width)
        .arg(params.height);

    if (!modelName.isEmpty()) {
        paramsLine += ", Model: " + modelName;
    }
    if (params.is_img2img) {
        paramsLine += QString(", Denoising strength: %1").arg(params.strength);
    }
    if (params.clip_skip > 1) {
        paramsLine += QString(", Clip skip: %1").arg(params.clip_skip);
    }

    out += paramsLine;
    return out;
}
