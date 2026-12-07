#include "HiresFixWidget.h"
#include "backend/AppConfig.h"
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <cmath>

HiresFixWidget::HiresFixWidget(QWidget* parent)
    : QWidget(parent) {
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(6);

    // Header: Enable checkbox + target resolution badge
    auto* headerLayout = new QHBoxLayout();
    enableCb_ = new QCheckBox("Hires. fix", this);
    enableCb_->setStyleSheet("QCheckBox { font-weight: bold; }");
    targetLabel_ = new QLabel(this);
    targetLabel_->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    headerLayout->addWidget(enableCb_);
    headerLayout->addStretch();
    headerLayout->addWidget(targetLabel_);
    mainLayout->addLayout(headerLayout);

    // Collapsible WebUI-style body
    contentWidget_ = new QWidget(this);
    auto* form = new QFormLayout(contentWidget_);
    form->setContentsMargins(6, 2, 0, 2);
    form->setSpacing(6);

    // Upscaler selector
    upscalerCombo_ = new QComboBox(contentWidget_);
    upscalerCombo_->addItem("Latent", "Latent");
    upscalerCombo_->addItem("Latent (antialiased)", "Latent (antialiased)");
    upscalerCombo_->addItem("Latent (bicubic)", "Latent (bicubic)");
    upscalerCombo_->addItem("Latent (bicubic antialiased)", "Latent (bicubic antialiased)");
    upscalerCombo_->addItem("Latent (nearest)", "Latent (nearest)");
    upscalerCombo_->addItem("Latent (nearest-exact)", "Latent (nearest-exact)");
    upscalerCombo_->addItem("Lanczos", "Lanczos");
    upscalerCombo_->addItem("Nearest", "Nearest");
    upscalerCombo_->addItem("Model (ESRGAN / MoSR)", "Model");
    form->addRow("Upscaler:", upscalerCombo_);

    // Model-backed upscaler subpanel (shown when "Model" is chosen)
    modelPanel_ = new QWidget(contentWidget_);
    auto* modelForm = new QFormLayout(modelPanel_);
    modelForm->setContentsMargins(0, 0, 0, 0);
    modelForm->setSpacing(4);

    auto* modelRow = new QHBoxLayout();
    modelCombo_ = new QComboBox(modelPanel_);
    modelCombo_->setEditable(true);
    modelCombo_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    populateModelCombo();
    browseModelBtn_ = new QPushButton("Browse...", modelPanel_);
    modelRow->addWidget(modelCombo_, 1);
    modelRow->addWidget(browseModelBtn_);
    modelForm->addRow("Upscaler Model:", modelRow);

    tileSizeSpin_ = new QSpinBox(modelPanel_);
    tileSizeSpin_->setRange(32, 1024);
    tileSizeSpin_->setSingleStep(32);
    tileSizeSpin_->setValue(128);
    modelForm->addRow("Tile Size:", tileSizeSpin_);

    modelPanel_->setVisible(false);
    form->addRow(modelPanel_);

    // Hires steps (0 = same as first pass)
    auto* stepsRow = new QHBoxLayout();
    stepsSlider_ = new QSlider(Qt::Horizontal, contentWidget_);
    stepsSlider_->setRange(0, 150);
    stepsSlider_->setValue(0);
    stepsSpin_ = new QSpinBox(contentWidget_);
    stepsSpin_->setRange(0, 150);
    stepsSpin_->setValue(0);
    stepsSpin_->setSpecialValueText("0 (Same)");
    stepsRow->addWidget(stepsSlider_);
    stepsRow->addWidget(stepsSpin_);
    form->addRow("Hires steps:", stepsRow);

    connect(stepsSlider_, &QSlider::valueChanged, stepsSpin_, &QSpinBox::setValue);
    connect(stepsSpin_, QOverload<int>::of(&QSpinBox::valueChanged), stepsSlider_, &QSlider::setValue);

    // Denoising strength
    auto* denoiseRow = new QHBoxLayout();
    denoisingSlider_ = new QSlider(Qt::Horizontal, contentWidget_);
    denoisingSlider_->setRange(0, 100);
    denoisingSlider_->setValue(70);
    denoisingSpin_ = new QDoubleSpinBox(contentWidget_);
    denoisingSpin_->setRange(0.0, 1.0);
    denoisingSpin_->setSingleStep(0.05);
    denoisingSpin_->setValue(0.70);
    denoiseRow->addWidget(denoisingSlider_);
    denoiseRow->addWidget(denoisingSpin_);
    form->addRow("Denoising strength:", denoiseRow);

    connect(denoisingSlider_, &QSlider::valueChanged, this, [this](int v) {
        denoisingSpin_->setValue(v / 100.0);
    });
    connect(denoisingSpin_, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [this](double v) {
        denoisingSlider_->setValue(static_cast<int>(std::round(v * 100.0)));
    });

    // Upscale by
    auto* scaleRow = new QHBoxLayout();
    scaleSlider_ = new QSlider(Qt::Horizontal, contentWidget_);
    scaleSlider_->setRange(100, 400);
    scaleSlider_->setValue(200);
    scaleSpin_ = new QDoubleSpinBox(contentWidget_);
    scaleSpin_->setRange(1.0, 4.0);
    scaleSpin_->setSingleStep(0.05);
    scaleSpin_->setValue(2.0);
    scaleRow->addWidget(scaleSlider_);
    scaleRow->addWidget(scaleSpin_);
    form->addRow("Upscale by:", scaleRow);

    connect(scaleSlider_, &QSlider::valueChanged, this, [this](int v) {
        scaleSpin_->setValue(v / 100.0);
    });
    connect(scaleSpin_, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [this](double v) {
        scaleSlider_->setValue(static_cast<int>(std::round(v * 100.0)));
        updateTargetPreview();
    });

    // Optional Resize width / height to (0 = use scale)
    auto* resizeRow = new QHBoxLayout();
    targetWidthSpin_ = new QSpinBox(contentWidget_);
    targetWidthSpin_->setRange(0, 4096);
    targetWidthSpin_->setSingleStep(64);
    targetWidthSpin_->setValue(0);
    targetWidthSpin_->setSpecialValueText("0 (Auto)");

    targetHeightSpin_ = new QSpinBox(contentWidget_);
    targetHeightSpin_->setRange(0, 4096);
    targetHeightSpin_->setSingleStep(64);
    targetHeightSpin_->setValue(0);
    targetHeightSpin_->setSpecialValueText("0 (Auto)");

    resizeRow->addWidget(new QLabel("W:", contentWidget_));
    resizeRow->addWidget(targetWidthSpin_, 1);
    resizeRow->addWidget(new QLabel("H:", contentWidget_));
    resizeRow->addWidget(targetHeightSpin_, 1);
    form->addRow("Resize to:", resizeRow);

    connect(targetWidthSpin_, QOverload<int>::of(&QSpinBox::valueChanged), this, &HiresFixWidget::updateTargetPreview);
    connect(targetHeightSpin_, QOverload<int>::of(&QSpinBox::valueChanged), this, &HiresFixWidget::updateTargetPreview);

    contentWidget_->setVisible(false);
    mainLayout->addWidget(contentWidget_);

    connect(enableCb_, &QCheckBox::toggled, this, [this](bool checked) {
        contentWidget_->setVisible(checked);
        updateTargetPreview();
    });
    connect(upscalerCombo_, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &HiresFixWidget::onUpscalerChanged);
    connect(browseModelBtn_, &QPushButton::clicked, this, &HiresFixWidget::onBrowseModel);

    updateTargetPreview();
}

