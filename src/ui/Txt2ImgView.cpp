#include "Txt2ImgView.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QScrollArea>
#include <QSplitter>
#include <QGroupBox>
#include <QRandomGenerator>

Txt2ImgView::Txt2ImgView(QWidget* parent)
    : QWidget(parent) {
    setupUi();
}

void Txt2ImgView::setupUi() {
    auto* mainLayout = new QHBoxLayout(this);
    mainLayout->setContentsMargins(8, 8, 8, 8);

    auto* splitter = new QSplitter(Qt::Horizontal, this);

    // ================= Left Column (Scrollable parameters) =================
    auto* leftScroll = new QScrollArea(this);
    leftScroll->setWidgetResizable(true);
    leftScroll->setFrameShape(QFrame::NoFrame);

    auto* leftContainer = new QWidget();
    auto* leftLayout = new QVBoxLayout(leftContainer);
    leftLayout->setSpacing(8);

    // Prompt & Negative Prompt
    auto* promptBox = new QGroupBox("Prompts", leftContainer);
    auto* promptLayout = new QVBoxLayout(promptBox);

    promptLayout->addWidget(new QLabel("Prompt:"));
    promptEdit_ = new QPlainTextEdit();
    promptEdit_->setPlaceholderText("Enter prompt...");
    promptEdit_->setMaximumHeight(85);
    promptLayout->addWidget(promptEdit_);

    promptLayout->addWidget(new QLabel("Negative Prompt:"));
    negPromptEdit_ = new QPlainTextEdit();
    negPromptEdit_->setPlaceholderText("Enter negative prompt (e.g. low quality, blurry)...");
    negPromptEdit_->setMaximumHeight(65);
    promptLayout->addWidget(negPromptEdit_);

    leftLayout->addWidget(promptBox);

    // Generation settings
    auto* settingsBox = new QGroupBox("Sampling & Dimensions", leftContainer);
    auto* formLayout = new QFormLayout(settingsBox);

    // Sampler
    samplerCombo_ = new QComboBox();
    samplerCombo_->addItems({
        "euler", "euler_a", "dpm++2m", "dpm++2m_karras",
        "dpm++sde_karras", "ddim", "lcm"
    });
    formLayout->addRow("Sampling Method:", samplerCombo_);

    // Steps
    auto* stepsLayout = new QHBoxLayout();
    stepsSlider_ = new QSlider(Qt::Horizontal);
    stepsSlider_->setRange(1, 150);
    stepsSlider_->setValue(20);
    stepsSpin_ = new QSpinBox();
    stepsSpin_->setRange(1, 150);
    stepsSpin_->setValue(20);
    stepsLayout->addWidget(stepsSlider_);
    stepsLayout->addWidget(stepsSpin_);
    connect(stepsSlider_, &QSlider::valueChanged, stepsSpin_, &QSpinBox::setValue);
    connect(stepsSpin_, QOverload<int>::of(&QSpinBox::valueChanged), stepsSlider_, &QSlider::setValue);
    formLayout->addRow("Sampling Steps:", stepsLayout);

    // Width
    auto* widthLayout = new QHBoxLayout();
    widthSlider_ = new QSlider(Qt::Horizontal);
    widthSlider_->setRange(128, 2048);
    widthSlider_->setSingleStep(64);
    widthSlider_->setValue(512);
    widthSpin_ = new QSpinBox();
    widthSpin_->setRange(128, 2048);
    widthSpin_->setSingleStep(64);
    widthSpin_->setValue(512);
    widthLayout->addWidget(widthSlider_);
    widthLayout->addWidget(widthSpin_);
    connect(widthSlider_, &QSlider::valueChanged, widthSpin_, &QSpinBox::setValue);
    connect(widthSpin_, QOverload<int>::of(&QSpinBox::valueChanged), widthSlider_, &QSlider::setValue);
    formLayout->addRow("Width:", widthLayout);

    // Height
    auto* heightLayout = new QHBoxLayout();
    heightSlider_ = new QSlider(Qt::Horizontal);
    heightSlider_->setRange(128, 2048);
    heightSlider_->setSingleStep(64);
    heightSlider_->setValue(512);
    heightSpin_ = new QSpinBox();
    heightSpin_->setRange(128, 2048);
    heightSpin_->setSingleStep(64);
    heightSpin_->setValue(512);
    heightLayout->addWidget(heightSlider_);
    heightLayout->addWidget(heightSpin_);
    connect(heightSlider_, &QSlider::valueChanged, heightSpin_, &QSpinBox::setValue);
    connect(heightSpin_, QOverload<int>::of(&QSpinBox::valueChanged), heightSlider_, &QSlider::setValue);
    formLayout->addRow("Height:", heightLayout);

    // Aspect ratio & Swap buttons
    auto* arLayout = new QHBoxLayout();
    auto* swapBtn = new QPushButton("⇄ Swap", this);
    auto* btn1x1 = new QPushButton("1:1 (512x512)", this);
    auto* btn4x3 = new QPushButton("4:3 (682x512)", this);
    auto* btn16x9 = new QPushButton("16:9 (910x512)", this);
    arLayout->addWidget(swapBtn);
    arLayout->addWidget(btn1x1);
    arLayout->addWidget(btn4x3);
    arLayout->addWidget(btn16x9);
    formLayout->addRow("Aspect Presets:", arLayout);

    connect(swapBtn, &QPushButton::clicked, this, &Txt2ImgView::onSwapDimensionsClicked);
    connect(btn1x1, &QPushButton::clicked, [this]() { widthSpin_->setValue(512); heightSpin_->setValue(512); });
    connect(btn4x3, &QPushButton::clicked, [this]() { widthSpin_->setValue(682); heightSpin_->setValue(512); });
    connect(btn16x9, &QPushButton::clicked, [this]() { widthSpin_->setValue(910); heightSpin_->setValue(512); });

    // CFG Scale
    auto* cfgLayout = new QHBoxLayout();
    cfgSlider_ = new QSlider(Qt::Horizontal);
    cfgSlider_->setRange(10, 300); // 1.0 to 30.0
    cfgSlider_->setValue(70);
    cfgSpin_ = new QDoubleSpinBox();
    cfgSpin_->setRange(1.0, 30.0);
    cfgSpin_->setSingleStep(0.5);
    cfgSpin_->setValue(7.0);
    cfgLayout->addWidget(cfgSlider_);
    cfgLayout->addWidget(cfgSpin_);
    connect(cfgSlider_, &QSlider::valueChanged, [this](int v) { cfgSpin_->setValue(v / 10.0); });
    connect(cfgSpin_, QOverload<double>::of(&QDoubleSpinBox::valueChanged), [this](double v) { cfgSlider_->setValue(static_cast<int>(v * 10)); });
    formLayout->addRow("CFG Scale:", cfgLayout);

    // Seed
    auto* seedLayout = new QHBoxLayout();
    seedEdit_ = new QLineEdit("-1");
    auto* randBtn = new QPushButton("🎲");
    randBtn->setToolTip("Randomize seed (-1)");
    auto* reuseBtn = new QPushButton("♻️");
    reuseBtn->setToolTip("Reuse last seed");
    seedLayout->addWidget(seedEdit_);
    seedLayout->addWidget(randBtn);
    seedLayout->addWidget(reuseBtn);
    formLayout->addRow("Seed:", seedLayout);

    connect(randBtn, &QPushButton::clicked, this, &Txt2ImgView::onRandomSeedClicked);
    connect(reuseBtn, &QPushButton::clicked, this, &Txt2ImgView::onReuseSeedClicked);

    // Batch Count
    batchSpin_ = new QSpinBox();
    batchSpin_->setRange(1, 16);
    batchSpin_->setValue(1);
    formLayout->addRow("Batch Count:", batchSpin_);

    // Clip Skip
    auto* clipLayout = new QHBoxLayout();
    clipSkipSlider_ = new QSlider(Qt::Horizontal);
    clipSkipSlider_->setRange(1, 12);
    clipSkipSlider_->setValue(1);
    clipSkipSpin_ = new QSpinBox();
    clipSkipSpin_->setRange(1, 12);
    clipSkipSpin_->setValue(1);
    clipLayout->addWidget(clipSkipSlider_);
    clipLayout->addWidget(clipSkipSpin_);
    connect(clipSkipSlider_, &QSlider::valueChanged, clipSkipSpin_, &QSpinBox::setValue);
    connect(clipSkipSpin_, QOverload<int>::of(&QSpinBox::valueChanged), clipSkipSlider_, &QSlider::setValue);
    formLayout->addRow("Clip Skip:", clipLayout);

    leftLayout->addWidget(settingsBox);

    // Hires. fix Section
    auto* hiresBox = new QGroupBox("Hires. fix", leftContainer);
    auto* hiresBoxLayout = new QVBoxLayout(hiresBox);
    hiresFixWidget_ = new HiresFixWidget(hiresBox);
    hiresFixWidget_->setBaseDimensions(widthSpin_->value(), heightSpin_->value());
    hiresBoxLayout->addWidget(hiresFixWidget_);
    leftLayout->addWidget(hiresBox);

    auto syncHiresBaseDims = [this]() {
        if (hiresFixWidget_) {
            hiresFixWidget_->setBaseDimensions(widthSpin_->value(), heightSpin_->value());
        }
    };
    connect(widthSpin_, QOverload<int>::of(&QSpinBox::valueChanged), this, syncHiresBaseDims);
    connect(heightSpin_, QOverload<int>::of(&QSpinBox::valueChanged), this, syncHiresBaseDims);

    // LoRA Section
    auto* loraBox = new QGroupBox("Integrated LoRA", leftContainer);
    auto* loraBoxLayout = new QVBoxLayout(loraBox);
    loraWidget_ = new LoraWidget(loraBox);
    loraBoxLayout->addWidget(loraWidget_);
    leftLayout->addWidget(loraBox);

    connect(loraWidget_, &LoraWidget::triggerWordsRequested, this, [this](const QString& firstLine) {
        if (firstLine.isEmpty()) return;
        QString current = promptEdit_->toPlainText().trimmed();
        if (current.isEmpty()) {
            promptEdit_->setPlainText(firstLine);
        } else {
            if (!current.endsWith(',')) current += ",";
            promptEdit_->setPlainText(current + " " + firstLine);
        }
    });

    // ControlNet Section
    auto* cnetBox = new QGroupBox("Integrated ControlNet", leftContainer);
    auto* cnetBoxLayout = new QVBoxLayout(cnetBox);
    controlNetWidget_ = new ControlNetWidget(cnetBox);
    cnetBoxLayout->addWidget(controlNetWidget_);
    leftLayout->addWidget(cnetBox);

    connect(controlNetWidget_, &ControlNetWidget::requestCannyPreprocessor,
            this, &Txt2ImgView::requestCanny);

    // ADetailer Section
    auto* adBox = new QGroupBox("Integrated ADetailer", leftContainer);
    auto* adBoxLayout = new QVBoxLayout(adBox);
    aDetailerWidget_ = new ADetailerWidget(adBox);
    adBoxLayout->addWidget(aDetailerWidget_);
    leftLayout->addWidget(adBox);

    leftScroll->setWidget(leftContainer);
    splitter->addWidget(leftScroll);

    // ================= Right Column (Actions, Progress, Output) =================
    auto* rightContainer = new QWidget();
    auto* rightLayout = new QVBoxLayout(rightContainer);
    rightLayout->setSpacing(8);

    // Action buttons
    auto* actionLayout = new QHBoxLayout();
    generateBtn_ = new QPushButton("Generate", rightContainer);
    generateBtn_->setMinimumHeight(44);
    generateBtn_->setStyleSheet("QPushButton { font-size: 15px; font-weight: bold; background-color: #2b5c8f; color: white; border-radius: 4px; } QPushButton:hover { background-color: #3574b3; }");

    cancelBtn_ = new QPushButton("Interrupt", rightContainer);
    cancelBtn_->setMinimumHeight(44);
    cancelBtn_->setEnabled(false);

    actionLayout->addWidget(generateBtn_, 3);
    actionLayout->addWidget(cancelBtn_, 1);
    rightLayout->addLayout(actionLayout);

    // Progress bar
    progressBar_ = new QProgressBar(rightContainer);
    progressBar_->setRange(0, 100);
    progressBar_->setValue(0);
    progressBar_->setTextVisible(true);
    rightLayout->addWidget(progressBar_);

    progressLabel_ = new QLabel("Ready", rightContainer);
    rightLayout->addWidget(progressLabel_);

    // Gallery
    gallery_ = new ImageGalleryWidget(rightContainer);
    rightLayout->addWidget(gallery_, 1);

    connect(generateBtn_, &QPushButton::clicked, this, &Txt2ImgView::onGenerateClicked);
    connect(cancelBtn_, &QPushButton::clicked, this, &Txt2ImgView::onCancelClicked);

    connect(gallery_, &ImageGalleryWidget::sendToImg2Img, this, &Txt2ImgView::sendToImg2Img);
    connect(gallery_, &ImageGalleryWidget::sendToExtras, this, &Txt2ImgView::sendToExtras);

    splitter->addWidget(rightContainer);
    splitter->setStretchFactor(0, 1);
    splitter->setStretchFactor(1, 1);

    mainLayout->addWidget(splitter);
}

