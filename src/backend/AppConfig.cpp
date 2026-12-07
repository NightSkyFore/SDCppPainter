#include "AppConfig.h"
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>

QString AppConfig::getConfigDirPath() {
#ifdef _WIN32
    return QCoreApplication::applicationDirPath() + "/SDCppPainterConfig";
#else
    return QDir::homePath() + "/.config/SDCppPainterConfig";
#endif
}

QString AppConfig::getConfigFilePath() {
    return getConfigDirPath() + "/config.json";
}

void AppConfig::ensureConfigExists() {
    QString dirPath = getConfigDirPath();
    QDir dir(dirPath);
    if (!dir.exists()) {
        dir.mkpath(".");
    }

    QString filePath = getConfigFilePath();
    QFile file(filePath);
    if (!file.exists()) {
        if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
            file.write("{\n}\n");
            file.close();
        }
    }
}

QJsonObject AppConfig::loadConfig() {
    ensureConfigExists();

    QFile file(getConfigFilePath());
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return QJsonObject();
    }

    QByteArray data = file.readAll();
    file.close();

    QJsonDocument doc = QJsonDocument::fromJson(data);
    return doc.isObject() ? doc.object() : QJsonObject();
}

bool AppConfig::saveConfig(const QJsonObject& obj) {
    ensureConfigExists();

    QFile writeFile(getConfigFilePath());
    if (!writeFile.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
        return false;
    }

    writeFile.write(QJsonDocument(obj).toJson(QJsonDocument::Indented));
    writeFile.close();
    return true;
}

QString AppConfig::getCheckpointPath() {
    return loadConfig().value("checkpoint_path").toString();
}

bool AppConfig::setCheckpointPath(const QString& path) {
    QJsonObject obj = loadConfig();
    obj["checkpoint_path"] = path;
    return saveConfig(obj);
}

QString AppConfig::getLoraPath() {
    return loadConfig().value("lora_path").toString();
}

bool AppConfig::setLoraPath(const QString& path) {
    QJsonObject obj = loadConfig();
    obj["lora_path"] = path;
    return saveConfig(obj);
}

QString AppConfig::getAdetailerPath() {
    return loadConfig().value("adetailer_path").toString();
}

bool AppConfig::setAdetailerPath(const QString& path) {
    QJsonObject obj = loadConfig();
    obj["adetailer_path"] = path;
    return saveConfig(obj);
}

QString AppConfig::getUpscalerPath() {
    return loadConfig().value("upscaler_path").toString();
}

bool AppConfig::setUpscalerPath(const QString& path) {
    QJsonObject obj = loadConfig();
    obj["upscaler_path"] = path;
    return saveConfig(obj);
}

namespace {
QStringList listFilteredFiles(const QString& dirPath, const QStringList& filters) {
    if (dirPath.isEmpty()) {
        return {};
    }

    QDir dir(dirPath);
    if (!dir.exists()) {
        return {};
    }

    return dir.entryList(filters, QDir::Files, QDir::Name);
}
} // namespace

QStringList AppConfig::getCheckpointsInDirectory(const QString& dirPath) {
    return listFilteredFiles(dirPath, {"*.safetensors", "*.gguf", "*.ckpt", "*.bin"});
}

QStringList AppConfig::getDetectorsInDirectory(const QString& dirPath) {
    return listFilteredFiles(dirPath, {"*.safetensors"});
}

QStringList AppConfig::getUpscalersInDirectory(const QString& dirPath) {
    return listFilteredFiles(dirPath, {"*.safetensors", "*.pth", "*.bin", "*.onnx"});
}
