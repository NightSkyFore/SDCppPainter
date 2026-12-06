#pragma once

#include "backend/SDTypes.h"
#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QLineEdit>
#include <QSpinBox>
#include <QProgressBar>

class ExtraTab : public QWidget {
    Q_OBJECT

public:
    explicit ExtraTab(QWidget* parent = nullptr);

    void setInputImage(const QImage& img);

signals:
    void upscaleRequested(const SDUpscaleParams& params);

public slots:
    void onProgress(int step, int total, float time);
    void onUpscaleFinished(bool success, const QImage& result, const QString& error);

private slots:
    void onLoadImage();
    void onClearImage();
    void onBrowseModel();
    void onUpscaleClicked();
    void onSaveResult();

private:
    QLabel* inputImageLabel_ = nullptr;
    QPushButton* loadInputBtn_ = nullptr;
    QPushButton* clearInputBtn_ = nullptr;

    QLineEdit* modelPathEdit_ = nullptr;
    QPushButton* browseModelBtn_ = nullptr;
    QSpinBox* tileSizeSpin_ = nullptr;

    QPushButton* upscaleBtn_ = nullptr;
    QProgressBar* progressBar_ = nullptr;
    QLabel* statusLabel_ = nullptr;

    QLabel* resultImageLabel_ = nullptr;
    QPushButton* saveResultBtn_ = nullptr;

    QImage inputImage_;
    QImage resultImage_;
};
