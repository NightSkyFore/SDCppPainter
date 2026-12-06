#pragma once

#include "backend/SDWorkerThread.h"
#include "Txt2ImgView.h"
#include "Img2ImgView.h"
#include "InfoTab.h"
#include "ExtraTab.h"
#include <QMainWindow>
#include <QTabWidget>
#include <QStackedWidget>
#include <QLineEdit>
#include <QPushButton>
#include <QComboBox>
#include <QSpinBox>
#include <QLabel>

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

private slots:
    void onBrowseModel();
    void onBrowseVae();
    void onLoadModelClicked();
    void onSettingsClicked();
    void onModelLoaded(bool success, const QString& error, const QString& versionName);

    // Cross-tab workflows
    void handleSendToImg2Img(const QImage& img, const QString& rawInfo);
    void handleSendToExtras(const QImage& img);
    void handleInfoSendToTxt2Img(const ParsedPNGInfo& info);
    void handleInfoSendToImg2Img(const QImage& img, const ParsedPNGInfo& info);

private:
    void setupUi();
    void setupConnections();
    void initConfigAndModelSelector();
    void updateModelSelector(const QString& checkpointDir, const QString& selectModel = QString());
    QString getSelectedModelPath() const;

    // Top Header
    QStackedWidget* modelSelectorStack_ = nullptr;
    QLineEdit* modelPathEdit_ = nullptr;
    QComboBox* modelCombo_ = nullptr;
    QPushButton* browseModelBtn_ = nullptr;
    QLineEdit* vaePathEdit_ = nullptr;
    QPushButton* browseVaeBtn_ = nullptr;
    QComboBox* backendCombo_ = nullptr;
    QSpinBox* threadsSpin_ = nullptr;
    QPushButton* loadModelBtn_ = nullptr;
    QLabel* modelStatusLabel_ = nullptr;
    QPushButton* settingsBtn_ = nullptr;

    // Tabs
    QTabWidget* mainTabWidget_ = nullptr;
    QTabWidget* paintSubTabWidget_ = nullptr;
    Txt2ImgView* txt2ImgView_ = nullptr;
    Img2ImgView* img2ImgView_ = nullptr;
    InfoTab* infoTab_ = nullptr;
    ExtraTab* extraTab_ = nullptr;

    // Background worker thread
    SDWorkerThread workerThread_;
};
