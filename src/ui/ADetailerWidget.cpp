#include "ADetailerWidget.h"
#include "backend/AppConfig.h"
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QToolButton>
#include <QVBoxLayout>

ADetailerWidget::ADetailerWidget(QWidget* parent)
    : QWidget(parent) {
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(6);

    enableCb_ = new QCheckBox("Enable ADetailer", this);
    mainLayout->addWidget(enableCb_);

    tabWidget_ = new QTabWidget(this);
    slots_.resize(2);
    tabWidget_->addTab(createSlotTab(0, true), "1st");
    tabWidget_->addTab(createSlotTab(1, false), "2nd");
    tabWidget_->setEnabled(false);
    mainLayout->addWidget(tabWidget_);

    connect(enableCb_, &QCheckBox::toggled, tabWidget_, &QWidget::setEnabled);
}

QWidget* ADetailerWidget::createCollapsibleSection(const QString& title, QWidget* content, bool initiallyOpen, QWidget* parent) {
    auto* container = new QWidget(parent);
    auto* layout = new QVBoxLayout(container);
    layout->setContentsMargins(0, 2, 0, 2);
    layout->setSpacing(4);

    auto* toggleBtn = new QToolButton(container);
    toggleBtn->setText(title);
    toggleBtn->setCheckable(true);
    toggleBtn->setChecked(initiallyOpen);
    toggleBtn->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    toggleBtn->setArrowType(initiallyOpen ? Qt::DownArrow : Qt::RightArrow);
    toggleBtn->setStyleSheet("QToolButton { border: none; font-weight: bold; color: #cfd8dc; text-align: left; }");

    content->setVisible(initiallyOpen);
    layout->addWidget(toggleBtn);
    layout->addWidget(content);

    connect(toggleBtn, &QToolButton::toggled, container, [toggleBtn, content](bool checked) {
        toggleBtn->setArrowType(checked ? Qt::DownArrow : Qt::RightArrow);
        content->setVisible(checked);
    });

    return container;
}

