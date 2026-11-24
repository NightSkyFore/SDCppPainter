#include "MainWindow.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QFileDialog>
#include <QStatusBar>
#include <QMessageBox>
#include <QGroupBox>

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent) {
    setupUi();
    setupConnections();
    resize(1280, 850);
}

MainWindow::~MainWindow() = default;

void MainWindow::setupUi() {
    setWindowTitle("SDCppPainter - Stable Diffusion 1.5 C++ Qt Painter");

    auto* centralWidget = new QWidget(this);
    auto* mainLayout = new QVBoxLayout(centralWidget);
    mainLayout->setContentsMargins(8, 8, 8, 8);
    mainLayout->setSpacing(6);

    // ================= Top Header: Model and Backend Configuration =================
    auto* headerBox = new QGroupBox("Model & Hardware Settings", centralWidget);
    auto* headerLayout = new QHBoxLayout(headerBox);
    headerLayout->setContentsMargins(8, 6, 8, 6);
    headerLayout->setSpacing(8);

    // Model path
    headerLayout->addWidget(new QLabel("Checkpoint:"));
    modelPathEdit_ = new QLineEdit();
    modelPathEdit_->setPlaceholderText("SD 1.5 model (.safetensors, .gguf, .ckpt)");
    browseModelBtn_ = new QPushButton("Browse...");
    headerLayout->addWidget(modelPathEdit_, 2);
    headerLayout->addWidget(browseModelBtn_);

    // VAE path (optional)
    headerLayout->addWidget(new QLabel("VAE:"));
    vaePathEdit_ = new QLineEdit();
    vaePathEdit_->setPlaceholderText("Optional VAE (.safetensors, .bin)");
    browseVaeBtn_ = new QPushButton("Browse...");
    headerLayout->addWidget(vaePathEdit_, 1);
    headerLayout->addWidget(browseVaeBtn_);

    // Backend
    headerLayout->addWidget(new QLabel("Device:"));
    backendCombo_ = new QComboBox();
    backendCombo_->addItem("Vulkan (GPU)", "vulkan");
    backendCombo_->addItem("CPU", "cpu");
    headerLayout->addWidget(backendCombo_);

    // Threads
    headerLayout->addWidget(new QLabel("Threads:"));
    threadsSpin_ = new QSpinBox();
    threadsSpin_->setRange(1, 64);
    threadsSpin_->setValue(8);
    headerLayout->addWidget(threadsSpin_);

    // Load button
    loadModelBtn_ = new QPushButton("Load Model");
    loadModelBtn_->setStyleSheet("QPushButton { font-weight: bold; background-color: #2e7d32; color: white; padding: 4px 12px; } QPushButton:hover { background-color: #388e3c; }");
    headerLayout->addWidget(loadModelBtn_);

    modelStatusLabel_ = new QLabel("No model loaded");
    modelStatusLabel_->setStyleSheet("color: #bbb;");
    headerLayout->addWidget(modelStatusLabel_);

    mainLayout->addWidget(headerBox);

    // ================= Central Tab Widget (paint, info, extra) =================
    mainTabWidget_ = new QTabWidget(centralWidget);

    // 1. "paint" tab with subtabs: txt2img and img2img
    auto* paintContainer = new QWidget();
    auto* paintLayout = new QVBoxLayout(paintContainer);
    paintLayout->setContentsMargins(0, 0, 0, 0);

    paintSubTabWidget_ = new QTabWidget(paintContainer);
    txt2ImgView_ = new Txt2ImgView(paintSubTabWidget_);
    img2ImgView_ = new Img2ImgView(paintSubTabWidget_);

    paintSubTabWidget_->addTab(txt2ImgView_, "txt2img");
    paintSubTabWidget_->addTab(img2ImgView_, "img2img");
    paintLayout->addWidget(paintSubTabWidget_);

    mainTabWidget_->addTab(paintContainer, "paint");

    // 2. "info" tab
    infoTab_ = new InfoTab(mainTabWidget_);
    mainTabWidget_->addTab(infoTab_, "info");

    // 3. "extra" tab
    extraTab_ = new ExtraTab(mainTabWidget_);
    mainTabWidget_->addTab(extraTab_, "extra");

    mainLayout->addWidget(mainTabWidget_, 1);

    setCentralWidget(centralWidget);

    statusBar()->showMessage("Ready.");
}

