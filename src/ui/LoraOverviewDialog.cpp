#include "LoraOverviewDialog.h"
#include "backend/AppConfig.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QFileDialog>
#include <QDir>
#include <QFileInfo>
#include <QColor>
#include <QFont>
#include <map>
#include <algorithm>

namespace {
enum {
    ItemTypeRole = Qt::UserRole,
    LoraIndexRole = Qt::UserRole + 1
};

enum ItemType {
    TypeCategory = 0,
    TypeCollection = 1,
    TypeLora = 2,
    TypeDetail = 3
};
} // namespace

LoraOverviewDialog::LoraOverviewDialog(QWidget* parent)
    : QDialog(parent) {
    setupUi();
    refreshData();
    resize(920, 620);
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
    expandAllBtn_ = new QPushButton("Expand All", this);
    collapseAllBtn_ = new QPushButton("Collapse All", this);

    topLayout->addWidget(new QLabel("Directory:"));
    topLayout->addWidget(dirLabel_, 1);
    topLayout->addWidget(changeDirBtn_);
    topLayout->addWidget(reloadBtn_);
    topLayout->addWidget(expandAllBtn_);
    topLayout->addWidget(collapseAllBtn_);
    mainLayout->addLayout(topLayout);

    // Search bar
    auto* searchLayout = new QHBoxLayout();
    searchEdit_ = new QLineEdit(this);
    searchEdit_->setPlaceholderText("Search by LoRA name, collection, category, filename, or trigger words...");
    searchEdit_->setClearButtonEnabled(true);
    searchLayout->addWidget(searchEdit_);
    mainLayout->addLayout(searchLayout);

    // Tree Widget (Hierarchical by loraType, collection, and LoRA item)
    tree_ = new QTreeWidget(this);
    tree_->setHeaderLabels({"LoRA / Collection / Category", "Weight (Scope)", "CFG", "Status", "Quick Action"});
    tree_->header()->setSectionResizeMode(0, QHeaderView::Stretch);
    tree_->header()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    tree_->header()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    tree_->header()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    tree_->header()->setSectionResizeMode(4, QHeaderView::ResizeToContents);
    tree_->setAnimated(true);
    tree_->setIndentation(22);
    tree_->setAlternatingRowColors(true);
    mainLayout->addWidget(tree_, 1);

    // Bottom layout
    auto* bottomLayout = new QHBoxLayout();
    statusLabel_ = new QLabel("Click '+ Add' or double-click to quickly add a LoRA to generation.", this);
    statusLabel_->setStyleSheet("color: #90caf9; font-style: italic;");
    closeBtn_ = new QPushButton("Close", this);

    bottomLayout->addWidget(statusLabel_, 1);
    bottomLayout->addWidget(closeBtn_);
    mainLayout->addLayout(bottomLayout);

    connect(searchEdit_, &QLineEdit::textChanged, this, &LoraOverviewDialog::onSearchChanged);
    connect(tree_, &QTreeWidget::itemDoubleClicked, this, &LoraOverviewDialog::onItemDoubleClicked);
    connect(closeBtn_, &QPushButton::clicked, this, &QDialog::accept);
    connect(changeDirBtn_, &QPushButton::clicked, this, &LoraOverviewDialog::onChangeDirClicked);
    connect(reloadBtn_, &QPushButton::clicked, this, &LoraOverviewDialog::onReloadClicked);
    connect(expandAllBtn_, &QPushButton::clicked, this, &LoraOverviewDialog::onExpandAllClicked);
    connect(collapseAllBtn_, &QPushButton::clicked, this, &LoraOverviewDialog::onCollapseAllClicked);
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

    buildTree();
}

