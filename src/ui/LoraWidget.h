#pragma once

#include "backend/SDTypes.h"
#include <QWidget>
#include <QTableWidget>
#include <QPushButton>
#include <vector>

class LoraWidget : public QWidget {
    Q_OBJECT

public:
    explicit LoraWidget(QWidget* parent = nullptr);

    std::vector<SDLoraConfig> getLoras() const;
    void clearLoras();
    void addLoraRow(const QString& path = QString(), float weight = 1.0f);

private slots:
    void onAddClicked();
    void onRemoveClicked();
    void onBrowseClicked(int row);

private:
    QTableWidget* table_ = nullptr;
    QPushButton* addBtn_ = nullptr;
    QPushButton* removeBtn_ = nullptr;
};
