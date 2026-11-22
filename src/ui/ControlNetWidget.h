#pragma once

#include "backend/SDTypes.h"
#include <QWidget>
#include <QCheckBox>
#include <QLineEdit>
#include <QComboBox>
#include <QSlider>
#include <QDoubleSpinBox>
#include <QLabel>
#include <QPushButton>

class ControlNetWidget : public QWidget {
    Q_OBJECT

public:
    explicit ControlNetWidget(QWidget* parent = nullptr);

    SDControlNetConfig getConfig() const;
    void setControlImage(const QImage& img);
    void setCannyPreviewResult(const QImage& result);

signals:
    void requestCannyPreprocessor(const QImage& img, float high, float low, bool invert);

private slots:
    void onBrowseModel();
    void onLoadImage();
    void onClearImage();
    void onPreviewCannyClicked();
    void onTypeChanged(int index);

private:
    QCheckBox* enableCb_ = nullptr;
    QLineEdit* modelPathEdit_ = nullptr;
    QPushButton* browseModelBtn_ = nullptr;
    QComboBox* typeCombo_ = nullptr;
    QSlider* strengthSlider_ = nullptr;
    QDoubleSpinBox* strengthSpin_ = nullptr;

    QLabel* imagePreviewLabel_ = nullptr;
    QPushButton* loadImageBtn_ = nullptr;
    QPushButton* clearImageBtn_ = nullptr;

    // Canny preprocessor options
    QWidget* cannyPanel_ = nullptr;
    QDoubleSpinBox* cannyLowSpin_ = nullptr;
    QDoubleSpinBox* cannyHighSpin_ = nullptr;
    QCheckBox* cannyInvertCb_ = nullptr;
    QPushButton* previewCannyBtn_ = nullptr;

    QImage currentImage_;
};
