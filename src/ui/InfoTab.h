#pragma once

#include "backend/PNGInfoReader.h"
#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QTextEdit>
#include <QTableWidget>

class InfoTab : public QWidget {
    Q_OBJECT

public:
    explicit InfoTab(QWidget* parent = nullptr);

    void loadImage(const QString& path);
    void setImage(const QImage& img, const QString& rawInfo = QString());

signals:
    void sendToTxt2Img(const ParsedPNGInfo& info);
    void sendToImg2Img(const QImage& img, const ParsedPNGInfo& info);
    void sendToExtras(const QImage& img);

protected:
    void dragEnterEvent(QDragEnterEvent* event) override;
    void dropEvent(QDropEvent* event) override;

private slots:
    void onBrowseImage();
    void onSendToTxt2Img();
    void onSendToImg2Img();
    void onSendToExtras();

private:
    void displayParsedInfo(const ParsedPNGInfo& info);

    QLabel* imagePreview_ = nullptr;
    QPushButton* browseBtn_ = nullptr;

    QTextEdit* rawTextEdit_ = nullptr;
    QTableWidget* infoTable_ = nullptr;

    QPushButton* sendTxt2ImgBtn_ = nullptr;
    QPushButton* sendImg2ImgBtn_ = nullptr;
    QPushButton* sendExtrasBtn_ = nullptr;

    QImage currentImage_;
    ParsedPNGInfo currentInfo_;
};
