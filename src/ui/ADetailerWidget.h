#pragma once

#include "backend/SDTypes.h"
#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QTabWidget>
#include <QWidget>
#include <vector>

/**
 * WebUI-style ADetailer plugin widget supporting up to two sequential YOLOv8
 * detection + cropped inpainting passes after image generation.
 */
class ADetailerWidget : public QWidget {
    Q_OBJECT

public:
    explicit ADetailerWidget(QWidget* parent = nullptr);

    SDADetailerConfig getConfig() const;
    void refreshDetectorModels();

private:
    struct SlotWidgets {
        QCheckBox* enableCb = nullptr;
        QComboBox* modelCombo = nullptr;
        QPushButton* browseBtn = nullptr;
        QPlainTextEdit* promptEdit = nullptr;
        QPlainTextEdit* negPromptEdit = nullptr;

        // Detection
        QDoubleSpinBox* confidenceSpin = nullptr;
        QDoubleSpinBox* nmsSpin = nullptr;
        QSpinBox* inputSizeSpin = nullptr;
        QDoubleSpinBox* maskMinRatioSpin = nullptr;
        QDoubleSpinBox* maskMaxRatioSpin = nullptr;
        QSpinBox* maskKLargestSpin = nullptr;
        QComboBox* maskFilterMethodCombo = nullptr;
        QComboBox* sortByCombo = nullptr;

        // Mask preprocessing
        QSpinBox* xOffsetSpin = nullptr;
        QSpinBox* yOffsetSpin = nullptr;
        QSpinBox* dilateErodeSpin = nullptr;
        QComboBox* maskModeCombo = nullptr;

        // Inpainting
        QSpinBox* maskBlurSpin = nullptr;
        QDoubleSpinBox* denoisingSpin = nullptr;
        QCheckBox* inpaintOnlyMaskedCb = nullptr;
        QSpinBox* inpaintPaddingSpin = nullptr;

        QCheckBox* useInpaintSizeCb = nullptr;
        QSpinBox* inpaintWidthSpin = nullptr;
        QSpinBox* inpaintHeightSpin = nullptr;

        QCheckBox* useStepsCb = nullptr;
        QSpinBox* stepsSpin = nullptr;

        QCheckBox* useCfgCb = nullptr;
        QDoubleSpinBox* cfgSpin = nullptr;

        QCheckBox* useSamplerCb = nullptr;
        QComboBox* samplerCombo = nullptr;
        QComboBox* schedulerCombo = nullptr;
    };

    QWidget* createSlotTab(int index, bool defaultSlotEnabled);
    QWidget* createCollapsibleSection(const QString& title, QWidget* content, bool initiallyOpen, QWidget* parent);
    void populateModelCombo(QComboBox* combo, const QString& selectPath = QString());
    QString selectedModelPath(const QComboBox* combo) const;
    void onBrowseModel(int slotIndex);

    QCheckBox* enableCb_ = nullptr;
    QTabWidget* tabWidget_ = nullptr;
    std::vector<SlotWidgets> slots_;
};