void Txt2ImgView::onGenerateClicked() {
    SDGenerationParams params;
    params.prompt = promptEdit_->toPlainText().trimmed();
    params.negative_prompt = negPromptEdit_->toPlainText().trimmed();
    params.sample_method = samplerCombo_->currentText();
    params.steps = stepsSpin_->value();
    params.width = widthSpin_->value();
    params.height = heightSpin_->value();
    params.cfg_scale = static_cast<float>(cfgSpin_->value());

    bool ok = false;
    int64_t seedVal = seedEdit_->text().toLongLong(&ok);
    if (!ok || seedVal < 0) {
        seedVal = static_cast<int64_t>(QRandomGenerator::global()->generate64() & 0x7FFFFFFF);
        lastSeedUsed_ = seedVal;
    } else {
        lastSeedUsed_ = seedVal;
    }
    params.seed = seedVal;
    params.batch_count = batchSpin_->value();
    params.clip_skip = clipSkipSpin_->value();
    params.is_img2img = false;

    params.loras = loraWidget_->getLoras();
    params.controlnet = controlNetWidget_->getConfig();
    params.adetailer = aDetailerWidget_->getConfig();
    params.hires = hiresFixWidget_->getConfig();

    generateBtn_->setEnabled(false);
    cancelBtn_->setEnabled(true);
    progressBar_->setValue(0);
    progressLabel_->setText("Starting generation...");

    emit generateRequested(params);
}

