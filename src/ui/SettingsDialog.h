#pragma once

#include <QDialog>
#include <QLineEdit>
#include <QPushButton>
#include <QTableWidget>

/**
 * Modal dialog for inspecting and editing entries stored in config.json.
 */
class SettingsDialog : public QDialog {
    Q_OBJECT

public:
    explicit SettingsDialog(QWidget* parent = nullptr);

private slots:
    void onBrowseCheckpointDir();
    void onBrowseLoraDir();
    void onBrowseAdetailerDir();
    void onBrowseUpscalerDir();
    void onAddEntryClicked();
    void onRemoveEntryClicked();
    void onReloadClicked();
    void onSaveClicked();

private:
    void setupUi();
    void loadFromConfig();
    void browseDirectory(QLineEdit* targetEdit, const QString& title);

    QLineEdit* configFilePathEdit_ = nullptr;
    QLineEdit* checkpointPathEdit_ = nullptr;
    QPushButton* browseCheckpointBtn_ = nullptr;
    QLineEdit* loraPathEdit_ = nullptr;
    QPushButton* browseLoraBtn_ = nullptr;
    QLineEdit* adetailerPathEdit_ = nullptr;
    QPushButton* browseAdetailerBtn_ = nullptr;
    QLineEdit* upscalerPathEdit_ = nullptr;
    QPushButton* browseUpscalerBtn_ = nullptr;

    QTableWidget* extraTable_ = nullptr;
    QPushButton* addEntryBtn_ = nullptr;
    QPushButton* removeEntryBtn_ = nullptr;

    QPushButton* reloadBtn_ = nullptr;
    QPushButton* saveBtn_ = nullptr;
    QPushButton* cancelBtn_ = nullptr;
};
