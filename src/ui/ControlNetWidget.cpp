#include "ControlNetWidget.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QFileDialog>
#include <QGroupBox>

ControlNetWidget::ControlNetWidget(QWidget* parent)
    : QWidget(parent) {
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(6);

    enableCb_ = new QCheckBox("Enable ControlNet", this);
    mainLayout->addWidget(enableCb_);

    auto* contentWidget = new QWidget(this);
    auto* formLayout = new QFormLayout(contentWidget);
    formLayout->setContentsMargins(0, 0, 0, 0);

    // Model path
    auto* modelLayout = new QHBoxLayout();
    modelPathEdit_ = new QLineEdit(this);
    modelPathEdit_->setPlaceholderText("ControlNet model path (.safetensors, .gguf, .bin)");
    browseModelBtn_ = new QPushButton("Browse...", this);
    modelLayout->addWidget(modelPathEdit_);
    modelLayout->addWidget(browseModelBtn_);
    formLayout->addRow("Model:", modelLayout);

    // Control Type
    typeCombo_ = new QComboBox(this);
    typeCombo_->addItems({
        "canny", "depth", "openpose", "scribble",
        "normal", "segment", "lineart", "tile", "repaint"
    });
    formLayout->addRow("Control Type:", typeCombo_);

    // Strength
    auto* strengthLayout = new QHBoxLayout();
    strengthSlider_ = new QSlider(Qt::Horizontal, this);
    strengthSlider_->setRange(0, 200); // 0.00 to 2.00
    strengthSlider_->setValue(100);

    strengthSpin_ = new QDoubleSpinBox(this);
    strengthSpin_->setRange(0.0, 2.0);
    strengthSpin_->setSingleStep(0.05);
    strengthSpin_->setValue(1.0);

    strengthLayout->addWidget(strengthSlider_);
    strengthLayout->addWidget(strengthSpin_);
    formLayout->addRow("Weight / Strength:", strengthLayout);

    connect(strengthSlider_, &QSlider::valueChanged, this, [this](int v) {
        strengthSpin_->setValue(v / 100.0);
    });
    connect(strengthSpin_, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [this](double v) {
        strengthSlider_->setValue(static_cast<int>(v * 100));
    });

    // Reference Image
    auto* imgGroupBox = new QGroupBox("Control Image", this);
    auto* imgLayout = new QVBoxLayout(imgGroupBox);

    imagePreviewLabel_ = new QLabel("No Image Selected", this);
    imagePreviewLabel_->setAlignment(Qt::AlignCenter);
    imagePreviewLabel_->setMinimumSize(180, 140);
    imagePreviewLabel_->setStyleSheet("border: 1px dashed #666; background-color: #222;");
    imgLayout->addWidget(imagePreviewLabel_);

    auto* imgBtnLayout = new QHBoxLayout();
    loadImageBtn_ = new QPushButton("Load Image...", this);
    clearImageBtn_ = new QPushButton("Clear", this);
    imgBtnLayout->addWidget(loadImageBtn_);
    imgBtnLayout->addWidget(clearImageBtn_);
    imgLayout->addLayout(imgBtnLayout);

    formLayout->addRow(imgGroupBox);

    // Canny Preprocessor Panel
    cannyPanel_ = new QWidget(this);
    auto* cannyLayout = new QHBoxLayout(cannyPanel_);
    cannyLayout->setContentsMargins(0, 0, 0, 0);

    cannyLowSpin_ = new QDoubleSpinBox(this);
    cannyLowSpin_->setRange(0.01, 1.0);
    cannyLowSpin_->setSingleStep(0.01);
    cannyLowSpin_->setValue(0.08);

    cannyHighSpin_ = new QDoubleSpinBox(this);
    cannyHighSpin_->setRange(0.01, 1.0);
    cannyHighSpin_->setSingleStep(0.01);
    cannyHighSpin_->setValue(0.08);

    cannyInvertCb_ = new QCheckBox("Invert", this);
    previewCannyBtn_ = new QPushButton("Run Preprocessor", this);

    cannyLayout->addWidget(new QLabel("Low:"));
    cannyLayout->addWidget(cannyLowSpin_);
    cannyLayout->addWidget(new QLabel("High:"));
    cannyLayout->addWidget(cannyHighSpin_);
    cannyLayout->addWidget(cannyInvertCb_);
    cannyLayout->addWidget(previewCannyBtn_);

    formLayout->addRow("Preprocessor (Canny):", cannyPanel_);

    mainLayout->addWidget(contentWidget);

    // State bindings
    contentWidget->setEnabled(false);
    connect(enableCb_, &QCheckBox::toggled, contentWidget, &QWidget::setEnabled);

    connect(browseModelBtn_, &QPushButton::clicked, this, &ControlNetWidget::onBrowseModel);
    connect(loadImageBtn_, &QPushButton::clicked, this, &ControlNetWidget::onLoadImage);
    connect(clearImageBtn_, &QPushButton::clicked, this, &ControlNetWidget::onClearImage);
    connect(previewCannyBtn_, &QPushButton::clicked, this, &ControlNetWidget::onPreviewCannyClicked);
    connect(typeCombo_, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &ControlNetWidget::onTypeChanged);
}

void ControlNetWidget::onBrowseModel() {
    QString file = QFileDialog::getOpenFileName(this, "Select ControlNet Model", "",
        "Model Files (*.safetensors *.gguf *.bin *.pth *.onnx);;All Files (*)");
    if (!file.isEmpty()) {
        modelPathEdit_->setText(file);
    }
}

void ControlNetWidget::onLoadImage() {
    QString file = QFileDialog::getOpenFileName(this, "Select Control Image", "",
        "Images (*.png *.jpg *.jpeg *.bmp *.webp);;All Files (*)");
    if (!file.isEmpty()) {
        QImage img(file);
        if (!img.isNull()) {
            setControlImage(img);
        }
    }
}

void ControlNetWidget::onClearImage() {
    currentImage_ = QImage();
    imagePreviewLabel_->setText("No Image Selected");
    imagePreviewLabel_->setPixmap(QPixmap());
}

void ControlNetWidget::setControlImage(const QImage& img) {
    currentImage_ = img;
    if (!img.isNull()) {
        QPixmap pix = QPixmap::fromImage(img).scaled(200, 160, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        imagePreviewLabel_->setPixmap(pix);
    } else {
        onClearImage();
    }
}

void ControlNetWidget::onPreviewCannyClicked() {
    if (currentImage_.isNull()) return;
    emit requestCannyPreprocessor(currentImage_,
                                  static_cast<float>(cannyHighSpin_->value()),
                                  static_cast<float>(cannyLowSpin_->value()),
                                  cannyInvertCb_->isChecked());
}

void ControlNetWidget::setCannyPreviewResult(const QImage& result) {
    if (!result.isNull()) {
        setControlImage(result);
    }
}

void ControlNetWidget::onTypeChanged(int index) {
    QString type = typeCombo_->itemText(index);
    cannyPanel_->setVisible(type == "canny");
}

SDControlNetConfig ControlNetWidget::getConfig() const {
    SDControlNetConfig cfg;
    cfg.enabled = enableCb_->isChecked();
    cfg.model_path = modelPathEdit_->text().trimmed();
    cfg.control_type = typeCombo_->currentText();
    cfg.strength = static_cast<float>(strengthSpin_->value());
    cfg.control_image = currentImage_;
    return cfg;
}
