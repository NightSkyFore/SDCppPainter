#include "ExtraTab.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QSplitter>
#include <QFileDialog>
#include <QGroupBox>
#include <QMessageBox>

ExtraTab::ExtraTab(QWidget* parent)
    : QWidget(parent) {
    auto* mainLayout = new QHBoxLayout(this);
    mainLayout->setContentsMargins(12, 12, 12, 12);

    auto* splitter = new QSplitter(Qt::Horizontal, this);

    // ================= Left Column (Source Image & Upscale Options) =================
    auto* leftContainer = new QWidget(this);
    auto* leftLayout = new QVBoxLayout(leftContainer);

    auto* inputGroupBox = new QGroupBox("Input Image", leftContainer);
    auto* inputLayout = new QVBoxLayout(inputGroupBox);

    inputImageLabel_ = new QLabel("No Image Selected", inputGroupBox);
    inputImageLabel_->setAlignment(Qt::AlignCenter);
    inputImageLabel_->setMinimumSize(280, 220);
    inputImageLabel_->setStyleSheet("border: 1px dashed #666; background-color: #222;");
    inputLayout->addWidget(inputImageLabel_);

    auto* imgBtnLayout = new QHBoxLayout();
    loadInputBtn_ = new QPushButton("Load Image...", inputGroupBox);
    clearInputBtn_ = new QPushButton("Clear", inputGroupBox);
    imgBtnLayout->addWidget(loadInputBtn_);
    imgBtnLayout->addWidget(clearInputBtn_);
    inputLayout->addLayout(imgBtnLayout);

    leftLayout->addWidget(inputGroupBox);

    // Model and options
    auto* optGroupBox = new QGroupBox("Upscaler Options", leftContainer);
    auto* formLayout = new QFormLayout(optGroupBox);

    auto* modelLayout = new QHBoxLayout();
    modelPathEdit_ = new QLineEdit(optGroupBox);
    modelPathEdit_->setPlaceholderText("Path to ESRGAN / Upscaler model (.pth, .safetensors, .bin)");
    browseModelBtn_ = new QPushButton("Browse...", optGroupBox);
    modelLayout->addWidget(modelPathEdit_);
    modelLayout->addWidget(browseModelBtn_);
    formLayout->addRow("Upscaler Model:", modelLayout);

    tileSizeSpin_ = new QSpinBox(optGroupBox);
    tileSizeSpin_->setRange(32, 1024);
    tileSizeSpin_->setSingleStep(32);
    tileSizeSpin_->setValue(128);
    formLayout->addRow("Tile Size:", tileSizeSpin_);

    leftLayout->addWidget(optGroupBox);

    // Upscale action
    upscaleBtn_ = new QPushButton("Upscale Image", leftContainer);
    upscaleBtn_->setMinimumHeight(44);
    upscaleBtn_->setStyleSheet("QPushButton { font-size: 15px; font-weight: bold; background-color: #2b5c8f; color: white; border-radius: 4px; } QPushButton:hover { background-color: #3574b3; }");
    leftLayout->addWidget(upscaleBtn_);

    progressBar_ = new QProgressBar(leftContainer);
    progressBar_->setRange(0, 100);
    progressBar_->setValue(0);
    leftLayout->addWidget(progressBar_);

    statusLabel_ = new QLabel("Ready", leftContainer);
    leftLayout->addWidget(statusLabel_);

    splitter->addWidget(leftContainer);

    // ================= Right Column (Upscaled Result) =================
    auto* rightContainer = new QGroupBox("Upscaled Result", this);
    auto* rightLayout = new QVBoxLayout(rightContainer);

    resultImageLabel_ = new QLabel("Result will appear here", rightContainer);
    resultImageLabel_->setAlignment(Qt::AlignCenter);
    resultImageLabel_->setMinimumSize(320, 320);
    resultImageLabel_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    resultImageLabel_->setStyleSheet("border: 1px solid #444; background-color: #1a1a1a;");
    rightLayout->addWidget(resultImageLabel_, 1);

    saveResultBtn_ = new QPushButton("Save Upscaled Image...", rightContainer);
    saveResultBtn_->setMinimumHeight(36);
    rightLayout->addWidget(saveResultBtn_);

    splitter->addWidget(rightContainer);
    splitter->setStretchFactor(0, 1);
    splitter->setStretchFactor(1, 1);

    mainLayout->addWidget(splitter);

    connect(loadInputBtn_, &QPushButton::clicked, this, &ExtraTab::onLoadImage);
    connect(clearInputBtn_, &QPushButton::clicked, this, &ExtraTab::onClearImage);
    connect(browseModelBtn_, &QPushButton::clicked, this, &ExtraTab::onBrowseModel);
    connect(upscaleBtn_, &QPushButton::clicked, this, &ExtraTab::onUpscaleClicked);
    connect(saveResultBtn_, &QPushButton::clicked, this, &ExtraTab::onSaveResult);
}