void LoraOverviewDialog::buildTree() {
    tree_->clear();

    if (allItems_.empty()) {
        auto* emptyItem = new QTreeWidgetItem(tree_);
        emptyItem->setText(0, "No LoRA models found in configured directory.");
        emptyItem->setFirstColumnSpanned(true);
        return;
    }

    // Group items by loraType preserving order of appearance
    std::vector<QString> typeOrder;
    std::map<QString, std::vector<int>> typeToIndices;

    for (size_t i = 0; i < allItems_.size(); ++i) {
        QString t = allItems_[i].loraType.trimmed();
        if (t.isEmpty()) t = "Default";
        if (typeToIndices.find(t) == typeToIndices.end()) {
            typeOrder.push_back(t);
        }
        typeToIndices[t].push_back(static_cast<int>(i));
    }

    QDir dir(currentLoraDir_);

    for (const QString& typeName : typeOrder) {
        const auto& indices = typeToIndices[typeName];

        // Level 1: Category node (loraType)
        auto* typeNode = new QTreeWidgetItem(tree_);
        typeNode->setText(0, QString("【%1】 (%2)").arg(typeName).arg(indices.size()));
        typeNode->setData(0, ItemTypeRole, TypeCategory);
        typeNode->setFirstColumnSpanned(true);

        QFont typeFont = typeNode->font(0);
        typeFont.setBold(true);
        typeFont.setPointSize(typeFont.pointSize() + 1);
        typeNode->setFont(0, typeFont);
        typeNode->setBackground(0, QColor(38, 45, 55));

        // Group into collections and standalone LoRAs
        std::map<QString, std::vector<int>> collToIndices;
        std::vector<int> standaloneIndices;

        for (int idx : indices) {
            QString coll = allItems_[idx].collection.trimmed();
            if (!coll.isEmpty()) {
                collToIndices[coll].push_back(idx);
            } else {
                standaloneIndices.push_back(idx);
            }
        }

        // Helper to add a LoRA node under a parent
        auto addLoraNode = [&](QTreeWidgetItem* parent, int loraIdx) {
            const auto& lora = allItems_[loraIdx];
            auto* loraNode = new QTreeWidgetItem(parent);
            loraNode->setText(0, lora.name);
            loraNode->setData(0, ItemTypeRole, TypeLora);
            loraNode->setData(0, LoraIndexRole, loraIdx);

            QString weightText = QString::number(lora.weight, 'f', 2);
            if (!lora.weightScope.isEmpty()) {
                weightText += QString(" (%1)").arg(lora.weightScope);
            }
            loraNode->setText(1, weightText);
            loraNode->setText(2, lora.CfgScale);

            bool available = !currentLoraDir_.isEmpty() && dir.exists(lora.filename);
            loraNode->setText(3, available ? "Available" : "Missing");
            loraNode->setForeground(3, available ? QColor(76, 175, 80) : QColor(140, 140, 140));

            // Column 4: Quick Add button
            auto* addBtn = new QPushButton("+ Add");
            addBtn->setToolTip("Quick add LoRA and fill prompt with trigger words");
            addBtn->setStyleSheet("QPushButton { background-color: #2e7d32; color: white; padding: 2px 8px; font-weight: bold; border-radius: 3px; } QPushButton:hover { background-color: #388e3c; }");
            tree_->setItemWidget(loraNode, 4, addBtn);

            connect(addBtn, &QPushButton::clicked, [this, loraIdx]() {
                if (loraIdx >= 0 && loraIdx < static_cast<int>(allItems_.size())) {
                    const auto& item = allItems_[loraIdx];
                    QString fullPath = QDir(currentLoraDir_).filePath(item.filename);
                    emit quickAddRequested(item, fullPath);

                    QString msg = QString("Added: '%1' (Weight: %2)").arg(item.name).arg(item.weight);
                    if (!item.triggerWords.isEmpty()) {
                        msg += QString(" | Prompt filled: \"%1\"").arg(item.triggerWords[0]);
                    }
                    statusLabel_->setText(msg);
                }
            });

            // Expandable detail children: default to hide other info
            auto* fileNode = new QTreeWidgetItem(loraNode);
            fileNode->setText(0, QString("📄 File: %1").arg(lora.filename));
            fileNode->setData(0, ItemTypeRole, TypeDetail);
            fileNode->setFirstColumnSpanned(true);

            if (!lora.weightScope.isEmpty()) {
                auto* wNode = new QTreeWidgetItem(loraNode);
                wNode->setText(0, QString("⚖️ Weight Scope: %1  (Default min: %2)").arg(lora.weightScope).arg(lora.weight));
                wNode->setData(0, ItemTypeRole, TypeDetail);
                wNode->setFirstColumnSpanned(true);
            }

            if (!lora.CfgScale.isEmpty()) {
                auto* cfgNode = new QTreeWidgetItem(loraNode);
                cfgNode->setText(0, QString("🎛️ CFG Scale: %1").arg(lora.CfgScale));
                cfgNode->setData(0, ItemTypeRole, TypeDetail);
                cfgNode->setFirstColumnSpanned(true);
            }

            if (!lora.triggerWords.isEmpty()) {
                auto* twNode = new QTreeWidgetItem(loraNode);
                twNode->setText(0, QString("💬 Trigger Words (Line 1): %1").arg(lora.triggerWords[0]));
                twNode->setForeground(0, QColor(100, 181, 246));
                twNode->setData(0, ItemTypeRole, TypeDetail);
                twNode->setFirstColumnSpanned(true);

                for (int k = 1; k < lora.triggerWords.size(); ++k) {
                    auto* extraTw = new QTreeWidgetItem(loraNode);
                    extraTw->setText(0, QString("    Line %1: %2").arg(k + 1).arg(lora.triggerWords[k]));
                    extraTw->setForeground(0, QColor(144, 202, 249));
                    extraTw->setData(0, ItemTypeRole, TypeDetail);
                    extraTw->setFirstColumnSpanned(true);
                }
            }

            loraNode->setExpanded(false); // Default to hide other info!
        };

        // Add Collections (sorted by collection name)
        std::vector<QString> collNames;
        for (const auto& pair : collToIndices) {
            collNames.push_back(pair.first);
        }
        std::sort(collNames.begin(), collNames.end(), [](const QString& a, const QString& b) {
            return a.compare(b, Qt::CaseInsensitive) < 0;
        });

        for (const QString& collName : collNames) {
            auto collIndices = collToIndices[collName];
            auto* collNode = new QTreeWidgetItem(typeNode);
            collNode->setText(0, QString("📁 %1 (%2)").arg(collName).arg(collIndices.size()));
            collNode->setData(0, ItemTypeRole, TypeCollection);
            collNode->setFirstColumnSpanned(true);

            QFont collFont = collNode->font(0);
            collFont.setBold(true);
            collNode->setFont(0, collFont);
            collNode->setForeground(0, QColor(220, 180, 100));

            // Default hide collection items: click to show
            collNode->setExpanded(false);

            // Sort LoRAs in collection by name
            std::sort(collIndices.begin(), collIndices.end(), [this](int a, int b) {
                return allItems_[a].name.compare(allItems_[b].name, Qt::CaseInsensitive) < 0;
            });

            for (int loraIdx : collIndices) {
                addLoraNode(collNode, loraIdx);
            }
        }

        // Add standalone LoRAs (sorted by name)
        std::sort(standaloneIndices.begin(), standaloneIndices.end(), [this](int a, int b) {
            return allItems_[a].name.compare(allItems_[b].name, Qt::CaseInsensitive) < 0;
        });

        for (int loraIdx : standaloneIndices) {
            addLoraNode(typeNode, loraIdx);
        }

        // Types are expanded by default
        typeNode->setExpanded(true);
    }
}

