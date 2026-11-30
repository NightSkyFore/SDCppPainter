#pragma once

#include "backend/LoraLoader.h"
#include <QDialog>
#include <QTreeWidget>
#include <QLineEdit>
#include <QLabel>
#include <QPushButton>
#include <vector>

class LoraOverviewDialog : public QDialog {
    Q_OBJECT

public:
    explicit LoraOverviewDialog(QWidget* parent = nullptr);

    void refreshData();

signals:
    // Emitted when user quick-adds a LoRA (sets weight in LoraWidget and fills first line of triggerWords in prompts)
    void quickAddRequested(const LoraItem& item, const QString& fullPath);

private slots:
    void onSearchChanged(const QString& text);
    void onItemDoubleClicked(QTreeWidgetItem* item, int column);
    void onChangeDirClicked();
    void onReloadClicked();
    void onExpandAllClicked();
    void onCollapseAllClicked();

private:
    void setupUi();
    void buildTree();
    void filterTree(const QString& query);

    QLineEdit* searchEdit_ = nullptr;
    QLabel* dirLabel_ = nullptr;
    QPushButton* changeDirBtn_ = nullptr;
    QPushButton* reloadBtn_ = nullptr;
    QPushButton* expandAllBtn_ = nullptr;
    QPushButton* collapseAllBtn_ = nullptr;

    QTreeWidget* tree_ = nullptr;
    QLabel* statusLabel_ = nullptr;
    QPushButton* closeBtn_ = nullptr;

    std::vector<LoraItem> allItems_;
    QString currentLoraDir_;
};