void ExtraTab::setInputImage(const QImage& img) {
    inputImage_ = img;
    if (!img.isNull()) {
        QPixmap pix = QPixmap::fromImage(img).scaled(280, 220, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        inputImageLabel_->setPixmap(pix);
    } else {
        onClearImage();
    }
}

void ExtraTab::onLoadImage() {
    QString file = QFileDialog::getOpenFileName(this, "Select Image to Upscale", "",
        "Images (*.png *.jpg *.jpeg *.bmp *.webp);;All Files (*)");
    if (!file.isEmpty()) {
        QImage img(file);
        if (!img.isNull()) {
            setInputImage(img);
        }
    }
}

void ExtraTab::onClearImage() {
    inputImage_ = QImage();
    inputImageLabel_->setText("No Image Selected");
    inputImageLabel_->setPixmap(QPixmap());
}

void ExtraTab::onBrowseModel() {
    QString file = QFileDialog::getOpenFileName(this, "Select Upscaler Model", "",
        "Model Files (*.safetensors *.pth *.bin *.onnx);;All Files (*)");
    if (!file.isEmpty()) {
        modelPathEdit_->setText(file);
    }
}

void ExtraTab::onUpscaleClicked() {
    if (inputImage_.isNull()) {
        QMessageBox::warning(this, "Upscale", "Please load an input image first.");
        return;
    }
    if (modelPathEdit_->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "Upscale", "Please select an upscaler model.");
        return;
    }

    SDUpscaleParams params;
    params.input_image = inputImage_;
    params.model_path = modelPathEdit_->text().trimmed();
    params.tile_size = tileSizeSpin_->value();
    params.backend = "vulkan";

    upscaleBtn_->setEnabled(false);
    progressBar_->setRange(0, 100);
    progressBar_->setValue(0);
    progressBar_->setVisible(true);
    statusLabel_->setText("Starting upscale...");

    emit upscaleRequested(params);
}

void ExtraTab::onProgress(int step, int total, float time) {
    if (total > 0) {
        if (progressBar_->maximum() != 100) {
            progressBar_->setRange(0, 100);
        }
        int percent = static_cast<int>((static_cast<float>(step) / total) * 100);
        progressBar_->setValue(percent);
        if (step > 0) {
            statusLabel_->setText(QString("Tile %1 / %2 (%3s)").arg(step).arg(total).arg(time, 0, 'f', 2));
        } else {
            statusLabel_->setText(QString("Upscaling 0 / %1 tiles...").arg(total));
        }
    }
}

void ExtraTab::onUpscaleFinished(bool success, const QImage& result, const QString& error) {
    upscaleBtn_->setEnabled(true);
    progressBar_->setRange(0, 100);
    progressBar_->setValue(success ? 100 : 0);

    if (success && !result.isNull()) {
        resultImage_ = result;
        QPixmap pix = QPixmap::fromImage(result);
        resultImageLabel_->setPixmap(pix.scaled(resultImageLabel_->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
        statusLabel_->setText(QString("Upscale completed: %1x%2").arg(result.width()).arg(result.height()));
    } else {
        statusLabel_->setText(QString("Upscale failed: %1").arg(error));
        QMessageBox::critical(this, "Upscale Error", error);
    }
}

void ExtraTab::onSaveResult() {
    if (resultImage_.isNull()) {
        QMessageBox::warning(this, "Save", "No upscaled image to save.");
        return;
    }
    QString file = QFileDialog::getSaveFileName(this, "Save Upscaled Image", "upscaled.png",
        "PNG Image (*.png);;JPEG Image (*.jpg *.jpeg);;WebP Image (*.webp)");
    if (!file.isEmpty()) {
        resultImage_.save(file);
    }
}
