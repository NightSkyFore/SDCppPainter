#include "LoraWidget.h"
#include "LoraOverviewDialog.h"
#include "backend/AppConfig.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QFileDialog>
#include <QLineEdit>
#include <QDoubleSpinBox>
#include <QCheckBox>
#include <QDir>
#include <QFileInfo>

LoraWidget::LoraWidget(QWidget* parent)
    : QWidget(parent) {
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(6);

    table_ = new QTableWidget(0, 4, this);
    table_->setHorizontalHeaderLabels({"Use", "LoRA Path", "Weight", "Browse"});
    table_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    table_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    table_->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    table_->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    table_->verticalHeader()->setVisible(false);
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_->setMinimumHeight(120);

    mainLayout->addWidget(table_);

    auto* btnLayout = new QHBoxLayout();
    addBtn_ = new QPushButton("+ Add LoRA", this);
    removeBtn_ = new QPushButton("- Remove Selected", this);
    overviewBtn_ = new QPushButton("Overview", this);
    overviewBtn_->setEnabled(false);
    btnLayout->addWidget(addBtn_);
    btnLayout->addWidget(removeBtn_);
    btnLayout->addWidget(overviewBtn_);
    btnLayout->addStretch();
    mainLayout->addLayout(btnLayout);

    connect(addBtn_, &QPushButton::clicked, this, &LoraWidget::onAddClicked);
    connect(removeBtn_, &QPushButton::clicked, this, &LoraWidget::onRemoveClicked);
    connect(overviewBtn_, &QPushButton::clicked, this, &LoraWidget::onOverviewClicked);

    updateOverviewButtonState();
}

void LoraWidget::addLoraRow(const QString& path, float weight) {
    int row = table_->rowCount();
    table_->insertRow(row);

    auto* enableCb = new QCheckBox();
    enableCb->setChecked(true);
    auto* cbWidget = new QWidget();
    auto* cbLayout = new QHBoxLayout(cbWidget);
    cbLayout->addWidget(enableCb);
    cbLayout->setAlignment(Qt::AlignCenter);
    cbLayout->setContentsMargins(0, 0, 0, 0);
    table_->setCellWidget(row, 0, cbWidget);

    auto* pathEdit = new QLineEdit(path);
    pathEdit->setPlaceholderText("Path to .safetensors or .gguf");
    table_->setCellWidget(row, 1, pathEdit);

    auto* weightSpin = new QDoubleSpinBox();
    weightSpin->setRange(-2.0, 2.0);
    weightSpin->setSingleStep(0.05);
    weightSpin->setValue(weight);
    table_->setCellWidget(row, 2, weightSpin);

    auto* browseBtn = new QPushButton("Browse");
    table_->setCellWidget(row, 3, browseBtn);

    connect(browseBtn, &QPushButton::clicked, [this, row]() {
        onBrowseClicked(row);
    });
}

void LoraWidget::onAddClicked() {
    addLoraRow();
}

void LoraWidget::onRemoveClicked() {
    int row = table_->currentRow();
    if (row >= 0 && row < table_->rowCount()) {
        table_->removeRow(row);
    }
}

void LoraWidget::onBrowseClicked(int row) {
    QString startDir = AppConfig::getLoraPath();
    if (startDir.isEmpty()) {
        startDir = QDir::homePath();
    }

    QString file = QFileDialog::getOpenFileName(this, "Select LoRA Model", startDir,
        "Model Files (*.safetensors *.gguf *.ckpt *.bin);;All Files (*)");
    if (!file.isEmpty()) {
        auto* edit = qobject_cast<QLineEdit*>(table_->cellWidget(row, 1));
        if (edit) {
            edit->setText(file);
        }

        // When user first browses and selects a lora file, add path to config.json named 'lora_path'
        if (AppConfig::getLoraPath().isEmpty()) {
            QFileInfo fi(file);
            AppConfig::setLoraPath(fi.absolutePath());
        }
        updateOverviewButtonState();
    }
}

void LoraWidget::onOverviewClicked() {
    LoraOverviewDialog dlg(this);
    connect(&dlg, &LoraOverviewDialog::quickAddRequested, this, [this](const LoraItem& item, const QString& fullPath) {
        addLoraRow(fullPath, item.weight);
        if (!item.triggerWords.isEmpty()) {
            QString firstLine = item.triggerWords[0].trimmed();
            if (!firstLine.isEmpty()) {
                emit triggerWordsRequested(firstLine);
            }
        }
    });
    dlg.exec();
    updateOverviewButtonState();
}

void LoraWidget::updateOverviewButtonState() {
    QString loraPath = AppConfig::getLoraPath();
    bool valid = !loraPath.trimmed().isEmpty() && QDir(loraPath).exists();
    overviewBtn_->setEnabled(valid);
    if (valid) {
        overviewBtn_->setToolTip("Open LoRA Overview and quick select");
    } else {
        overviewBtn_->setToolTip("Overview disabled: please browse and select a LoRA file to configure lora_path first");
    }
}

void LoraWidget::showEvent(QShowEvent* event) {
    QWidget::showEvent(event);
    updateOverviewButtonState();
}

std::vector<SDLoraConfig> LoraWidget::getLoras() const {
    std::vector<SDLoraConfig> list;
    for (int r = 0; r < table_->rowCount(); ++r) {
        auto* cbWidget = table_->cellWidget(r, 0);
        auto* enableCb = cbWidget ? cbWidget->findChild<QCheckBox*>() : nullptr;
        if (enableCb && !enableCb->isChecked()) continue;

        auto* pathEdit = qobject_cast<QLineEdit*>(table_->cellWidget(r, 1));
        auto* weightSpin = qobject_cast<QDoubleSpinBox*>(table_->cellWidget(r, 2));

        if (pathEdit && weightSpin) {
            QString p = pathEdit->text().trimmed();
            if (!p.isEmpty()) {
                list.push_back({p, static_cast<float>(weightSpin->value())});
            }
        }
    }
    return list;
}

void LoraWidget::clearLoras() {
    table_->setRowCount(0);
}
