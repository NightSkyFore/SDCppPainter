#pragma once

#include "backend/SDTypes.h"
#include <QWidget>
#include <QTableWidget>
#include <QPushButton>
#include <QStringList>
#include <vector>

class LoraWidget : public QWidget {
    Q_OBJECT

public:
    explicit LoraWidget(QWidget* parent = nullptr);

    std::vector<SDLoraConfig> getLoras() const;
    void clearLoras();
    void addLoraRow(const QString& path = QString(), float weight = 1.0f);
    void updateOverviewButtonState();

signals:
    void triggerWordsRequested(const QString& firstLine);

protected:
    void showEvent(QShowEvent* event) override;

private slots:
    void onAddClicked();
    void onRemoveClicked();
    void onBrowseClicked(int row);
    void onOverviewClicked();

private:
    QTableWidget* table_ = nullptr;
    QPushButton* addBtn_ = nullptr;
    QPushButton* removeBtn_ = nullptr;
    QPushButton* overviewBtn_ = nullptr;
};