void HiresFixWidget::setBaseDimensions(int width, int height) {
    baseWidth_ = width > 0 ? width : 512;
    baseHeight_ = height > 0 ? height : 512;
    updateTargetPreview();
}

void HiresFixWidget::onUpscalerChanged(int index) {
    QString upscaler = upscalerCombo_->itemData(index).toString();
    modelPanel_->setVisible(upscaler == "Model");
}

void HiresFixWidget::populateModelCombo(const QString& selectPath) {
    QString currentSelection = selectPath.isEmpty() ? selectedModelPath() : selectPath;

    modelCombo_->blockSignals(true);
    modelCombo_->clear();
    modelCombo_->addItem("None", QString());

    QString upDir = AppConfig::getUpscalerPath();
    if (!upDir.isEmpty()) {
        QStringList files = AppConfig::getUpscalersInDirectory(upDir);
        for (const QString& fileName : files) {
            modelCombo_->addItem(fileName, QDir(upDir).filePath(fileName));
        }
    }

    if (!currentSelection.isEmpty()) {
        int idx = modelCombo_->findData(currentSelection);
        if (idx >= 0) {
            modelCombo_->setCurrentIndex(idx);
        } else {
            modelCombo_->setEditText(currentSelection);
        }
    } else {
        modelCombo_->setCurrentIndex(0);
    }
    modelCombo_->blockSignals(false);
}

