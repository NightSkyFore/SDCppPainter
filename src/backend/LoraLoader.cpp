#include "LoraLoader.h"
#include <QFile>
#include <QTextStream>
#include <QDir>
#include <QFileInfo>
#include <QRegularExpression>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <algorithm>

float LoraLoader::parseMinWeight(const QString& scope, float defaultVal) {
    if (scope.trimmed().isEmpty()) {
        return defaultVal;
    }

    // Match all numbers including negative and floating point values
    QRegularExpression numRe(R"([-+]?[0-9]*\.?[0-9]+)");
    QRegularExpressionMatchIterator it = numRe.globalMatch(scope);

    std::vector<float> values;
    while (it.hasNext()) {
        QRegularExpressionMatch match = it.next();
        bool ok = false;
        float val = match.captured(0).toFloat(&ok);
        if (ok) {
            values.push_back(val);
        }
    }

    if (values.empty()) {
        return defaultVal;
    }

    return *std::min_element(values.begin(), values.end());
}

std::vector<LoraItem> LoraLoader::parseLoraTxt(const QString& filePath) {
    std::vector<LoraItem> items;
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return items;
    }

    QTextStream in(&file);
    QString currentType = "Default";
    LoraItem* currentItem = nullptr;

    const QStringList extensions = {".safetensors", ".gguf", ".ckpt", ".pt", ".bin"};

    QRegularExpression sectionRe(R"(^----[【\[](.*?)[】\]]----|^----(.*?)----)");
    QRegularExpression bracketRe(R"(\[(.*?)\])");

    while (!in.atEnd()) {
        QString line = in.readLine().trimmed();
        if (line.isEmpty()) {
            continue;
        }

        // Section header check, e.g. ----【Style】----
        QRegularExpressionMatch sectionMatch = sectionRe.match(line);
        if (sectionMatch.hasMatch()) {
            QString sec = sectionMatch.captured(1);
            if (sec.isEmpty()) sec = sectionMatch.captured(2);
            currentType = sec.trimmed();
            currentItem = nullptr;
            continue;
        }

        // LoRA entry header check, starts with [
        if (line.startsWith('[')) {
            QRegularExpressionMatchIterator bIt = bracketRe.globalMatch(line);
            QStringList brackets;
            while (bIt.hasNext()) {
                brackets.append(bIt.next().captured(1).trimmed());
            }

            int fileIdx = -1;
            for (int i = 0; i < brackets.size(); ++i) {
                QString bLower = brackets[i].toLower();
                for (const QString& ext : extensions) {
                    if (bLower.endsWith(ext)) {
                        fileIdx = i;
                        break;
                    }
                }
                if (fileIdx != -1) break;
            }

            if (fileIdx != -1) {
                QString filename = brackets[fileIdx];
                QString collection;
                QString name;

                if (fileIdx == 1) {
                    name = brackets[0];
                } else if (fileIdx >= 2) {
                    collection = brackets[0];
                    name = brackets[1];
                } else {
                    name = filename;
                }

                float weight = 1.0f;
                QString weightScope;
                QString cfgScale;

                for (int i = fileIdx + 1; i < brackets.size(); ++i) {
                    QString extra = brackets[i];
                    QString extraLower = extra.toLower();
                    if (extraLower.startsWith("weight:")) {
                        weightScope = extra.mid(7).trimmed();
                        weight = parseMinWeight(weightScope, 1.0f);
                    } else if (extraLower.startsWith("cfg scale:") || extraLower.startsWith("cfg:")) {
                        int colonIdx = extra.indexOf(':');
                        if (colonIdx != -1) {
                            cfgScale = extra.mid(colonIdx + 1).trimmed();
                        }
                    }
                }

                LoraItem item;
                item.loraType = currentType;
                item.collection = collection;
                item.name = name;
                item.filename = filename;
                item.weight = weight;
                item.weightScope = weightScope;
                item.CfgScale = cfgScale;

                items.push_back(item);
                currentItem = &items.back();
                continue;
            }
        }

        // Trigger words line
        if (currentItem != nullptr && !line.startsWith('#')) {
            QStringList parts = line.split(',');
            for (QString part : parts) {
                part = part.trimmed();
                if (!part.isEmpty() && !currentItem->triggerWords.contains(part)) {
                    currentItem->triggerWords.append(part);
                }
            }
        }
    }

    file.close();
    return items;
}

