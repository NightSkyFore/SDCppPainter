#pragma once

#include "backend/SDTypes.h"
#include "backend/PNGInfoReader.h"
#include "LoraWidget.h"
#include "ControlNetWidget.h"
#include "ADetailerWidget.h"
#include "HiresFixWidget.h"
#include "ImageGalleryWidget.h"
#include <QWidget>
#include <QPlainTextEdit>
#include <QComboBox>
#include <QSlider>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QLineEdit>
#include <QProgressBar>
#include <QLabel>
#include <QPushButton>

class Txt2ImgView : public QWidget {
    Q_OBJECT

public:
    explicit Txt2ImgView(QWidget* parent = nullptr);

    void setParameters(const ParsedPNGInfo& info);
    ImageGalleryWidget* gallery() const { return gallery_; }
    LoraWidget* lora() const { return loraWidget_; }
    ControlNetWidget* controlNet() const { return controlNetWidget_; }
    ADetailerWidget* adetailer() const { return aDetailerWidget_; }
    HiresFixWidget* hiresFix() const { return hiresFixWidget_; }

signals:
    void generateRequested(const SDGenerationParams& params);
    void cancelRequested();
    void sendToImg2Img(const QImage& img, const QString& info);
    void sendToExtras(const QImage& img);
    void requestCanny(const QImage& img, float high, float low, bool invert);

public slots:
    void onProgress(int step, int total, float time);
    void onPreview(const QImage& preview, int step);
    void onGenerationFinished(const SDGenerationResult& result);
    void onCannyResult(const QImage& result);

private slots:
    void onGenerateClicked();
    void onCancelClicked();
    void onRandomSeedClicked();
    void onReuseSeedClicked();
    void onSwapDimensionsClicked();

private:
    void setupUi();

    // Left controls
    QPlainTextEdit* promptEdit_ = nullptr;
    QPlainTextEdit* negPromptEdit_ = nullptr;
    QComboBox* samplerCombo_ = nullptr;
    QSlider* stepsSlider_ = nullptr;
    QSpinBox* stepsSpin_ = nullptr;
    QSlider* widthSlider_ = nullptr;
    QSpinBox* widthSpin_ = nullptr;
    QSlider* heightSlider_ = nullptr;
    QSpinBox* heightSpin_ = nullptr;
    QSlider* cfgSlider_ = nullptr;
    QDoubleSpinBox* cfgSpin_ = nullptr;
    QLineEdit* seedEdit_ = nullptr;
    QSpinBox* batchSpin_ = nullptr;
    QSlider* clipSkipSlider_ = nullptr;
    QSpinBox* clipSkipSpin_ = nullptr;

    LoraWidget* loraWidget_ = nullptr;
    ControlNetWidget* controlNetWidget_ = nullptr;
    ADetailerWidget* aDetailerWidget_ = nullptr;
    HiresFixWidget* hiresFixWidget_ = nullptr;

    // Right controls
    QPushButton* generateBtn_ = nullptr;
    QPushButton* cancelBtn_ = nullptr;
    QProgressBar* progressBar_ = nullptr;
    QLabel* progressLabel_ = nullptr;
    ImageGalleryWidget* gallery_ = nullptr;

    int64_t lastSeedUsed_ = -1;
};
