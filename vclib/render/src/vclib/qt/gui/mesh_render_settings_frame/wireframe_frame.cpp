// VCLib - Visual Computing Library
// Copyright (C) 2021-2027 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include <vclib/qt/gui/mesh_render_settings_frame/wireframe_frame.h>

#include "ui_wireframe_frame.h"

#include <QColorDialog>
#include <QStandardItemModel>

namespace vcl::qt {

using enum MeshRenderInfo::Wireframe;

WireframeFrame::WireframeFrame(MeshRenderSettings& settings, QWidget* parent) :
        GenericMeshRenderSettingsFrame(settings, parent),
        mUI(new Ui::WireframeFrame)
{
    mUI->setupUi(this);

    connect(
        mUI->visibilityCheckBox,
        SIGNAL(checkStateChanged(Qt::CheckState)),
        this,
        SLOT(onVisibilityChanged(Qt::CheckState)));

    connect(
        mUI->shadingVertexRadioButton,
        SIGNAL(toggled(bool)),
        this,
        SLOT(onShadingVertexToggled(bool)));

    connect(
        mUI->shadingNoneRadioButton,
        SIGNAL(toggled(bool)),
        this,
        SLOT(onShadingNoneToggled(bool)));

    connect(
        mUI->colorComboBox,
        SIGNAL(currentIndexChanged(int)),
        this,
        SLOT(onColorComboBoxChanged(int)));

    connect(
        mUI->colorDialogPushButton,
        SIGNAL(colorChanged(const QColor&)),
        this,
        SLOT(onUserColorChanged(const QColor&)));

    connect(
        mUI->sizeSlider,
        SIGNAL(valueChanged(float)),
        this,
        SLOT(onSizeChanged(float)));
}

WireframeFrame::~WireframeFrame()
{
    delete mUI;
}

void WireframeFrame::updateFrameFromSettings()
{
    if (mMRS.canWireframe(VISIBLE)) {
        this->setEnabled(true);
        mUI->visibilityCheckBox->setEnabled(true);
        mUI->visibilityCheckBox->setChecked(mMRS.isWireframe(VISIBLE));
        mUI->shadingVertexRadioButton->setEnabled(
            mMRS.canWireframe(SHADING_VERT));
        mUI->shadingVertexRadioButton->setChecked(
            mMRS.isWireframe(SHADING_VERT));
        mUI->shadingNoneRadioButton->setChecked(mMRS.isWireframe(SHADING_NONE));

        updateColorComboBoxFromSettings();
        // the slider rounds and limits the width: showing it must not change it
        const bool b = mUI->sizeSlider->blockSignals(true);
        mUI->sizeSlider->setValue(mMRS.wireframeWidth());
        mUI->sizeSlider->blockSignals(b);
    }
    else {
        this->setEnabled(false);
        mUI->visibilityCheckBox->setChecked(false);
    }
}

QCheckBox* WireframeFrame::visibilityCheckBox()
{
    return mUI->visibilityCheckBox;
}

void WireframeFrame::updateColorComboBoxFromSettings()
{
    QStandardItemModel* model =
        qobject_cast<QStandardItemModel*>(mUI->colorComboBox->model());
    assert(model != nullptr);
    QStandardItem* item = model->item(W_VERTEX);
    if (mMRS.canWireframe(COLOR_VERTEX)) {
        item->setFlags(item->flags() | Qt::ItemIsEnabled);
    }
    else {
        item->setFlags(item->flags() & ~Qt::ItemIsEnabled);
    }

    item = model->item(W_MESH);
    if (mMRS.canWireframe(COLOR_MESH)) {
        item->setFlags(item->flags() | Qt::ItemIsEnabled);
    }
    else {
        item->setFlags(item->flags() & ~Qt::ItemIsEnabled);
    }
    if (mMRS.isWireframe(COLOR_VERTEX))
        mUI->colorComboBox->setCurrentIndex(W_VERTEX);
    if (mMRS.isWireframe(COLOR_MESH))
        mUI->colorComboBox->setCurrentIndex(W_MESH);
    if (mMRS.isWireframe(COLOR_USER))
        mUI->colorComboBox->setCurrentIndex(W_USER);

    mUI->userColorFrame->setEnabled(mMRS.isWireframe(COLOR_USER));
    vcl::Color vc = mMRS.wireframeUserColor();
    QColor     c(vc.red(), vc.green(), vc.blue(), vc.alpha());
    mUI->colorDialogPushButton->setBackgroundColor(c);
}

void WireframeFrame::onVisibilityChanged(Qt::CheckState arg1)
{
    mMRS.setWireframe(VISIBLE, arg1 == Qt::CheckState::Checked);
    emit settingsUpdated();
}

void WireframeFrame::onShadingVertexToggled(bool checked)
{
    if (checked) {
        mMRS.setWireframe(SHADING_VERT);
        emit settingsUpdated();
    }
}

void WireframeFrame::onShadingNoneToggled(bool checked)
{
    if (checked) {
        mMRS.setWireframe(SHADING_NONE);
        emit settingsUpdated();
    }
}

void WireframeFrame::onColorComboBoxChanged(int index)
{
    switch (index) {
    case W_VERTEX: mMRS.setWireframe(COLOR_VERTEX); break;
    case W_MESH: mMRS.setWireframe(COLOR_MESH); break;
    case W_USER: mMRS.setWireframe(COLOR_USER); break;
    }
    mUI->userColorFrame->setEnabled(index == W_USER);
    emit settingsUpdated();
}

void WireframeFrame::onUserColorChanged(const QColor& c)
{
    mMRS.setWireframeUserColor(c.redF(), c.greenF(), c.blueF(), c.alphaF());
    emit settingsUpdated();
}

void WireframeFrame::onSizeChanged(float value)
{
    mMRS.setWireframeWidth(value);
    emit settingsUpdated();
}

} // namespace vcl::qt
