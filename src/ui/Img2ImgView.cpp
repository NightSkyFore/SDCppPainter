#include "Img2ImgView.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QScrollArea>
#include <QSplitter>
#include <QGroupBox>
#include <QFileDialog>
#include <QRandomGenerator>

Img2ImgView::Img2ImgView(QWidget* parent)
    : QWidget(parent) {
    setupUi();
}

void Img2ImgView::setupUi() {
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

    // Initial Image Box
    auto* initBox = new QGroupBox("Initial Image (img2img)", leftContainer);
    auto* initLayout = new QVBoxLayout(initBox);

    initImageLabel_ = new QLabel("No Image Selected", this);
    initImageLabel_->setAlignment(Qt::AlignCenter);
    initImageLabel_->setMinimumSize(200, 160);
    initImageLabel_->setStyleSheet("border: 1px dashed #666; background-color: #222;");
    initLayout->addWidget(initImageLabel_);

    auto* initBtnLayout = new QHBoxLayout();
    loadInitBtn_ = new QPushButton("Load Image...", this);
    clearInitBtn_ = new QPushButton("Clear", this);
    matchDimBtn_ = new QPushButton("Match Dimensions", this);
    initBtnLayout->addWidget(loadInitBtn_);
    initBtnLayout->addWidget(clearInitBtn_);
    initBtnLayout->addWidget(matchDimBtn_);
    initLayout->addLayout(initBtnLayout);

    connect(loadInitBtn_, &QPushButton::clicked, this, &Img2ImgView::onLoadInitImage);
    connect(clearInitBtn_, &QPushButton::clicked, this, &Img2ImgView::onClearInitImage);
    connect(matchDimBtn_, &QPushButton::clicked, this, &Img2ImgView::onMatchDimensionsClicked);

    leftLayout->addWidget(initBox);

    // Inpainting Mask Box (Optional)
    auto* maskBox = new QGroupBox("Inpainting Mask (Optional)", leftContainer);
    auto* maskLayout = new QVBoxLayout(maskBox);

    maskImageLabel_ = new QLabel("No Mask Selected", this);
    maskImageLabel_->setAlignment(Qt::AlignCenter);
    maskImageLabel_->setMinimumSize(180, 100);
    maskImageLabel_->setStyleSheet("border: 1px dashed #555; background-color: #1e1e1e;");
    maskLayout->addWidget(maskImageLabel_);

    auto* maskBtnLayout = new QHBoxLayout();
    loadMaskBtn_ = new QPushButton("Load Mask...", this);
    clearMaskBtn_ = new QPushButton("Clear Mask", this);
    maskBtnLayout->addWidget(loadMaskBtn_);
    maskBtnLayout->addWidget(clearMaskBtn_);
    maskLayout->addLayout(maskBtnLayout);

    connect(loadMaskBtn_, &QPushButton::clicked, this, &Img2ImgView::onLoadMaskImage);
    connect(clearMaskBtn_, &QPushButton::clicked, this, &Img2ImgView::onClearMaskImage);

    leftLayout->addWidget(maskBox);

    // Prompt Box
    auto* promptBox = new QGroupBox("Prompts", leftContainer);
    auto* promptLayout = new QVBoxLayout(promptBox);

    promptLayout->addWidget(new QLabel("Prompt:"));
    promptEdit_ = new QPlainTextEdit();
    promptEdit_->setPlaceholderText("Enter prompt...");
    promptEdit_->setMaximumHeight(85);
    promptLayout->addWidget(promptEdit_);

    promptLayout->addWidget(new QLabel("Negative Prompt:"));
    negPromptEdit_ = new QPlainTextEdit();
    negPromptEdit_->setPlaceholderText("Enter negative prompt...");
    negPromptEdit_->setMaximumHeight(65);
    promptLayout->addWidget(negPromptEdit_);

    leftLayout->addWidget(promptBox);

    // Parameters Box
    auto* settingsBox = new QGroupBox("Sampling & Settings", leftContainer);
    auto* formLayout = new QFormLayout(settingsBox);

    // Denoising Strength
    auto* strengthLayout = new QHBoxLayout();
    strengthSlider_ = new QSlider(Qt::Horizontal);
    strengthSlider_->setRange(0, 100); // 0.00 to 1.00
    strengthSlider_->setValue(75);
    strengthSpin_ = new QDoubleSpinBox();
    strengthSpin_->setRange(0.0, 1.0);
    strengthSpin_->setSingleStep(0.05);
    strengthSpin_->setValue(0.75);
    strengthLayout->addWidget(strengthSlider_);
    strengthLayout->addWidget(strengthSpin_);
    connect(strengthSlider_, &QSlider::valueChanged, [this](int v) { strengthSpin_->setValue(v / 100.0); });
    connect(strengthSpin_, QOverload<double>::of(&QDoubleSpinBox::valueChanged), [this](double v) { strengthSlider_->setValue(static_cast<int>(v * 100)); });
    formLayout->addRow("Denoising Strength:", strengthLayout);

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

    // CFG Scale
    auto* cfgLayout = new QHBoxLayout();
    cfgSlider_ = new QSlider(Qt::Horizontal);
    cfgSlider_->setRange(10, 300);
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
    auto* reuseBtn = new QPushButton("♻️");
    seedLayout->addWidget(seedEdit_);
    seedLayout->addWidget(randBtn);
    seedLayout->addWidget(reuseBtn);
    formLayout->addRow("Seed:", seedLayout);

    connect(randBtn, &QPushButton::clicked, this, &Img2ImgView::onRandomSeedClicked);
    connect(reuseBtn, &QPushButton::clicked, this, &Img2ImgView::onReuseSeedClicked);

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
            this, &Img2ImgView::requestCanny);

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

    progressBar_ = new QProgressBar(rightContainer);
    progressBar_->setRange(0, 100);
    progressBar_->setValue(0);
    progressBar_->setTextVisible(true);
    rightLayout->addWidget(progressBar_);

    progressLabel_ = new QLabel("Ready", rightContainer);
    rightLayout->addWidget(progressLabel_);

    gallery_ = new ImageGalleryWidget(rightContainer);
    rightLayout->addWidget(gallery_, 1);

    connect(generateBtn_, &QPushButton::clicked, this, &Img2ImgView::onGenerateClicked);
    connect(cancelBtn_, &QPushButton::clicked, this, &Img2ImgView::onCancelClicked);
    connect(gallery_, &ImageGalleryWidget::sendToExtras, this, &Img2ImgView::sendToExtras);

    splitter->addWidget(rightContainer);
    splitter->setStretchFactor(0, 1);
    splitter->setStretchFactor(1, 1);

    mainLayout->addWidget(splitter);
}

