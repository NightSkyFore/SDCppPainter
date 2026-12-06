#pragma once

#include "backend/SDTypes.h"
#include "backend/PNGInfoReader.h"
#include "LoraWidget.h"
#include "ControlNetWidget.h"
#include "ADetailerWidget.h"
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

class Img2ImgView : public QWidget {
    Q_OBJECT

public:
    explicit Img2ImgView(QWidget* parent = nullptr);

    void setImageAndParameters(const QImage& img, const ParsedPNGInfo& info);
    void setInitImage(const QImage& img);

    ImageGalleryWidget* gallery() const { return gallery_; }
    LoraWidget* lora() const { return loraWidget_; }
    ControlNetWidget* controlNet() const { return controlNetWidget_; }
    ADetailerWidget* adetailer() const { return aDetailerWidget_; }

signals:
    void generateRequested(const SDGenerationParams& params);
    void cancelRequested();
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
    void onLoadInitImage();
    void onClearInitImage();
    void onLoadMaskImage();
    void onClearMaskImage();
    void onMatchDimensionsClicked();
    void onRandomSeedClicked();
    void onReuseSeedClicked();

private:
    void setupUi();

    // Init and Mask image widgets
    QLabel* initImageLabel_ = nullptr;
    QPushButton* loadInitBtn_ = nullptr;
    QPushButton* clearInitBtn_ = nullptr;
    QPushButton* matchDimBtn_ = nullptr;

    QLabel* maskImageLabel_ = nullptr;
    QPushButton* loadMaskBtn_ = nullptr;
    QPushButton* clearMaskBtn_ = nullptr;

    QImage initImage_;
    QImage maskImage_;

    // Denoising strength
    QSlider* strengthSlider_ = nullptr;
    QDoubleSpinBox* strengthSpin_ = nullptr;

    // Prompts
    QPlainTextEdit* promptEdit_ = nullptr;
    QPlainTextEdit* negPromptEdit_ = nullptr;

    // Parameters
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

    // Right controls
    QPushButton* generateBtn_ = nullptr;
    QPushButton* cancelBtn_ = nullptr;
    QProgressBar* progressBar_ = nullptr;
    QLabel* progressLabel_ = nullptr;
    ImageGalleryWidget* gallery_ = nullptr;

    int64_t lastSeedUsed_ = -1;
};
