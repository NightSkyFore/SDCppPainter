#include "SettingsDialog.h"
#include "backend/AppConfig.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QHeaderView>
#include <QFileDialog>
#include <QMessageBox>
#include <QDir>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QLabel>
#include <QSet>
#include <QStringList>

namespace {
QString jsonValueToDisplay(const QJsonValue& val) {
    if (val.isString()) {
        return val.toString();
    }
    if (val.isBool()) {
        return val.toBool() ? "true" : "false";
    }
    if (val.isDouble()) {
        return QString::number(val.toDouble(), 'g', 15);
    }
    if (val.isNull() || val.isUndefined()) {
        return "null";
    }
    if (val.isArray()) {
        return QString::fromUtf8(QJsonDocument(val.toArray()).toJson(QJsonDocument::Compact));
    }
    if (val.isObject()) {
        return QString::fromUtf8(QJsonDocument(val.toObject()).toJson(QJsonDocument::Compact));
    }
    return QString();
}

// Parse valid JSON literals/containers back to typed QJsonValue; otherwise preserve as string.
QJsonValue displayToJsonValue(const QString& text) {
    QString trimmed = text.trimmed();
    if (trimmed.isEmpty()) {
        return QJsonValue(QString());
    }

    QByteArray wrapped = "{\"v\":" + trimmed.toUtf8() + "}";
    QJsonParseError err{};
    QJsonDocument doc = QJsonDocument::fromJson(wrapped, &err);
    if (err.error == QJsonParseError::NoError && doc.isObject()) {
        return doc.object().value("v");
    }
    return QJsonValue(text);
}
} // namespace

SettingsDialog::SettingsDialog(QWidget* parent)
    : QDialog(parent) {
    setupUi();
    loadFromConfig();
    resize(680, 460);
}

void SettingsDialog::setupUi() {
    setWindowTitle("Settings - config.json");

    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(10, 10, 10, 10);
    mainLayout->setSpacing(8);

    // Config file location banner
    auto* fileLayout = new QHBoxLayout();
    fileLayout->addWidget(new QLabel("Config File:", this));
    configFilePathEdit_ = new QLineEdit(AppConfig::getConfigFilePath(), this);
    configFilePathEdit_->setReadOnly(true);
    configFilePathEdit_->setStyleSheet("color: #aaa;");
    fileLayout->addWidget(configFilePathEdit_, 1);
    mainLayout->addLayout(fileLayout);

    // Path Configuration Group
    auto* pathsBox = new QGroupBox("Directory Settings", this);
    auto* pathsForm = new QFormLayout(pathsBox);
    pathsForm->setSpacing(8);

    auto makeDirRow = [this](QLineEdit*& edit, QPushButton*& btn, const QString& placeholder) {
        auto* row = new QHBoxLayout();
        edit = new QLineEdit(this);
        edit->setPlaceholderText(placeholder);
        edit->setClearButtonEnabled(true);
        btn = new QPushButton("Browse...", this);
        row->addWidget(edit, 1);
        row->addWidget(btn);
        return row;
    };

    pathsForm->addRow("checkpoint_path:",
                      makeDirRow(checkpointPathEdit_, browseCheckpointBtn_, "Directory containing checkpoint models"));
    pathsForm->addRow("lora_path:",
                      makeDirRow(loraPathEdit_, browseLoraBtn_, "Directory containing LoRA models / lora.txt / lora.json"));
    pathsForm->addRow("adetailer_path:",
                      makeDirRow(adetailerPathEdit_, browseAdetailerBtn_, "Directory containing ADetailer YOLOv8 detector .safetensors files"));
    pathsForm->addRow("upscaler_path:",
                      makeDirRow(upscalerPathEdit_, browseUpscalerBtn_, "Directory containing Hires / ESRGAN upscaler models"));
    mainLayout->addWidget(pathsBox);

    // Custom / Additional entries in config.json
    auto* extraBox = new QGroupBox("Additional config.json Entries", this);
    auto* extraLayout = new QVBoxLayout(extraBox);

    extraTable_ = new QTableWidget(0, 2, this);
    extraTable_->setHorizontalHeaderLabels({"Key", "Value"});
    extraTable_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Interactive);
    extraTable_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    extraTable_->setColumnWidth(0, 200);
    extraTable_->verticalHeader()->setVisible(false);
    extraTable_->setSelectionBehavior(QAbstractItemView::SelectRows);
    extraLayout->addWidget(extraTable_, 1);

    auto* extraBtnLayout = new QHBoxLayout();
    addEntryBtn_ = new QPushButton("+ Add Entry", this);
    removeEntryBtn_ = new QPushButton("- Remove Selected", this);
    extraBtnLayout->addWidget(addEntryBtn_);
    extraBtnLayout->addWidget(removeEntryBtn_);
    extraBtnLayout->addStretch();
    extraLayout->addLayout(extraBtnLayout);

    mainLayout->addWidget(extraBox, 1);

    // Dialog action buttons
    auto* bottomLayout = new QHBoxLayout();
    reloadBtn_ = new QPushButton("↻ Reload", this);
    saveBtn_ = new QPushButton("Save", this);
    saveBtn_->setStyleSheet("QPushButton { font-weight: bold; background-color: #2e7d32; color: white; padding: 5px 14px; } QPushButton:hover { background-color: #388e3c; }");
    cancelBtn_ = new QPushButton("Cancel", this);

    bottomLayout->addWidget(reloadBtn_);
    bottomLayout->addStretch();
    bottomLayout->addWidget(cancelBtn_);
    bottomLayout->addWidget(saveBtn_);
    mainLayout->addLayout(bottomLayout);

    connect(browseCheckpointBtn_, &QPushButton::clicked, this, &SettingsDialog::onBrowseCheckpointDir);
    connect(browseLoraBtn_, &QPushButton::clicked, this, &SettingsDialog::onBrowseLoraDir);
    connect(browseAdetailerBtn_, &QPushButton::clicked, this, &SettingsDialog::onBrowseAdetailerDir);
    connect(browseUpscalerBtn_, &QPushButton::clicked, this, &SettingsDialog::onBrowseUpscalerDir);
    connect(addEntryBtn_, &QPushButton::clicked, this, &SettingsDialog::onAddEntryClicked);
    connect(removeEntryBtn_, &QPushButton::clicked, this, &SettingsDialog::onRemoveEntryClicked);
    connect(reloadBtn_, &QPushButton::clicked, this, &SettingsDialog::onReloadClicked);
    connect(cancelBtn_, &QPushButton::clicked, this, &QDialog::reject);
    connect(saveBtn_, &QPushButton::clicked, this, &SettingsDialog::onSaveClicked);
}

