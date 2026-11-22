#include "InfoTab.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QSplitter>
#include <QFileDialog>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QMimeData>
#include <QHeaderView>
#include <QGroupBox>

InfoTab::InfoTab(QWidget* parent)
    : QWidget(parent) {
    setAcceptDrops(true);

    auto* mainLayout = new QHBoxLayout(this);
    mainLayout->setContentsMargins(12, 12, 12, 12);

    auto* splitter = new QSplitter(Qt::Horizontal, this);

    // Left side: Image preview and load button
    auto* leftContainer = new QGroupBox("Source Image", this);
    auto* leftLayout = new QVBoxLayout(leftContainer);

    imagePreview_ = new QLabel("Drag & Drop PNG image here\nor click Browse", this);
    imagePreview_->setAlignment(Qt::AlignCenter);
    imagePreview_->setMinimumSize(320, 320);
    imagePreview_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    imagePreview_->setStyleSheet("border: 2px dashed #666; background-color: #1a1a1a;");
    leftLayout->addWidget(imagePreview_, 1);

    browseBtn_ = new QPushButton("Browse Image...", this);
    leftLayout->addWidget(browseBtn_);

    splitter->addWidget(leftContainer);

    // Right side: Metadata display and send buttons
    auto* rightContainer = new QWidget(this);
    auto* rightLayout = new QVBoxLayout(rightContainer);

    // Buttons
    auto* btnLayout = new QHBoxLayout();
    sendTxt2ImgBtn_ = new QPushButton("Send to txt2img", this);
    sendImg2ImgBtn_ = new QPushButton("Send to img2img", this);
    sendExtrasBtn_ = new QPushButton("Send to Extras", this);
    sendTxt2ImgBtn_->setMinimumHeight(36);
    sendImg2ImgBtn_->setMinimumHeight(36);
    sendExtrasBtn_->setMinimumHeight(36);

    btnLayout->addWidget(sendTxt2ImgBtn_);
    btnLayout->addWidget(sendImg2ImgBtn_);
    btnLayout->addWidget(sendExtrasBtn_);
    rightLayout->addLayout(btnLayout);

    // Parameters Table
    auto* tableBox = new QGroupBox("Parsed Generation Parameters", rightContainer);
    auto* tableLayout = new QVBoxLayout(tableBox);

    infoTable_ = new QTableWidget(8, 2, this);
    infoTable_->setHorizontalHeaderLabels({"Parameter", "Value"});
    infoTable_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    infoTable_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    infoTable_->verticalHeader()->setVisible(false);
    infoTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);

    QStringList paramNames = {
        "Prompt", "Negative Prompt", "Steps", "Sampler",
        "CFG scale", "Seed", "Size", "Model"
    };
    for (int i = 0; i < paramNames.size(); ++i) {
        infoTable_->setItem(i, 0, new QTableWidgetItem(paramNames[i]));
        infoTable_->setItem(i, 1, new QTableWidgetItem(""));
    }
    tableLayout->addWidget(infoTable_);
    rightLayout->addWidget(tableBox, 1);

    // Raw Metadata Text
    auto* rawBox = new QGroupBox("Raw Metadata Text", rightContainer);
    auto* rawLayout = new QVBoxLayout(rawBox);
    rawTextEdit_ = new QTextEdit(this);
    rawTextEdit_->setReadOnly(true);
    rawLayout->addWidget(rawTextEdit_);
    rightLayout->addWidget(rawBox, 1);

    splitter->addWidget(rightContainer);
    splitter->setStretchFactor(0, 1);
    splitter->setStretchFactor(1, 1);

    mainLayout->addWidget(splitter);

    connect(browseBtn_, &QPushButton::clicked, this, &InfoTab::onBrowseImage);
    connect(sendTxt2ImgBtn_, &QPushButton::clicked, this, &InfoTab::onSendToTxt2Img);
    connect(sendImg2ImgBtn_, &QPushButton::clicked, this, &InfoTab::onSendToImg2Img);
    connect(sendExtrasBtn_, &QPushButton::clicked, this, &InfoTab::onSendToExtras);
}

void InfoTab::loadImage(const QString& path) {
    QImage img(path);
    if (!img.isNull()) {
        currentImage_ = img;
        currentInfo_ = PNGInfoReader::readInfo(path);
        displayParsedInfo(currentInfo_);

        QPixmap pix = QPixmap::fromImage(img);
        imagePreview_->setPixmap(pix.scaled(imagePreview_->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
    }
}

void InfoTab::setImage(const QImage& img, const QString& rawInfo) {
    if (!img.isNull()) {
        currentImage_ = img;
        if (!rawInfo.isEmpty()) {
            currentInfo_ = PNGInfoReader::parseRawText(rawInfo);
        } else {
            currentInfo_ = ParsedPNGInfo();
            currentInfo_.width = img.width();
            currentInfo_.height = img.height();
        }
        displayParsedInfo(currentInfo_);

        QPixmap pix = QPixmap::fromImage(img);
        imagePreview_->setPixmap(pix.scaled(imagePreview_->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
    }
}

void InfoTab::displayParsedInfo(const ParsedPNGInfo& info) {
    rawTextEdit_->setPlainText(info.rawText);

    infoTable_->item(0, 1)->setText(info.prompt);
    infoTable_->item(1, 1)->setText(info.negativePrompt);
    infoTable_->item(2, 1)->setText(QString::number(info.steps));
    infoTable_->item(3, 1)->setText(info.sampler);
    infoTable_->item(4, 1)->setText(QString::number(info.cfgScale));
    infoTable_->item(5, 1)->setText(QString::number(info.seed));
    infoTable_->item(6, 1)->setText(QString("%1x%2").arg(info.width).arg(info.height));
    infoTable_->item(7, 1)->setText(info.model);
}

void InfoTab::dragEnterEvent(QDragEnterEvent* event) {
    if (event->mimeData()->hasUrls()) {
        event->acceptProposedAction();
    }
}

void InfoTab::dropEvent(QDropEvent* event) {
    const QMimeData* mime = event->mimeData();
    if (mime->hasUrls() && !mime->urls().isEmpty()) {
        QString path = mime->urls().first().toLocalFile();
        if (!path.isEmpty()) {
            loadImage(path);
        }
    }
}

void InfoTab::onBrowseImage() {
    QString file = QFileDialog::getOpenFileName(this, "Select Image for PNG Info", "",
        "Images (*.png *.jpg *.jpeg *.webp);;All Files (*)");
    if (!file.isEmpty()) {
        loadImage(file);
    }
}

void InfoTab::onSendToTxt2Img() {
    emit sendToTxt2Img(currentInfo_);
}

void InfoTab::onSendToImg2Img() {
    if (!currentImage_.isNull()) {
        emit sendToImg2Img(currentImage_, currentInfo_);
    }
}

void InfoTab::onSendToExtras() {
    if (!currentImage_.isNull()) {
        emit sendToExtras(currentImage_);
    }
}
