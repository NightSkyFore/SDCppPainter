#pragma once

#include "backend/LoraLoader.h"
#include <QDialog>
#include <QTableWidget>
#include <QLineEdit>
#include <QComboBox>
#include <QLabel>
#include <QPushButton>
#include <vector>

class LoraOverviewDialog : public QDialog {
    Q_OBJECT

public:
    explicit LoraOverviewDialog(QWidget* parent = nullptr);

    void refreshData();

signals:
    void loraSelected(const LoraItem& item, const QString& fullPath);
    void triggerWordsSelected(const QStringList& words);

private slots:
    void onSearchChanged(const QString& text);
    void onCategoryChanged(int index);
    void onRowDoubleClicked(int row, int column);
    void onAddSelectedClicked(bool includeTriggerWords = false);
    void onChangeDirClicked();
    void onReloadClicked();

private:
    void setupUi();
    void populateTable();
    bool itemMatchesFilter(const LoraItem& item, const QString& search, const QString& category) const;

    QLineEdit* searchEdit_ = nullptr;
    QComboBox* categoryCombo_ = nullptr;
    QLabel* dirLabel_ = nullptr;
    QPushButton* changeDirBtn_ = nullptr;
    QPushButton* reloadBtn_ = nullptr;

    QTableWidget* table_ = nullptr;
    QPushButton* addSelectedBtn_ = nullptr;
    QPushButton* addWithTriggersBtn_ = nullptr;
    QPushButton* closeBtn_ = nullptr;

    std::vector<LoraItem> allItems_;
    std::vector<int> filteredIndices_;
    QString currentLoraDir_;
};