void Img2ImgView::onLoadInitImage() {
    QString file = QFileDialog::getOpenFileName(this, "Select Initial Image", "",
        "Images (*.png *.jpg *.jpeg *.bmp *.webp);;All Files (*)");
    if (!file.isEmpty()) {
        QImage img(file);
        if (!img.isNull()) {
            setInitImage(img);
        }
    }
}

void Img2ImgView::onClearInitImage() {
    initImage_ = QImage();
    initImageLabel_->setText("No Image Selected");
    initImageLabel_->setPixmap(QPixmap());
}

void Img2ImgView::setInitImage(const QImage& img) {
    initImage_ = img;
    if (!img.isNull()) {
        QPixmap pix = QPixmap::fromImage(img).scaled(200, 160, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        initImageLabel_->setPixmap(pix);
    } else {
        onClearInitImage();
    }
}

void Img2ImgView::onLoadMaskImage() {
    QString file = QFileDialog::getOpenFileName(this, "Select Inpainting Mask Image", "",
        "Images (*.png *.jpg *.jpeg *.bmp *.webp);;All Files (*)");
    if (!file.isEmpty()) {
        QImage img(file);
        if (!img.isNull()) {
            maskImage_ = img;
            QPixmap pix = QPixmap::fromImage(img).scaled(180, 100, Qt::KeepAspectRatio, Qt::SmoothTransformation);
            maskImageLabel_->setPixmap(pix);
        }
    }
}

void Img2ImgView::onClearMaskImage() {
    maskImage_ = QImage();
    maskImageLabel_->setText("No Mask Selected");
    maskImageLabel_->setPixmap(QPixmap());
}

void Img2ImgView::onMatchDimensionsClicked() {
    if (!initImage_.isNull()) {
        // Round to multiple of 64 for optimal SD performance
        int w = (initImage_.width() / 64) * 64;
        int h = (initImage_.height() / 64) * 64;
        if (w >= 128) widthSpin_->setValue(w);
        if (h >= 128) heightSpin_->setValue(h);
    }
}

void Img2ImgView::onGenerateClicked() {
    SDGenerationParams params;
    params.is_img2img = true;
    params.init_image = initImage_;
    params.mask_image = maskImage_;
    params.strength = static_cast<float>(strengthSpin_->value());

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

    params.loras = loraWidget_->getLoras();
    params.controlnet = controlNetWidget_->getConfig();
    params.adetailer = aDetailerWidget_->getConfig();

    generateBtn_->setEnabled(false);
    cancelBtn_->setEnabled(true);
    progressBar_->setValue(0);
    progressLabel_->setText("Starting img2img generation...");

    emit generateRequested(params);
}

void Img2ImgView::onCancelClicked() {
    emit cancelRequested();
    cancelBtn_->setEnabled(false);
}

void Img2ImgView::onRandomSeedClicked() {
    seedEdit_->setText("-1");
}

void Img2ImgView::onReuseSeedClicked() {
    if (lastSeedUsed_ >= 0) {
        seedEdit_->setText(QString::number(lastSeedUsed_));
    }
}

void Img2ImgView::onProgress(int step, int total, float time) {
    if (total > 0) {
        int percent = static_cast<int>((static_cast<float>(step) / total) * 100);
        progressBar_->setValue(percent);
        progressLabel_->setText(QString("Step %1 / %2 (%3s)").arg(step).arg(total).arg(time, 0, 'f', 2));
    }
}

void Img2ImgView::onPreview(const QImage& preview, int step) {
    Q_UNUSED(step);
    gallery_->setLivePreview(preview);
}

void Img2ImgView::onGenerationFinished(const SDGenerationResult& result) {
    generateBtn_->setEnabled(true);
    cancelBtn_->setEnabled(false);
    progressBar_->setValue(result.success ? 100 : 0);
    progressLabel_->setText(result.success ? "Generation complete." : QString("Failed: %1").arg(result.error_message));

    if (result.success) {
        gallery_->setImages(result.images, result.generation_infos);
    }
}

void Img2ImgView::onCannyResult(const QImage& result) {
    controlNetWidget_->setCannyPreviewResult(result);
}

void Img2ImgView::setImageAndParameters(const QImage& img, const ParsedPNGInfo& info) {
    setInitImage(img);
    if (!info.prompt.isEmpty()) promptEdit_->setPlainText(info.prompt);
    if (!info.negativePrompt.isEmpty()) negPromptEdit_->setPlainText(info.negativePrompt);
    if (info.steps > 0) stepsSpin_->setValue(info.steps);
    if (info.width > 0) widthSpin_->setValue(info.width);
    if (info.height > 0) heightSpin_->setValue(info.height);
    if (info.cfgScale > 0) cfgSpin_->setValue(info.cfgScale);
    if (info.seed >= 0) seedEdit_->setText(QString::number(info.seed));
    if (info.clipSkip > 0) clipSkipSpin_->setValue(info.clipSkip);
    if (info.denoisingStrength > 0) strengthSpin_->setValue(info.denoisingStrength);

    int idx = samplerCombo_->findText(info.sampler, Qt::MatchFixedString | Qt::MatchCaseSensitive);
    if (idx < 0) idx = samplerCombo_->findText(info.sampler, Qt::MatchContains);
    if (idx >= 0) samplerCombo_->setCurrentIndex(idx);
}
