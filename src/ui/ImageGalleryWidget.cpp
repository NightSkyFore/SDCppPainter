#include "ImageGalleryWidget.h"
#include "backend/PNGInfoReader.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFileDialog>
#include <QClipboard>
#include <QApplication>
#include <QMessageBox>

ImageGalleryWidget::ImageGalleryWidget(QWidget* parent)
    : QWidget(parent) {
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(6);

    // Main image viewer
    mainDisplay_ = new QLabel("Output will appear here", this);
    mainDisplay_->setAlignment(Qt::AlignCenter);
    mainDisplay_->setMinimumSize(320, 320);
    mainDisplay_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    mainDisplay_->setStyleSheet("border: 1px solid #444; background-color: #1a1a1a;");
    mainLayout->addWidget(mainDisplay_, 1);

    // Thumbnail strip for batch results
    thumbnailList_ = new QListWidget(this);
    thumbnailList_->setViewMode(QListView::IconMode);
    thumbnailList_->setIconSize(QSize(64, 64));
    thumbnailList_->setMaximumHeight(85);
    thumbnailList_->setSpacing(6);
    thumbnailList_->setVisible(false);
    mainLayout->addWidget(thumbnailList_);

    // Action buttons
    auto* btnLayout = new QHBoxLayout();
    saveBtn_ = new QPushButton("Save Image...", this);
    copyBtn_ = new QPushButton("Copy", this);
    sendImg2ImgBtn_ = new QPushButton("Send to img2img", this);
    sendExtrasBtn_ = new QPushButton("Send to Extras", this);

    btnLayout->addWidget(saveBtn_);
    btnLayout->addWidget(copyBtn_);
    btnLayout->addWidget(sendImg2ImgBtn_);
    btnLayout->addWidget(sendExtrasBtn_);
    mainLayout->addLayout(btnLayout);

    // Generation info text
    infoTextEdit_ = new QTextEdit(this);
    infoTextEdit_->setReadOnly(true);
    infoTextEdit_->setMaximumHeight(90);
    infoTextEdit_->setPlaceholderText("Generation metadata");
    mainLayout->addWidget(infoTextEdit_);

    connect(thumbnailList_, &QListWidget::currentRowChanged, this, &ImageGalleryWidget::onThumbnailClicked);
    connect(saveBtn_, &QPushButton::clicked, this, &ImageGalleryWidget::onSaveClicked);
    connect(copyBtn_, &QPushButton::clicked, this, &ImageGalleryWidget::onCopyClicked);
    connect(sendImg2ImgBtn_, &QPushButton::clicked, this, &ImageGalleryWidget::onSendToImg2ImgClicked);
    connect(sendExtrasBtn_, &QPushButton::clicked, this, &ImageGalleryWidget::onSendToExtrasClicked);
}

void ImageGalleryWidget::setImages(const QList<QImage>& images, const QStringList& infos) {
    images_ = images;
    infos_ = infos;
    isShowingLivePreview_ = false;
    livePreviewImage_ = QImage();

    thumbnailList_->clear();
    if (images_.size() > 1) {
        thumbnailList_->setVisible(true);
        for (int i = 0; i < images_.size(); ++i) {
            auto* item = new QListWidgetItem(QIcon(QPixmap::fromImage(images_[i])), QString::number(i + 1));
            thumbnailList_->addItem(item);
        }
    } else {
        thumbnailList_->setVisible(false);
    }

    currentIndex_ = images_.isEmpty() ? -1 : 0;
    updateMainDisplay();
}

void ImageGalleryWidget::setLivePreview(const QImage& preview) {
    if (preview.isNull()) return;
    livePreviewImage_ = preview;
    isShowingLivePreview_ = true;
    updateMainDisplay();
}

void ImageGalleryWidget::clear() {
    images_.clear();
    infos_.clear();
    currentIndex_ = -1;
    isShowingLivePreview_ = false;
    livePreviewImage_ = QImage();
    thumbnailList_->clear();
    thumbnailList_->setVisible(false);
    mainDisplay_->setText("Output will appear here");
    mainDisplay_->setPixmap(QPixmap());
    infoTextEdit_->clear();
}

QImage ImageGalleryWidget::getCurrentImage() const {
    if (isShowingLivePreview_ && !livePreviewImage_.isNull()) {
        return livePreviewImage_;
    }
    if (currentIndex_ >= 0 && currentIndex_ < images_.size()) {
        return images_[currentIndex_];
    }
    return QImage();
}

QString ImageGalleryWidget::getCurrentInfo() const {
    if (currentIndex_ >= 0 && currentIndex_ < infos_.size()) {
        return infos_[currentIndex_];
    }
    return QString();
}

void ImageGalleryWidget::updateMainDisplay() {
    QImage toShow = getCurrentImage();
    if (!toShow.isNull()) {
        QPixmap pix = QPixmap::fromImage(toShow);
        QSize targetSize = mainDisplay_->size();
        mainDisplay_->setPixmap(pix.scaled(targetSize, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    } else {
        mainDisplay_->setText("Output will appear here");
        mainDisplay_->setPixmap(QPixmap());
    }

    if (!isShowingLivePreview_ && currentIndex_ >= 0 && currentIndex_ < infos_.size()) {
        infoTextEdit_->setPlainText(infos_[currentIndex_]);
    }
}

void ImageGalleryWidget::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    updateMainDisplay();
}

void ImageGalleryWidget::onThumbnailClicked(int row) {
    if (row >= 0 && row < images_.size()) {
        currentIndex_ = row;
        isShowingLivePreview_ = false;
        updateMainDisplay();
    }
}

void ImageGalleryWidget::onSaveClicked() {
    QImage img = getCurrentImage();
    if (img.isNull()) {
        QMessageBox::warning(this, "Save Image", "No image to save.");
        return;
    }

    QString filter = "PNG Image (*.png);;JPEG Image (*.jpg *.jpeg);;WebP Image (*.webp)";
    QString path = QFileDialog::getSaveFileName(this, "Save Generated Image", "generated.png", filter);
    if (!path.isEmpty()) {
        QString info = getCurrentInfo();
        if (path.endsWith(".png", Qt::CaseInsensitive)) {
            PNGInfoReader::saveImageWithInfo(path, img, info);
        } else {
            img.save(path);
        }
    }
}

void ImageGalleryWidget::onCopyClicked() {
    QImage img = getCurrentImage();
    if (!img.isNull()) {
        QClipboard* cb = QApplication::clipboard();
        cb->setImage(img);
    }
}

void ImageGalleryWidget::onSendToImg2ImgClicked() {
    QImage img = getCurrentImage();
    if (!img.isNull()) {
        emit sendToImg2Img(img, getCurrentInfo());
    }
}

void ImageGalleryWidget::onSendToExtrasClicked() {
    QImage img = getCurrentImage();
    if (!img.isNull()) {
        emit sendToExtras(img);
    }
}