void SettingsDialog::loadFromConfig() {
    QJsonObject obj = AppConfig::loadConfig();
    checkpointPathEdit_->setText(obj.value("checkpoint_path").toString());
    loraPathEdit_->setText(obj.value("lora_path").toString());
    adetailerPathEdit_->setText(obj.value("adetailer_path").toString());
    upscalerPathEdit_->setText(obj.value("upscaler_path").toString());

    extraTable_->setRowCount(0);
    for (auto it = obj.constBegin(); it != obj.constEnd(); ++it) {
        if (it.key() == "checkpoint_path" || it.key() == "lora_path" ||
            it.key() == "adetailer_path" || it.key() == "upscaler_path") {
            continue;
        }
        int row = extraTable_->rowCount();
        extraTable_->insertRow(row);
        extraTable_->setItem(row, 0, new QTableWidgetItem(it.key()));
        extraTable_->setItem(row, 1, new QTableWidgetItem(jsonValueToDisplay(it.value())));
    }
}

void SettingsDialog::browseDirectory(QLineEdit* targetEdit, const QString& title) {
    QString startDir = targetEdit->text().trimmed();
    if (startDir.isEmpty() || !QDir(startDir).exists()) {
        startDir = QDir::homePath();
    }

    QString dir = QFileDialog::getExistingDirectory(this, title, startDir);
    if (!dir.isEmpty()) {
        targetEdit->setText(dir);
    }
}

void SettingsDialog::onBrowseCheckpointDir() {
    browseDirectory(checkpointPathEdit_, "Select Checkpoint Directory");
}

void SettingsDialog::onBrowseLoraDir() {
    browseDirectory(loraPathEdit_, "Select LoRA Directory");
}

void SettingsDialog::onBrowseAdetailerDir() {
    browseDirectory(adetailerPathEdit_, "Select ADetailer Detector Directory");
}

