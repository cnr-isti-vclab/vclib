// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include <vclib/qt/gui/settings_dialog.h>

#include "ui_settings_dialog.h"

#include <vclib/render/settings/render_settings_io.h>

#include <nlohmann/json.hpp>

#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>

namespace vcl::qt {

SettingsDialog::SettingsDialog(
    const SettingsDialogData& data,
    QWidget* parent) : QDialog(parent), mUI(new Ui::SettingsDialog), mData(data)
{
    mUI->setupUi(this);

    mUI->categoryList->clear();
    while (mUI->stackedWidget->count() > 0) {
        QWidget* widget = mUI->stackedWidget->widget(0);
        mUI->stackedWidget->removeWidget(widget);
        widget->deleteLater();
    }

    std::map<QString, QTabWidget*> categoryTabs;

    for (const auto& tab : mData.tabs()) {
        QString cat = tab->category();
        if (categoryTabs.find(cat) == categoryTabs.end()) {
            mUI->categoryList->addItem(cat);
            QTabWidget* tabWidget = new QTabWidget();
            mUI->stackedWidget->addWidget(tabWidget);
            categoryTabs[cat] = tabWidget;
        }

        QWidget*     page   = new QWidget();
        QVBoxLayout* layout = new QVBoxLayout(page);

        QWidget* tabWidgetInstance = tab->createWidget(page);

        if (tabWidgetInstance->sizePolicy().verticalPolicy() ==
                QSizePolicy::Expanding ||
            tabWidgetInstance->sizePolicy().verticalPolicy() ==
                QSizePolicy::MinimumExpanding) {
            layout->addWidget(tabWidgetInstance, 1);
        }
        else {
            layout->addWidget(tabWidgetInstance, 0);
            layout->addStretch();
        }

        categoryTabs[cat]->addTab(page, tab->name());
    }

    if (mUI->categoryList->count() > 0) {
        mUI->categoryList->setCurrentRow(0);
        mUI->stackedWidget->setCurrentIndex(0);
    }

    // Sync QListWidget selection to QStackedWidget page
    connect(
        mUI->categoryList,
        &QListWidget::currentRowChanged,
        mUI->stackedWidget,
        &QStackedWidget::setCurrentIndex);

    // Apply and OK buttons
    QPushButton* applyBtn = mUI->buttonBox->button(QDialogButtonBox::Apply);
    connect(
        applyBtn, &QPushButton::clicked, this, &SettingsDialog::onApplyClicked);
    connect(this, &QDialog::accepted, this, &SettingsDialog::onApplyClicked);

    // Reset All Defaults button
    connect(mUI->resetAllDefaultsButton, &QPushButton::clicked, this, [this]() {
        const QList<QPushButton*> buttons =
            this->findChildren<QPushButton*>("resetDefaultButton");
        for (QPushButton* btn : buttons) {
            btn->click();
        }
    });
}

SettingsDialog::~SettingsDialog()
{
    delete mUI;
}

void SettingsDialog::onApplyClicked()
{
    emit applied();

    if (mUI->saveAsDefaultCheckBox->isChecked()) {
        // Read existing file to preserve other settings like DialogDirectories
        nlohmann::json j = vcl::loadRenderSettingsJson(mSettingsFilePath);

        for (const auto& tab : mData.tabs()) {
            if (tab->category() == "Editors") {
                tab->saveSettings(j["Editors"]);
            }
            else if (tab->category() == "Viewer") {
                tab->saveSettings(j["Viewer"]);
            }
            else {
                tab->saveSettings(j);
            }
        }

        if (!vcl::saveRenderSettingsJson(j, mSettingsFilePath)) {
            QMessageBox::warning(
                this,
                "Save Failed",
                "Failed to save default settings to file.");
        }
    }
}

} // namespace vcl::qt
