#pragma once

#include "backend/SDTypes.h"
#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QLabel>
#include <QPushButton>
#include <QSlider>
#include <QSpinBox>
#include <QWidget>

/**
 * WebUI-style Hires.fix widget for high-resolution second-pass generation.
 */
class HiresFixWidget : public QWidget {
    Q_OBJECT

public:
    explicit HiresFixWidget(QWidget* parent = nullptr);

    SDHiresConfig getConfig() const;
    void setBaseDimensions(int width, int height);
    void refreshUpscalerModels();

private slots:
    void onUpscalerChanged(int index);
    void onBrowseModel();
    void updateTargetPreview();

private:
    void populateModelCombo(const QString& selectPath = QString());
    QString selectedModelPath() const;

    int baseWidth_ = 512;
    int baseHeight_ = 512;

    QCheckBox* enableCb_ = nullptr;
    QLabel* targetLabel_ = nullptr;
    QWidget* contentWidget_ = nullptr;

    QComboBox* upscalerCombo_ = nullptr;
    QWidget* modelPanel_ = nullptr;
    QComboBox* modelCombo_ = nullptr;
    QPushButton* browseModelBtn_ = nullptr;
    QSpinBox* tileSizeSpin_ = nullptr;

    QSlider* stepsSlider_ = nullptr;
    QSpinBox* stepsSpin_ = nullptr;

    QSlider* denoisingSlider_ = nullptr;
    QDoubleSpinBox* denoisingSpin_ = nullptr;

    QSlider* scaleSlider_ = nullptr;
    QDoubleSpinBox* scaleSpin_ = nullptr;

    QSpinBox* targetWidthSpin_ = nullptr;
    QSpinBox* targetHeightSpin_ = nullptr;
};