std::vector<LoraItem> LoraLoader::parseLoraJson(const QString& filePath) {
    std::vector<LoraItem> items;
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return items;
    }

    QByteArray data = file.readAll();
    file.close();

    QJsonDocument doc = QJsonDocument::fromJson(data);
    if (doc.isNull()) {
        return items;
    }

    auto parseObject = [](const QJsonObject& obj, const QString& defaultType) {
        LoraItem item;
        item.loraType = obj.value("loraType").toString(defaultType);
        item.collection = obj.value("collection").toString();
        item.name = obj.value("name").toString();
        item.filename = obj.value("filename").toString();
        item.weightScope = obj.value("weightScope").toString();
        item.CfgScale = obj.value("CfgScale").toString();

        if (obj.contains("weight")) {
            item.weight = static_cast<float>(obj.value("weight").toDouble(1.0));
        } else if (!item.weightScope.isEmpty()) {
            item.weight = parseMinWeight(item.weightScope, 1.0f);
        } else {
            item.weight = 1.0f;
        }

        if (obj.value("triggerWords").isArray()) {
            for (const auto& w : obj.value("triggerWords").toArray()) {
                QString tw = w.toString().trimmed();
                if (!tw.isEmpty()) item.triggerWords.append(tw);
            }
        } else if (obj.value("triggerWords").isString()) {
            QStringList parts = obj.value("triggerWords").toString().split(',');
            for (QString p : parts) {
                p = p.trimmed();
                if (!p.isEmpty()) item.triggerWords.append(p);
            }
        }
        return item;
    };

    if (doc.isArray()) {
        for (const auto& val : doc.array()) {
            if (val.isObject()) {
                items.push_back(parseObject(val.toObject(), "Default"));
            }
        }
    } else if (doc.isObject()) {
        QJsonObject root = doc.object();
        if (root.contains("loras") && root.value("loras").isArray()) {
            for (const auto& val : root.value("loras").toArray()) {
                if (val.isObject()) {
                    items.push_back(parseObject(val.toObject(), "Default"));
                }
            }
        } else {
            // Grouped by categories: { "Style": [...], "Character": [...] }
            for (auto it = root.begin(); it != root.end(); ++it) {
                QString cat = it.key();
                if (it.value().isArray()) {
                    for (const auto& val : it.value().toArray()) {
                        if (val.isObject()) {
                            items.push_back(parseObject(val.toObject(), cat));
                        }
                    }
                }
            }
        }
    }

    return items;
}

std::vector<LoraItem> LoraLoader::scanDirectory(const QString& dirPath) {
    std::vector<LoraItem> items;
    if (dirPath.isEmpty()) return items;

    QDir dir(dirPath);
    if (!dir.exists()) return items;

    QStringList filters = {"*.safetensors", "*.gguf", "*.ckpt", "*.pt", "*.bin"};
    QFileInfoList list = dir.entryInfoList(filters, QDir::Files, QDir::Name);

    for (const QFileInfo& fi : list) {
        LoraItem item;
        item.loraType = "Scanned";
        item.filename = fi.fileName();
        item.name = fi.completeBaseName();
        item.weight = 1.0f;
        items.push_back(item);
    }

    return items;
}

std::vector<LoraItem> LoraLoader::loadFromPath(const QString& loraDirPath) {
    if (loraDirPath.isEmpty()) {
        return {};
    }

    QDir dir(loraDirPath);
    if (!dir.exists()) {
        return {};
    }

    QString txtPath = dir.filePath("lora.txt");
    if (QFile::exists(txtPath)) {
        return parseLoraTxt(txtPath);
    }

    QString jsonPath = dir.filePath("lora.json");
    if (QFile::exists(jsonPath)) {
        return parseLoraJson(jsonPath);
    }

    return scanDirectory(loraDirPath);
}