QString HiresFixWidget::selectedModelPath() const {
    if (!modelCombo_) return QString();
    int idx = modelCombo_->currentIndex();
    QString text = modelCombo_->currentText().trimmed();
    if (text.isEmpty() || text == "None") {
        return QString();
    }
    if (idx >= 0 && modelCombo_->itemText(idx) == text) {
        QString dataPath = modelCombo_->itemData(idx).toString().trimmed();
        if (!dataPath.isEmpty()) {
            return dataPath;
        }
    }
    return text;
}

void HiresFixWidget::refreshUpscalerModels() {
    populateModelCombo();
}

void HiresFixWidget::onBrowseModel() {
    QString startDir = AppConfig::getUpscalerPath();
    if (startDir.isEmpty() || !QDir(startDir).exists()) {
        startDir = QDir::homePath();
    }

    QString file = QFileDialog::getOpenFileName(
        this,
        "Select Hires Upscaler Model",
        startDir,
        "Model Files (*.safetensors *.pth *.bin *.onnx);;All Files (*)");
    if (file.isEmpty()) {
        return;
    }

    if (AppConfig::getUpscalerPath().isEmpty()) {
        QFileInfo fi(file);
        AppConfig::setUpscalerPath(fi.absolutePath());
    }

    populateModelCombo(file);
}

void HiresFixWidget::updateTargetPreview() {
    int outW = targetWidthSpin_->value();
    int outH = targetHeightSpin_->value();
    if (outW > 0 && outH == 0) {
        outH = outW;
    } else if (outH > 0 && outW == 0) {
        outW = outH;
    } else if (outW == 0 && outH == 0) {
        double scale = scaleSpin_->value();
        outW = static_cast<int>(std::round(baseWidth_ * scale));
        outH = static_cast<int>(std::round(baseHeight_ * scale));
    }

    targetLabel_->setText(QString("Target: %1 x %2").arg(outW).arg(outH));
    targetLabel_->setStyleSheet(enableCb_->isChecked() ? "color: #90caf9; font-weight: bold;" : "color: #888;");
}

SDHiresConfig HiresFixWidget::getConfig() const {
    SDHiresConfig cfg;
    cfg.enabled = enableCb_->isChecked();
    cfg.upscaler = upscalerCombo_->currentData().toString();
    cfg.model_path = selectedModelPath();
    cfg.upscale_tile_size = tileSizeSpin_->value();
    cfg.steps = stepsSpin_->value();
    cfg.denoising_strength = static_cast<float>(denoisingSpin_->value());
    cfg.scale = static_cast<float>(scaleSpin_->value());
    cfg.target_width = targetWidthSpin_->value();
    cfg.target_height = targetHeightSpin_->value();
    return cfg;
}