void Txt2ImgView::onCancelClicked() {
    emit cancelRequested();
    cancelBtn_->setEnabled(false);
}

void Txt2ImgView::onRandomSeedClicked() {
    seedEdit_->setText("-1");
}

void Txt2ImgView::onReuseSeedClicked() {
    if (lastSeedUsed_ >= 0) {
        seedEdit_->setText(QString::number(lastSeedUsed_));
    }
}

void Txt2ImgView::onSwapDimensionsClicked() {
    int w = widthSpin_->value();
    int h = heightSpin_->value();
    widthSpin_->setValue(h);
    heightSpin_->setValue(w);
}

void Txt2ImgView::onProgress(int step, int total, float time) {
    if (total > 0) {
        int percent = static_cast<int>((static_cast<float>(step) / total) * 100);
        progressBar_->setValue(percent);
        progressLabel_->setText(QString("Step %1 / %2 (%3s)").arg(step).arg(total).arg(time, 0, 'f', 2));
    }
}

void Txt2ImgView::onPreview(const QImage& preview, int step) {
    Q_UNUSED(step);
    gallery_->setLivePreview(preview);
}

void Txt2ImgView::onGenerationFinished(const SDGenerationResult& result) {
    generateBtn_->setEnabled(true);
    cancelBtn_->setEnabled(false);
    progressBar_->setValue(result.success ? 100 : 0);
    progressLabel_->setText(result.success ? "Generation complete." : QString("Failed: %1").arg(result.error_message));

    if (result.success) {
        gallery_->setImages(result.images, result.generation_infos);
    }
}

void Txt2ImgView::onCannyResult(const QImage& result) {
    controlNetWidget_->setCannyPreviewResult(result);
}

void Txt2ImgView::setParameters(const ParsedPNGInfo& info) {
    if (!info.prompt.isEmpty()) promptEdit_->setPlainText(info.prompt);
    if (!info.negativePrompt.isEmpty()) negPromptEdit_->setPlainText(info.negativePrompt);
    if (info.steps > 0) stepsSpin_->setValue(info.steps);
    if (info.width > 0) widthSpin_->setValue(info.width);
    if (info.height > 0) heightSpin_->setValue(info.height);
    if (info.cfgScale > 0) cfgSpin_->setValue(info.cfgScale);
    if (info.seed >= 0) seedEdit_->setText(QString::number(info.seed));
    if (info.clipSkip > 0) clipSkipSpin_->setValue(info.clipSkip);

    int idx = samplerCombo_->findText(info.sampler, Qt::MatchFixedString | Qt::MatchCaseSensitive);
    if (idx < 0) idx = samplerCombo_->findText(info.sampler, Qt::MatchContains);
    if (idx >= 0) samplerCombo_->setCurrentIndex(idx);
}