void LoraOverviewDialog::onSearchChanged(const QString& query) {
    filterTree(query.trimmed());
}

void LoraOverviewDialog::filterTree(const QString& query) {
    if (query.isEmpty()) {
        // Reset to default expansion
        for (int i = 0; i < tree_->topLevelItemCount(); ++i) {
            QTreeWidgetItem* typeNode = tree_->topLevelItem(i);
            typeNode->setHidden(false);
            typeNode->setExpanded(true);

            for (int j = 0; j < typeNode->childCount(); ++j) {
                QTreeWidgetItem* child = typeNode->child(j);
                child->setHidden(false);
                int type = child->data(0, ItemTypeRole).toInt();
                if (type == TypeCollection) {
                    child->setExpanded(false); // default hide collections
                    for (int k = 0; k < child->childCount(); ++k) {
                        child->child(k)->setHidden(false);
                        child->child(k)->setExpanded(false);
                    }
                } else if (type == TypeLora) {
                    child->setExpanded(false); // default hide details
                }
            }
        }
        return;
    }

    // Match query against LoRAs and collections
    auto matchItem = [this, &query](int idx) {
        if (idx < 0 || idx >= static_cast<int>(allItems_.size())) return false;
        const auto& lora = allItems_[idx];
        if (lora.name.contains(query, Qt::CaseInsensitive) ||
            lora.collection.contains(query, Qt::CaseInsensitive) ||
            lora.loraType.contains(query, Qt::CaseInsensitive) ||
            lora.filename.contains(query, Qt::CaseInsensitive)) {
            return true;
        }
        for (const QString& tw : lora.triggerWords) {
            if (tw.contains(query, Qt::CaseInsensitive)) {
                return true;
            }
        }
        return false;
    };

    for (int i = 0; i < tree_->topLevelItemCount(); ++i) {
        QTreeWidgetItem* typeNode = tree_->topLevelItem(i);
        bool typeMatches = typeNode->text(0).contains(query, Qt::CaseInsensitive);
        bool anyChildVisible = false;

        for (int j = 0; j < typeNode->childCount(); ++j) {
            QTreeWidgetItem* child = typeNode->child(j);
            int itemType = child->data(0, ItemTypeRole).toInt();

            if (itemType == TypeCollection) {
                bool collNameMatches = child->text(0).contains(query, Qt::CaseInsensitive);
                bool anyLoraInCollMatches = false;

                for (int k = 0; k < child->childCount(); ++k) {
                    QTreeWidgetItem* loraNode = child->child(k);
                    int idx = loraNode->data(0, LoraIndexRole).toInt();
                    bool matched = collNameMatches || matchItem(idx);
                    loraNode->setHidden(!matched);
                    if (matched) {
                        anyLoraInCollMatches = true;
                    }
                }

                bool showColl = collNameMatches || anyLoraInCollMatches || typeMatches;
                child->setHidden(!showColl);
                if (showColl) {
                    child->setExpanded(true); // expand collection if matching
                    anyChildVisible = true;
                }
            } else if (itemType == TypeLora) {
                int idx = child->data(0, LoraIndexRole).toInt();
                bool matched = typeMatches || matchItem(idx);
                child->setHidden(!matched);
                if (matched) {
                    anyChildVisible = true;
                }
            }
        }

        typeNode->setHidden(!anyChildVisible && !typeMatches);
        if (anyChildVisible || typeMatches) {
            typeNode->setExpanded(true);
        }
    }
}

void LoraOverviewDialog::onItemDoubleClicked(QTreeWidgetItem* item, int) {
    if (!item) return;
    int itemType = item->data(0, ItemTypeRole).toInt();
    if (itemType == TypeLora) {
        int idx = item->data(0, LoraIndexRole).toInt();
        if (idx >= 0 && idx < static_cast<int>(allItems_.size())) {
            const auto& lora = allItems_[idx];
            QString fullPath = QDir(currentLoraDir_).filePath(lora.filename);
            emit quickAddRequested(lora, fullPath);

            QString msg = QString("Added: '%1' (Weight: %2)").arg(lora.name).arg(lora.weight);
            if (!lora.triggerWords.isEmpty()) {
                msg += QString(" | Prompt filled: \"%1\"").arg(lora.triggerWords[0]);
            }
            statusLabel_->setText(msg);
        }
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

void LoraOverviewDialog::onExpandAllClicked() {
    tree_->expandAll();
}

void LoraOverviewDialog::onCollapseAllClicked() {
    tree_->collapseAll();
    // Keep categories visible at top level
    for (int i = 0; i < tree_->topLevelItemCount(); ++i) {
        tree_->topLevelItem(i)->setExpanded(true);
    }
}