void SettingsDialog::onBrowseUpscalerDir() {
    browseDirectory(upscalerPathEdit_, "Select Upscaler Directory");
}

void SettingsDialog::onAddEntryClicked() {
    int row = extraTable_->rowCount();
    extraTable_->insertRow(row);
    auto* keyItem = new QTableWidgetItem();
    auto* valItem = new QTableWidgetItem();
    extraTable_->setItem(row, 0, keyItem);
    extraTable_->setItem(row, 1, valItem);
    extraTable_->setCurrentCell(row, 0);
    extraTable_->editItem(keyItem);
}

void SettingsDialog::onRemoveEntryClicked() {
    int row = extraTable_->currentRow();
    if (row >= 0 && row < extraTable_->rowCount()) {
        extraTable_->removeRow(row);
    }
}

void SettingsDialog::onReloadClicked() {
    loadFromConfig();
}

void SettingsDialog::onSaveClicked() {
    QString checkpointDir = checkpointPathEdit_->text().trimmed();
    QString loraDir = loraPathEdit_->text().trimmed();
    QString adetailerDir = adetailerPathEdit_->text().trimmed();
    QString upscalerDir = upscalerPathEdit_->text().trimmed();

    QStringList missingDirs;
    if (!checkpointDir.isEmpty() && !QDir(checkpointDir).exists()) {
        missingDirs << QString("checkpoint_path: %1").arg(checkpointDir);
    }
    if (!loraDir.isEmpty() && !QDir(loraDir).exists()) {
        missingDirs << QString("lora_path: %1").arg(loraDir);
    }
    if (!adetailerDir.isEmpty() && !QDir(adetailerDir).exists()) {
        missingDirs << QString("adetailer_path: %1").arg(adetailerDir);
    }
    if (!upscalerDir.isEmpty() && !QDir(upscalerDir).exists()) {
        missingDirs << QString("upscaler_path: %1").arg(upscalerDir);
    }
    if (!missingDirs.isEmpty()) {
        auto reply = QMessageBox::question(
            this,
            "Directory Not Found",
            QString("The following configured directories do not exist:\n%1\n\nSave anyway?")
                .arg(missingDirs.join("\n")),
            QMessageBox::Yes | QMessageBox::No,
            QMessageBox::No);
        if (reply != QMessageBox::Yes) {
            return;
        }
    }

    QJsonObject newObj;
    if (!checkpointDir.isEmpty()) {
        newObj["checkpoint_path"] = checkpointDir;
    }
    if (!loraDir.isEmpty()) {
        newObj["lora_path"] = loraDir;
    }
    if (!adetailerDir.isEmpty()) {
        newObj["adetailer_path"] = adetailerDir;
    }
    if (!upscalerDir.isEmpty()) {
        newObj["upscaler_path"] = upscalerDir;
    }

    QSet<QString> seenKeys;
    for (int r = 0; r < extraTable_->rowCount(); ++r) {
        auto* keyItem = extraTable_->item(r, 0);
        auto* valItem = extraTable_->item(r, 1);
        QString key = keyItem ? keyItem->text().trimmed() : QString();
        QString valStr = valItem ? valItem->text() : QString();

        if (key.isEmpty() && valStr.trimmed().isEmpty()) {
            continue;
        }
        if (key.isEmpty()) {
            QMessageBox::warning(this, "Invalid Entry",
                                 QString("Row %1 has a value without a key.").arg(r + 1));
            return;
        }
        if (key == "checkpoint_path" || key == "lora_path" ||
            key == "adetailer_path" || key == "upscaler_path") {
            QMessageBox::warning(this, "Reserved Key",
                                 QString("Please configure '%1' in the Directory Settings section above.").arg(key));
            return;
        }
        if (seenKeys.contains(key)) {
            QMessageBox::warning(this, "Duplicate Key",
                                 QString("Duplicate key '%1' in Additional Entries.").arg(key));
            return;
        }
        seenKeys.insert(key);
        newObj[key] = displayToJsonValue(valStr);
    }

    if (!AppConfig::saveConfig(newObj)) {
        QMessageBox::critical(this, "Save Error",
                              QString("Failed to write configuration to %1").arg(AppConfig::getConfigFilePath()));
        return;
    }

    accept();
}
