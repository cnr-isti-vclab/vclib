// VCLib - Visual Computing Library
// Copyright (C) 2021-2027 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IMGUI_GUI_TOOLBAR_FRAMES_INFO_EDITOR_FRAME_H
#define VCL_IMGUI_GUI_TOOLBAR_FRAMES_INFO_EDITOR_FRAME_H

#include "../../icons_codicons.h"
#include "../../imgui_helpers.h"
#include "../editor_frame.h"

#include <vclib/render/editors/info_editor.h>

#include <vclib/space/core.h>

#include <imgui/imgui.h>

#include <memory>

namespace vcl::imgui {

template<typename ViewerType>
class InfoEditorFrameImgui : public EditorFrameImgui
{
    std::shared_ptr<vcl::InfoEditor<ViewerType>> mEditor;

public:
    explicit InfoEditorFrameImgui(
        std::shared_ptr<vcl::InfoEditor<ViewerType>> editor) : mEditor(editor)
    {
    }

    void draw() override
    {
        if (!mEditor)
            return;

        bool active = mEditor->isActive();
        if (ImGui::ToggleButton(ICON_CI_INFO "##Info", active)) {
            mEditor->setActive(!active);
        }
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort))
            ImGui::SetTooltip("Info Tool");

        ImGui::SameLine(0, 2);
        if (ImGui::Button(ICON_CI_CHEVRON_DOWN "##InfoSettings")) {
            ImGui::OpenPopup("##InfoSettingsPopup");
        }
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort))
            ImGui::SetTooltip("Info Tool Settings");

        if (ImGui::BeginPopup("##InfoSettingsPopup")) {
            drawInfoSettings();
            ImGui::EndPopup();
        }
    }

private:
    void drawInfoSettings()
    {
        vcl::InfoEditorSettings& sts = mEditor->settings();

        // Highlight width
        ImGui::RowLabel("Highlight Width:");
        ImGui::SetNextItemWidth(130);
        ImGui::SliderFloat(
            "##InfoThickness",
            [&] { return sts.thickness; },
            [&](float v) {
                sts.thickness = v;
                mEditor->refreshSettings();
            },
            1.0f,
            10.0f,
            "%.1f");

        // Highlight color
        ImGui::RowLabel("Highlight Color:");
        ImGui::ColorEdit4(
            "##InfoColor",
            [&] { return sts.color; },
            [&](vcl::Color c) {
                sts.color = c;
                mEditor->refreshSettings();
            },
            ImGuiColorEditFlags_NoInputs);
        // Text Size
        ImGui::RowLabel("Text Size:");
        ImGui::SetNextItemWidth(130);
        ImGui::SliderInt(
            "##InfoTextSize",
            [&] { return sts.textSize; },
            [&](int v) {
                sts.textSize = v;
                mEditor->refreshSettings();
            },
            5,
            100);

        // Text Color
        ImGui::RowLabel("Text Color:");
        ImGui::ColorEdit4(
            "##InfoTextColor",
            [&] { return sts.textColor; },
            [&](vcl::Color c) {
                sts.textColor = c;
                mEditor->refreshSettings();
            },
            ImGuiColorEditFlags_NoInputs);
    }
};

template<typename ViewerType>
struct EditorFrameTraits<vcl::InfoEditor, ViewerType>
{
    using ToolbarFrameType = InfoEditorFrameImgui<ViewerType>;
};

} // namespace vcl::imgui

#endif // VCL_IMGUI_GUI_TOOLBAR_FRAMES_INFO_EDITOR_FRAME_H
