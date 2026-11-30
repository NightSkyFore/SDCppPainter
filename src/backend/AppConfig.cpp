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

QString AppConfig::getCheckpointPath() {
    ensureConfigExists();

    QFile file(getConfigFilePath());
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return QString();
    }

    QByteArray data = file.readAll();
    file.close();

    QJsonDocument doc = QJsonDocument::fromJson(data);
    if (!doc.isObject()) {
        return QString();
    }

    return doc.object().value("checkpoint_path").toString();
}

bool AppConfig::setCheckpointPath(const QString& path) {
    ensureConfigExists();

    QJsonObject obj;
    QFile readFile(getConfigFilePath());
    if (readFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QJsonDocument doc = QJsonDocument::fromJson(readFile.readAll());
        readFile.close();
        if (doc.isObject()) {
            obj = doc.object();
        }
    }

    obj["checkpoint_path"] = path;

    QFile writeFile(getConfigFilePath());
    if (!writeFile.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
        return false;
    }

    writeFile.write(QJsonDocument(obj).toJson(QJsonDocument::Indented));
    writeFile.close();
    return true;
}

QString AppConfig::getLoraPath() {
    ensureConfigExists();

    QFile file(getConfigFilePath());
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return QString();
    }

    QByteArray data = file.readAll();
    file.close();

    QJsonDocument doc = QJsonDocument::fromJson(data);
    if (!doc.isObject()) {
        return QString();
    }

    return doc.object().value("lora_path").toString();
}

bool AppConfig::setLoraPath(const QString& path) {
    ensureConfigExists();

    QJsonObject obj;
    QFile readFile(getConfigFilePath());
    if (readFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QJsonDocument doc = QJsonDocument::fromJson(readFile.readAll());
        readFile.close();
        if (doc.isObject()) {
            obj = doc.object();
        }
    }

    obj["lora_path"] = path;

    QFile writeFile(getConfigFilePath());
    if (!writeFile.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
        return false;
    }

    writeFile.write(QJsonDocument(obj).toJson(QJsonDocument::Indented));
    writeFile.close();
    return true;
}

QStringList AppConfig::getCheckpointsInDirectory(const QString& dirPath) {
    if (dirPath.isEmpty()) {
        return {};
    }

    QDir dir(dirPath);
    if (!dir.exists()) {
        return {};
    }

    QStringList filters = {"*.safetensors", "*.gguf", "*.ckpt", "*.bin"};
    return dir.entryList(filters, QDir::Files, QDir::Name);
}
