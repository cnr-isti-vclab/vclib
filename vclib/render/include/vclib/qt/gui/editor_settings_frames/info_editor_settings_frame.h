// VCLib - Visual Computing Library
// Copyright (C) 2021-2027 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_QT_GUI_EDITOR_SETTINGS_FRAMES_INFO_EDITOR_SETTINGS_FRAME_H
#define VCL_QT_GUI_EDITOR_SETTINGS_FRAMES_INFO_EDITOR_SETTINGS_FRAME_H

#include <vclib/render/settings/info_editor_settings.h>

#include <QColor>
#include <QFrame>

namespace vcl::qt {

namespace Ui {
class InfoEditorSettingsFrame;
} // namespace Ui

class InfoEditorSettingsFrame : public QFrame
{
    Q_OBJECT

    Ui::InfoEditorSettingsFrame* mUI;
    InfoEditorSettings&          mSettings;

public:
    explicit InfoEditorSettingsFrame(
        InfoEditorSettings& sts,
        QWidget*            parent = nullptr);
    ~InfoEditorSettingsFrame();

    void updateGUI();

signals:
    void settingsUpdated();

private slots:
    void onLinesWidthSliderValueChanged(float value);

    void onColorChanged(const QColor& c);

    void onTextSizeChanged(int value);

    void onTextColorChanged(const QColor& c);

    void onResetDefaultClicked();
};

} // namespace vcl::qt

#endif // VCL_QT_GUI_EDITOR_SETTINGS_FRAMES_INFO_EDITOR_SETTINGS_FRAME_H
