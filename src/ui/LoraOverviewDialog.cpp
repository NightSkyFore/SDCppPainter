#include "LoraOverviewDialog.h"
#include "backend/AppConfig.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QFileDialog>
#include <QDir>
#include <QFileInfo>
#include <QMessageBox>
#include <QColor>

LoraOverviewDialog::LoraOverviewDialog(QWidget* parent)
    : QDialog(parent) {
    setupUi();
    refreshData();
    resize(950, 600);
}

void LoraOverviewDialog::setupUi() {
    setWindowTitle("LoRA Overview & Quick Select");

    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(10, 10, 10, 10);
    mainLayout->setSpacing(8);

    // Top Header: Directory and controls
    auto* topLayout = new QHBoxLayout();
    dirLabel_ = new QLabel(this);
    dirLabel_->setStyleSheet("color: #aaa; font-style: italic;");
    changeDirBtn_ = new QPushButton("LoRA Dir...", this);
    reloadBtn_ = new QPushButton("↻ Reload", this);

    topLayout->addWidget(new QLabel("Directory:"));
    topLayout->addWidget(dirLabel_, 1);
    topLayout->addWidget(changeDirBtn_);
    topLayout->addWidget(reloadBtn_);
    mainLayout->addLayout(topLayout);

    // Search and filter bar
    auto* filterLayout = new QHBoxLayout();
    searchEdit_ = new QLineEdit(this);
    searchEdit_->setPlaceholderText("Filter by name, collection, type, filename, trigger words...");
    searchEdit_->setClearButtonEnabled(true);

    categoryCombo_ = new QComboBox(this);
    categoryCombo_->addItem("All Categories");

    filterLayout->addWidget(searchEdit_, 2);
    filterLayout->addWidget(new QLabel("Category:"));
    filterLayout->addWidget(categoryCombo_, 1);
    mainLayout->addLayout(filterLayout);

    // LoRA Table
    table_ = new QTableWidget(this);
    table_->setColumnCount(9);
    table_->setHorizontalHeaderLabels({
        "Type", "Collection", "Name", "Filename", "Weight (Scope)",
        "CFG", "Status", "Trigger Words", "Action"
    });
    table_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    table_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    table_->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    table_->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    table_->horizontalHeader()->setSectionResizeMode(4, QHeaderView::ResizeToContents);
    table_->horizontalHeader()->setSectionResizeMode(5, QHeaderView::ResizeToContents);
    table_->horizontalHeader()->setSectionResizeMode(6, QHeaderView::ResizeToContents);
    table_->horizontalHeader()->setSectionResizeMode(7, QHeaderView::Stretch);
    table_->horizontalHeader()->setSectionResizeMode(8, QHeaderView::ResizeToContents);
    table_->verticalHeader()->setVisible(false);
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table_->setAlternatingRowColors(true);

    mainLayout->addWidget(table_, 1);

    // Bottom Action buttons
    auto* bottomLayout = new QHBoxLayout();
    addSelectedBtn_ = new QPushButton("+ Add Selected LoRA", this);
    addSelectedBtn_->setStyleSheet("font-weight: bold; padding: 6px 14px;");
    addWithTriggersBtn_ = new QPushButton("+ Add with Trigger Words", this);
    addWithTriggersBtn_->setStyleSheet("padding: 6px 14px;");
    closeBtn_ = new QPushButton("Close", this);

    bottomLayout->addWidget(addSelectedBtn_);
    bottomLayout->addWidget(addWithTriggersBtn_);
    bottomLayout->addStretch();
    bottomLayout->addWidget(closeBtn_);
    mainLayout->addLayout(bottomLayout);

    connect(searchEdit_, &QLineEdit::textChanged, this, &LoraOverviewDialog::onSearchChanged);
    connect(categoryCombo_, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &LoraOverviewDialog::onCategoryChanged);
    connect(table_, &QTableWidget::cellDoubleClicked, this, &LoraOverviewDialog::onRowDoubleClicked);
    connect(addSelectedBtn_, &QPushButton::clicked, this, [this]() { onAddSelectedClicked(false); });
    connect(addWithTriggersBtn_, &QPushButton::clicked, this, [this]() { onAddSelectedClicked(true); });
    connect(closeBtn_, &QPushButton::clicked, this, &QDialog::accept);
    connect(changeDirBtn_, &QPushButton::clicked, this, &LoraOverviewDialog::onChangeDirClicked);
    connect(reloadBtn_, &QPushButton::clicked, this, &LoraOverviewDialog::onReloadClicked);
}

void LoraOverviewDialog::refreshData() {
    currentLoraDir_ = AppConfig::getLoraPath();
    if (currentLoraDir_.isEmpty()) {
        dirLabel_->setText("Not set. Click 'LoRA Dir...' to select directory.");
        allItems_.clear();
    } else {
        dirLabel_->setText(currentLoraDir_);
        allItems_ = LoraLoader::loadFromPath(currentLoraDir_);
    }

    // Populate category combo box
    QString currentCat = categoryCombo_->currentText();
    categoryCombo_->blockSignals(true);
    categoryCombo_->clear();
    categoryCombo_->addItem("All Categories");

    QStringList categories;
    for (const auto& item : allItems_) {
        if (!item.loraType.isEmpty() && !categories.contains(item.loraType)) {
            categories.append(item.loraType);
        }
    }
    categories.sort(Qt::CaseInsensitive);
    categoryCombo_->addItems(categories);

    int idx = categoryCombo_->findText(currentCat);
    if (idx >= 0) categoryCombo_->setCurrentIndex(idx);
    categoryCombo_->blockSignals(false);

    populateTable();
}

