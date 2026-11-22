#pragma once

#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QListWidget>
#include <QTextEdit>
#include <QList>
#include <QImage>

class ImageGalleryWidget : public QWidget {
    Q_OBJECT

public:
    explicit ImageGalleryWidget(QWidget* parent = nullptr);

    void setImages(const QList<QImage>& images, const QStringList& infos = QStringList());
    void setLivePreview(const QImage& preview);
    void clear();

    QImage getCurrentImage() const;
    QString getCurrentInfo() const;

signals:
    void sendToImg2Img(const QImage& img, const QString& info);
    void sendToExtras(const QImage& img);

private slots:
    void onThumbnailClicked(int row);
    void onSaveClicked();
    void onCopyClicked();
    void onSendToImg2ImgClicked();
    void onSendToExtrasClicked();

protected:
    void resizeEvent(QResizeEvent* event) override;

private:
    void updateMainDisplay();

    QLabel* mainDisplay_ = nullptr;
    QListWidget* thumbnailList_ = nullptr;
    QTextEdit* infoTextEdit_ = nullptr;

    QPushButton* saveBtn_ = nullptr;
    QPushButton* copyBtn_ = nullptr;
    QPushButton* sendImg2ImgBtn_ = nullptr;
    QPushButton* sendExtrasBtn_ = nullptr;

    QList<QImage> images_;
    QStringList infos_;
    int currentIndex_ = -1;
    QImage livePreviewImage_;
    bool isShowingLivePreview_ = false;
};