QWidget* ADetailerWidget::createSlotTab(int index, bool defaultSlotEnabled) {
    auto* page = new QWidget(tabWidget_);
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(6, 6, 6, 6);
    layout->setSpacing(6);

    SlotWidgets& sw = slots_[index];

    sw.enableCb = new QCheckBox(QString("Enable pass %1").arg(index + 1), page);
    sw.enableCb->setChecked(defaultSlotEnabled);
    layout->addWidget(sw.enableCb);

    auto* body = new QWidget(page);
    auto* bodyLayout = new QVBoxLayout(body);
    bodyLayout->setContentsMargins(0, 0, 0, 0);
    bodyLayout->setSpacing(6);
    body->setEnabled(defaultSlotEnabled);
    connect(sw.enableCb, &QCheckBox::toggled, body, &QWidget::setEnabled);

    // Detector Model
    auto* modelRow = new QHBoxLayout();
    sw.modelCombo = new QComboBox(body);
    sw.modelCombo->setEditable(true);
    sw.modelCombo->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    populateModelCombo(sw.modelCombo);
    sw.browseBtn = new QPushButton("Browse...", body);
    modelRow->addWidget(new QLabel("Model:", body));
    modelRow->addWidget(sw.modelCombo, 1);
    modelRow->addWidget(sw.browseBtn);
    bodyLayout->addLayout(modelRow);

    connect(sw.browseBtn, &QPushButton::clicked, this, [this, index]() {
        onBrowseModel(index);
    });

    // Prompts
    sw.promptEdit = new QPlainTextEdit(body);
    sw.promptEdit->setPlaceholderText("ADetailer prompt (empty = inherit main; supports [PROMPT], [SEP], [SKIP])");
    sw.promptEdit->setMaximumHeight(52);
    bodyLayout->addWidget(sw.promptEdit);

    sw.negPromptEdit = new QPlainTextEdit(body);
    sw.negPromptEdit->setPlaceholderText("ADetailer negative prompt (empty = inherit main negative prompt)");
    sw.negPromptEdit->setMaximumHeight(44);
    bodyLayout->addWidget(sw.negPromptEdit);

    // 1. Detection Section
    auto* detWidget = new QWidget(body);
    auto* detForm = new QFormLayout(detWidget);
    detForm->setContentsMargins(10, 2, 0, 4);
    detForm->setSpacing(4);

    sw.confidenceSpin = new QDoubleSpinBox(detWidget);
    sw.confidenceSpin->setRange(0.0, 1.0);
    sw.confidenceSpin->setSingleStep(0.05);
    sw.confidenceSpin->setValue(0.30);
    detForm->addRow("Confidence:", sw.confidenceSpin);

    sw.nmsSpin = new QDoubleSpinBox(detWidget);
    sw.nmsSpin->setRange(0.0, 1.0);
    sw.nmsSpin->setSingleStep(0.05);
    sw.nmsSpin->setValue(0.45);
    detForm->addRow("NMS IoU Threshold:", sw.nmsSpin);

    sw.inputSizeSpin = new QSpinBox(detWidget);
    sw.inputSizeSpin->setRange(320, 1280);
    sw.inputSizeSpin->setSingleStep(32);
    sw.inputSizeSpin->setValue(640);
    detForm->addRow("Detector Input Size:", sw.inputSizeSpin);

    sw.maskMinRatioSpin = new QDoubleSpinBox(detWidget);
    sw.maskMinRatioSpin->setRange(0.0, 1.0);
    sw.maskMinRatioSpin->setDecimals(3);
    sw.maskMinRatioSpin->setSingleStep(0.01);
    sw.maskMinRatioSpin->setValue(0.0);
    detForm->addRow("Mask Min Area Ratio:", sw.maskMinRatioSpin);

    sw.maskMaxRatioSpin = new QDoubleSpinBox(detWidget);
    sw.maskMaxRatioSpin->setRange(0.0, 1.0);
    sw.maskMaxRatioSpin->setDecimals(3);
    sw.maskMaxRatioSpin->setSingleStep(0.01);
    sw.maskMaxRatioSpin->setValue(1.0);
    detForm->addRow("Mask Max Area Ratio:", sw.maskMaxRatioSpin);

    sw.maskKLargestSpin = new QSpinBox(detWidget);
    sw.maskKLargestSpin->setRange(0, 100);
    sw.maskKLargestSpin->setValue(0);
    sw.maskKLargestSpin->setSpecialValueText("0 (All)");
    detForm->addRow("Top K Largest:", sw.maskKLargestSpin);

    sw.maskFilterMethodCombo = new QComboBox(detWidget);
    sw.maskFilterMethodCombo->addItem("Area", "area");
    sw.maskFilterMethodCombo->addItem("Confidence", "confidence");
    detForm->addRow("Filter By:", sw.maskFilterMethodCombo);

    sw.sortByCombo = new QComboBox(detWidget);
    sw.sortByCombo->addItem("None", "none");
    sw.sortByCombo->addItem("Left to Right", "left_to_right");
    sw.sortByCombo->addItem("Center to Edge", "center_to_edge");
    sw.sortByCombo->addItem("Area", "area");
    detForm->addRow("Sort Detections:", sw.sortByCombo);

    bodyLayout->addWidget(createCollapsibleSection("Detection", detWidget, false, body));

    // 2. Mask Preprocessing Section
    auto* maskWidget = new QWidget(body);
    auto* maskForm = new QFormLayout(maskWidget);
    maskForm->setContentsMargins(10, 2, 0, 4);
    maskForm->setSpacing(4);

    auto* offsetRow = new QHBoxLayout();
    sw.xOffsetSpin = new QSpinBox(maskWidget);
    sw.xOffsetSpin->setRange(-256, 256);
    sw.xOffsetSpin->setValue(0);
    sw.yOffsetSpin = new QSpinBox(maskWidget);
    sw.yOffsetSpin->setRange(-256, 256);
    sw.yOffsetSpin->setValue(0);
    offsetRow->addWidget(new QLabel("X:", maskWidget));
    offsetRow->addWidget(sw.xOffsetSpin);
    offsetRow->addWidget(new QLabel("Y:", maskWidget));
    offsetRow->addWidget(sw.yOffsetSpin);
    maskForm->addRow("Mask Offset:", offsetRow);

    sw.dilateErodeSpin = new QSpinBox(maskWidget);
    sw.dilateErodeSpin->setRange(-64, 64);
    sw.dilateErodeSpin->setValue(4);
    maskForm->addRow("Mask Erosion / Dilation:", sw.dilateErodeSpin);

    sw.maskModeCombo = new QComboBox(maskWidget);
    sw.maskModeCombo->addItem("None", "none");
    sw.maskModeCombo->addItem("Merge", "merge");
    sw.maskModeCombo->addItem("Merge and Invert", "merge_invert");
    maskForm->addRow("Mask Merge Mode:", sw.maskModeCombo);

    bodyLayout->addWidget(createCollapsibleSection("Mask Preprocessing", maskWidget, false, body));

    // 3. Inpainting Section
    auto* inpWidget = new QWidget(body);
    auto* inpForm = new QFormLayout(inpWidget);
    inpForm->setContentsMargins(10, 2, 0, 4);
    inpForm->setSpacing(4);

    sw.maskBlurSpin = new QSpinBox(inpWidget);
    sw.maskBlurSpin->setRange(0, 64);
    sw.maskBlurSpin->setValue(4);
    inpForm->addRow("Inpaint Mask Blur:", sw.maskBlurSpin);

    sw.denoisingSpin = new QDoubleSpinBox(inpWidget);
    sw.denoisingSpin->setRange(0.0, 1.0);
    sw.denoisingSpin->setSingleStep(0.05);
    sw.denoisingSpin->setValue(0.40);
    inpForm->addRow("Denoising Strength:", sw.denoisingSpin);

    sw.inpaintOnlyMaskedCb = new QCheckBox("Inpaint only masked", inpWidget);
    sw.inpaintOnlyMaskedCb->setChecked(true);
    inpForm->addRow(sw.inpaintOnlyMaskedCb);

    sw.inpaintPaddingSpin = new QSpinBox(inpWidget);
    sw.inpaintPaddingSpin->setRange(0, 256);
    sw.inpaintPaddingSpin->setValue(32);
    inpForm->addRow("Only Masked Padding (px):", sw.inpaintPaddingSpin);
    connect(sw.inpaintOnlyMaskedCb, &QCheckBox::toggled, sw.inpaintPaddingSpin, &QWidget::setEnabled);

    // Optional overrides
    auto* sizeRow = new QHBoxLayout();
    sw.useInpaintSizeCb = new QCheckBox("Separate WxH:", inpWidget);
    sw.inpaintWidthSpin = new QSpinBox(inpWidget);
    sw.inpaintWidthSpin->setRange(128, 2048);
    sw.inpaintWidthSpin->setSingleStep(64);
    sw.inpaintWidthSpin->setValue(512);
    sw.inpaintWidthSpin->setEnabled(false);
    sw.inpaintHeightSpin = new QSpinBox(inpWidget);
    sw.inpaintHeightSpin->setRange(128, 2048);
    sw.inpaintHeightSpin->setSingleStep(64);
    sw.inpaintHeightSpin->setValue(512);
    sw.inpaintHeightSpin->setEnabled(false);
    sizeRow->addWidget(sw.useInpaintSizeCb);
    sizeRow->addWidget(sw.inpaintWidthSpin);
    sizeRow->addWidget(new QLabel("x", inpWidget));
    sizeRow->addWidget(sw.inpaintHeightSpin);
    inpForm->addRow(sizeRow);
    connect(sw.useInpaintSizeCb, &QCheckBox::toggled, inpWidget,
            [wSpin = sw.inpaintWidthSpin, hSpin = sw.inpaintHeightSpin](bool checked) {
        wSpin->setEnabled(checked);
        hSpin->setEnabled(checked);
    });

    auto* stepsRow = new QHBoxLayout();
    sw.useStepsCb = new QCheckBox("Separate Steps:", inpWidget);
    sw.stepsSpin = new QSpinBox(inpWidget);
    sw.stepsSpin->setRange(1, 150);
    sw.stepsSpin->setValue(20);
    sw.stepsSpin->setEnabled(false);
    stepsRow->addWidget(sw.useStepsCb);
    stepsRow->addWidget(sw.stepsSpin, 1);
    inpForm->addRow(stepsRow);
    connect(sw.useStepsCb, &QCheckBox::toggled, sw.stepsSpin, &QWidget::setEnabled);

    auto* cfgRow = new QHBoxLayout();
    sw.useCfgCb = new QCheckBox("Separate CFG Scale:", inpWidget);
    sw.cfgSpin = new QDoubleSpinBox(inpWidget);
    sw.cfgSpin->setRange(1.0, 30.0);
    sw.cfgSpin->setSingleStep(0.5);
    sw.cfgSpin->setValue(7.0);
    sw.cfgSpin->setEnabled(false);
    cfgRow->addWidget(sw.useCfgCb);
    cfgRow->addWidget(sw.cfgSpin, 1);
    inpForm->addRow(cfgRow);
    connect(sw.useCfgCb, &QCheckBox::toggled, sw.cfgSpin, &QWidget::setEnabled);

    auto* samplerRow = new QHBoxLayout();
    sw.useSamplerCb = new QCheckBox("Separate Sampler:", inpWidget);
    sw.samplerCombo = new QComboBox(inpWidget);
    sw.samplerCombo->addItems({
        "euler", "euler_a", "dpm++2m", "dpm++2m_sde",
        "dpm++2s_a", "heun", "dpm2", "lcm", "ddim_trailing", "lms"
    });
    sw.samplerCombo->setEnabled(false);
    sw.schedulerCombo = new QComboBox(inpWidget);
    sw.schedulerCombo->addItems({
        "discrete", "karras", "exponential", "ays",
        "sgm_uniform", "simple", "lcm"
    });
    sw.schedulerCombo->setEnabled(false);
    samplerRow->addWidget(sw.useSamplerCb);
    samplerRow->addWidget(sw.samplerCombo, 1);
    samplerRow->addWidget(sw.schedulerCombo, 1);
    inpForm->addRow(samplerRow);
    connect(sw.useSamplerCb, &QCheckBox::toggled, inpWidget,
            [sCombo = sw.samplerCombo, scCombo = sw.schedulerCombo](bool checked) {
        sCombo->setEnabled(checked);
        scCombo->setEnabled(checked);
    });

    bodyLayout->addWidget(createCollapsibleSection("Inpainting", inpWidget, index == 0, body));

    layout->addWidget(body);
    layout->addStretch();
    return page;
}