bool LoraOverviewDialog::itemMatchesFilter(const LoraItem& item, const QString& search, const QString& category) const {
    if (category != "All Categories" && !category.isEmpty()) {
        if (item.loraType.compare(category, Qt::CaseInsensitive) != 0) {
            return false;
        }
    }

    if (search.isEmpty()) {
        return true;
    }

    if (item.name.contains(search, Qt::CaseInsensitive) ||
        item.collection.contains(search, Qt::CaseInsensitive) ||
        item.filename.contains(search, Qt::CaseInsensitive) ||
        item.loraType.contains(search, Qt::CaseInsensitive)) {
        return true;
    }

    for (const QString& tw : item.triggerWords) {
        if (tw.contains(search, Qt::CaseInsensitive)) {
            return true;
        }
    }

    return false;
}

void LoraOverviewDialog::populateTable() {
    table_->setRowCount(0);
    filteredIndices_.clear();

    QString search = searchEdit_->text().trimmed();
    QString category = categoryCombo_->currentText();

    QDir dir(currentLoraDir_);

    for (size_t i = 0; i < allItems_.size(); ++i) {
        const auto& item = allItems_[i];
        if (!itemMatchesFilter(item, search, category)) {
            continue;
        }

        filteredIndices_.push_back(static_cast<int>(i));
        int row = table_->rowCount();
        table_->insertRow(row);

        // Columns: Type, Collection, Name, Filename, Weight (Scope), CFG, Status, Trigger Words, Action
        table_->setItem(row, 0, new QTableWidgetItem(item.loraType));
        table_->setItem(row, 1, new QTableWidgetItem(item.collection));
        table_->setItem(row, 2, new QTableWidgetItem(item.name));
        table_->setItem(row, 3, new QTableWidgetItem(item.filename));

        QString weightText = QString::number(item.weight, 'f', 2);
        if (!item.weightScope.isEmpty()) {
            weightText += QString(" (%1)").arg(item.weightScope);
        }
        table_->setItem(row, 4, new QTableWidgetItem(weightText));
        table_->setItem(row, 5, new QTableWidgetItem(item.CfgScale));

        // File Status
        bool exists = !currentLoraDir_.isEmpty() && dir.exists(item.filename);
        auto* statusItem = new QTableWidgetItem(exists ? "Available" : "Missing");
        statusItem->setForeground(exists ? QColor(76, 175, 80) : QColor(160, 160, 160));
        table_->setItem(row, 6, statusItem);

        // Trigger words preview
        QString twText = item.triggerWords.join(", ");
        auto* twItem = new QTableWidgetItem(twText);
        twItem->setToolTip(twText);
        table_->setItem(row, 7, twItem);

        // Action button
        auto* addBtn = new QPushButton("+ Add", table_);
        addBtn->setStyleSheet("padding: 2px 8px;");
        table_->setCellWidget(row, 8, addBtn);

        connect(addBtn, &QPushButton::clicked, [this, i]() {
            const auto& lora = allItems_[i];
            QString fullPath = QDir(currentLoraDir_).filePath(lora.filename);
            emit loraSelected(lora, fullPath);
        });
    }
}

void LoraOverviewDialog::onSearchChanged(const QString&) {
    populateTable();
}

void LoraOverviewDialog::onCategoryChanged(int) {
    populateTable();
}

void LoraOverviewDialog::onRowDoubleClicked(int row, int) {
    if (row >= 0 && row < static_cast<int>(filteredIndices_.size())) {
        int itemIdx = filteredIndices_[row];
        const auto& lora = allItems_[itemIdx];
        QString fullPath = QDir(currentLoraDir_).filePath(lora.filename);
        emit loraSelected(lora, fullPath);
    }
}

void LoraOverviewDialog::onAddSelectedClicked(bool includeTriggerWords) {
    int row = table_->currentRow();
    if (row >= 0 && row < static_cast<int>(filteredIndices_.size())) {
        int itemIdx = filteredIndices_[row];
        const auto& lora = allItems_[itemIdx];
        QString fullPath = QDir(currentLoraDir_).filePath(lora.filename);
        emit loraSelected(lora, fullPath);
        if (includeTriggerWords && !lora.triggerWords.isEmpty()) {
            emit triggerWordsSelected(lora.triggerWords);
        }
    } else {
        QMessageBox::information(this, "Select LoRA", "Please select a LoRA row first.");
    }
}

void LoraOverviewDialog::onChangeDirClicked() {
    QString start = currentLoraDir_.isEmpty() ? QDir::homePath() : currentLoraDir_;
    QString dir = QFileDialog::getExistingDirectory(this, "Select LoRA Directory", start);
    if (!dir.isEmpty()) {
        AppConfig::setLoraPath(dir);
        refreshData();
    }
}

void LoraOverviewDialog::onReloadClicked() {
    refreshData();
}