void MainWindow::setupConnections() {
    // Model Header connections
    connect(browseModelBtn_, &QPushButton::clicked, this, &MainWindow::onBrowseModel);
    connect(browseVaeBtn_, &QPushButton::clicked, this, &MainWindow::onBrowseVae);
    connect(loadModelBtn_, &QPushButton::clicked, this, &MainWindow::onLoadModelClicked);

    // Worker Thread connections
    connect(&workerThread_, &SDWorkerThread::modelLoaded, this, &MainWindow::onModelLoaded);
    connect(&workerThread_, &SDWorkerThread::statusChanged, this, [this](const QString& msg) {
        statusBar()->showMessage(msg);
    });

    // txt2img connections
    connect(txt2ImgView_, &Txt2ImgView::generateRequested, &workerThread_, &SDWorkerThread::requestGenerate);
    connect(txt2ImgView_, &Txt2ImgView::cancelRequested, &workerThread_, &SDWorkerThread::requestCancel);
    connect(txt2ImgView_, &Txt2ImgView::requestCanny, &workerThread_, &SDWorkerThread::requestCanny);
    connect(&workerThread_, &SDWorkerThread::generationProgress, txt2ImgView_, &Txt2ImgView::onProgress);
    connect(&workerThread_, &SDWorkerThread::previewReady, txt2ImgView_, &Txt2ImgView::onPreview);
    connect(&workerThread_, &SDWorkerThread::generationFinished, txt2ImgView_, &Txt2ImgView::onGenerationFinished);
    connect(&workerThread_, &SDWorkerThread::cannyFinished, txt2ImgView_, &Txt2ImgView::onCannyResult);

    // img2img connections
    connect(img2ImgView_, &Img2ImgView::generateRequested, &workerThread_, &SDWorkerThread::requestGenerate);
    connect(img2ImgView_, &Img2ImgView::cancelRequested, &workerThread_, &SDWorkerThread::requestCancel);
    connect(img2ImgView_, &Img2ImgView::requestCanny, &workerThread_, &SDWorkerThread::requestCanny);
    connect(&workerThread_, &SDWorkerThread::generationProgress, img2ImgView_, &Img2ImgView::onProgress);
    connect(&workerThread_, &SDWorkerThread::previewReady, img2ImgView_, &Img2ImgView::onPreview);
    connect(&workerThread_, &SDWorkerThread::generationFinished, img2ImgView_, &Img2ImgView::onGenerationFinished);
    connect(&workerThread_, &SDWorkerThread::cannyFinished, img2ImgView_, &Img2ImgView::onCannyResult);

    // Extras connections
    connect(extraTab_, &ExtraTab::upscaleRequested, &workerThread_, &SDWorkerThread::requestUpscale);
    connect(&workerThread_, &SDWorkerThread::upscaleFinished, extraTab_, &ExtraTab::onUpscaleFinished);

    // Cross-tab workflows
    connect(txt2ImgView_, &Txt2ImgView::sendToImg2Img, this, &MainWindow::handleSendToImg2Img);
    connect(txt2ImgView_, &Txt2ImgView::sendToExtras, this, &MainWindow::handleSendToExtras);
    connect(img2ImgView_, &Img2ImgView::sendToExtras, this, &MainWindow::handleSendToExtras);

    connect(infoTab_, &InfoTab::sendToTxt2Img, this, &MainWindow::handleInfoSendToTxt2Img);
    connect(infoTab_, &InfoTab::sendToImg2Img, this, &MainWindow::handleInfoSendToImg2Img);
    connect(infoTab_, &InfoTab::sendToExtras, this, &MainWindow::handleSendToExtras);
}

void MainWindow::onBrowseModel() {
    QString file = QFileDialog::getOpenFileName(this, "Select Stable Diffusion 1.5 Model", "",
        "Model Checkpoints (*.safetensors *.gguf *.ckpt *.bin);;All Files (*)");
    if (!file.isEmpty()) {
        modelPathEdit_->setText(file);
    }
}

void MainWindow::onBrowseVae() {
    QString file = QFileDialog::getOpenFileName(this, "Select VAE Model", "",
        "VAE Models (*.safetensors *.bin *.ckpt);;All Files (*)");
    if (!file.isEmpty()) {
        vaePathEdit_->setText(file);
    }
}

void MainWindow::onLoadModelClicked() {
    QString path = modelPathEdit_->text().trimmed();
    if (path.isEmpty()) {
        QMessageBox::warning(this, "Load Model", "Please select a model checkpoint file.");
        return;
    }

    SDModelConfig config;
    config.model_path = path;
    config.vae_path = vaePathEdit_->text().trimmed();
    config.backend = backendCombo_->currentData().toString();
    config.n_threads = threadsSpin_->value();

    loadModelBtn_->setEnabled(false);
    modelStatusLabel_->setText("Loading model...");
    workerThread_.requestLoadModel(config);
}

void MainWindow::onModelLoaded(bool success, const QString& error, const QString& versionName) {
    loadModelBtn_->setEnabled(true);
    if (success) {
        modelStatusLabel_->setText(QString("Loaded (%1)").arg(versionName.isEmpty() ? "SD 1.5" : versionName));
        modelStatusLabel_->setStyleSheet("color: #4caf50; font-weight: bold;");
        statusBar()->showMessage("Model successfully loaded.", 5000);
    } else {
        modelStatusLabel_->setText("Load Failed");
        modelStatusLabel_->setStyleSheet("color: #f44336; font-weight: bold;");
        QMessageBox::critical(this, "Model Load Error", error);
    }
}

void MainWindow::handleSendToImg2Img(const QImage& img, const QString& rawInfo) {
    mainTabWidget_->setCurrentIndex(0); // paint tab
    paintSubTabWidget_->setCurrentIndex(1); // img2img tab
    ParsedPNGInfo info = PNGInfoReader::parseRawText(rawInfo);
    img2ImgView_->setImageAndParameters(img, info);
}

void MainWindow::handleSendToExtras(const QImage& img) {
    mainTabWidget_->setCurrentIndex(2); // extra tab
    extraTab_->setInputImage(img);
}

void MainWindow::handleInfoSendToTxt2Img(const ParsedPNGInfo& info) {
    mainTabWidget_->setCurrentIndex(0); // paint tab
    paintSubTabWidget_->setCurrentIndex(0); // txt2img tab
    txt2ImgView_->setParameters(info);
}

void MainWindow::handleInfoSendToImg2Img(const QImage& img, const ParsedPNGInfo& info) {
    mainTabWidget_->setCurrentIndex(0); // paint tab
    paintSubTabWidget_->setCurrentIndex(1); // img2img tab
    img2ImgView_->setImageAndParameters(img, info);
}