void ADetailerWidget::populateModelCombo(QComboBox* combo, const QString& selectPath) {
    QString currentSelection = selectPath.isEmpty() ? selectedModelPath(combo) : selectPath;

    combo->blockSignals(true);
    combo->clear();
    combo->addItem("None", QString());

    QString adDir = AppConfig::getAdetailerPath();
    if (!adDir.isEmpty()) {
        QStringList files = AppConfig::getDetectorsInDirectory(adDir);
        QDir adDirectory(adDir);
        for (const QString& fileName : std::as_const(files)) {
            combo->addItem(fileName, adDirectory.filePath(fileName));
        }
    }

    if (!currentSelection.isEmpty()) {
        int idx = combo->findData(currentSelection);
        if (idx >= 0) {
            combo->setCurrentIndex(idx);
        } else {
            combo->setEditText(currentSelection);
        }
    } else {
        combo->setCurrentIndex(0);
    }
    combo->blockSignals(false);
}

QString ADetailerWidget::selectedModelPath(const QComboBox* combo) const {
    if (!combo) return QString();
    int idx = combo->currentIndex();
    QString text = combo->currentText().trimmed();
    if (text.isEmpty() || text == "None") {
        return QString();
    }
    if (idx >= 0 && combo->itemText(idx) == text) {
        QString dataPath = combo->itemData(idx).toString().trimmed();
        if (!dataPath.isEmpty()) {
            return dataPath;
        }
    }
    return text;
}

void ADetailerWidget::refreshDetectorModels() {
    for (auto& sw : slots_) {
        populateModelCombo(sw.modelCombo);
    }
}

void ADetailerWidget::onBrowseModel(int slotIndex) {
    if (slotIndex < 0 || slotIndex >= static_cast<int>(slots_.size())) {
        return;
    }

    QString startDir = AppConfig::getAdetailerPath();
    if (startDir.isEmpty() || !QDir(startDir).exists()) {
        startDir = QDir::homePath();
    }

    QString file = QFileDialog::getOpenFileName(
        this,
        "Select ADetailer YOLOv8 Detector",
        startDir,
        "Safetensors Detectors (*.safetensors);;All Files (*)");
    if (file.isEmpty()) {
        return;
    }

    if (AppConfig::getAdetailerPath().isEmpty()) {
        QFileInfo fi(file);
        AppConfig::setAdetailerPath(fi.absolutePath());
    }

    refreshDetectorModels();
    SlotWidgets& sw = slots_[slotIndex];
    int idx = sw.modelCombo->findData(file);
    if (idx >= 0) {
        sw.modelCombo->setCurrentIndex(idx);
    } else {
        sw.modelCombo->setEditText(file);
    }
    sw.enableCb->setChecked(true);
}

SDADetailerConfig ADetailerWidget::getConfig() const {
    SDADetailerConfig cfg;
    cfg.enabled = enableCb_->isChecked();
    cfg.config_slots.reserve(slots_.size());

    for (const auto& sw : slots_) {
        SDADetailerSlotConfig slot;
        slot.enabled = sw.enableCb->isChecked();
        slot.model_path = selectedModelPath(sw.modelCombo);
        slot.prompt = sw.promptEdit->toPlainText().trimmed();
        slot.negative_prompt = sw.negPromptEdit->toPlainText().trimmed();

        slot.confidence = static_cast<float>(sw.confidenceSpin->value());
        slot.nms_threshold = static_cast<float>(sw.nmsSpin->value());
        slot.input_size = sw.inputSizeSpin->value();
        slot.mask_k_largest = sw.maskKLargestSpin->value();
        slot.mask_filter_method = sw.maskFilterMethodCombo->currentData().toString();
        slot.mask_min_ratio = static_cast<float>(sw.maskMinRatioSpin->value());
        slot.mask_max_ratio = static_cast<float>(sw.maskMaxRatioSpin->value());
        slot.sort_by = sw.sortByCombo->currentData().toString();

        slot.x_offset = sw.xOffsetSpin->value();
        slot.y_offset = sw.yOffsetSpin->value();
        slot.dilate_erode = sw.dilateErodeSpin->value();
        slot.mask_mode = sw.maskModeCombo->currentData().toString();

        slot.mask_blur = sw.maskBlurSpin->value();
        slot.denoising_strength = static_cast<float>(sw.denoisingSpin->value());
        slot.inpaint_only_masked = sw.inpaintOnlyMaskedCb->isChecked();
        slot.inpaint_padding = sw.inpaintPaddingSpin->value();

        slot.use_inpaint_width_height = sw.useInpaintSizeCb->isChecked();
        slot.inpaint_width = sw.inpaintWidthSpin->value();
        slot.inpaint_height = sw.inpaintHeightSpin->value();

        slot.use_steps = sw.useStepsCb->isChecked();
        slot.steps = sw.stepsSpin->value();

        slot.use_cfg_scale = sw.useCfgCb->isChecked();
        slot.cfg_scale = static_cast<float>(sw.cfgSpin->value());

        slot.use_sampler = sw.useSamplerCb->isChecked();
        slot.sample_method = sw.samplerCombo->currentText();
        slot.sample_scheduler = sw.schedulerCombo->currentText();

        cfg.config_slots.push_back(std::move(slot));
    }

    return cfg;
}
