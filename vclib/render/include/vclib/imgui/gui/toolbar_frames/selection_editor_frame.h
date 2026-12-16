// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IMGUI_GUI_TOOLBAR_FRAMES_SELECTION_EDITOR_FRAME_H
#define VCL_IMGUI_GUI_TOOLBAR_FRAMES_SELECTION_EDITOR_FRAME_H

#include "../editor_frame.h"
#include "../../icons_codicons.h"
#include "../../imgui_helpers.h"

#include <vclib/render/editors/selection_editor.h>

#include <imgui/imgui.h>

#include <memory>

namespace vcl::imgui {

template<typename ViewerType>
class SelectionEditorFrameImgui : public EditorFrameImgui
{
    std::shared_ptr<vcl::SelectionEditor<ViewerType>> mEditor;

public:
    explicit SelectionEditorFrameImgui(
        std::shared_ptr<vcl::SelectionEditor<ViewerType>> editor) :
            mEditor(editor)
    {
    }

    void draw() override
    {
        if (!mEditor)
            return;

        vcl::SelectionEditorSettings& selSettings = mEditor->settings();

        bool vSel = selSettings.selectVertices;
        bool fSel = selSettings.selectFaces;

        if (ImGui::ToggleButton(ICON_CI_CIRCLE_FILLED "##VSel", vSel)) {
            vSel                       = !vSel;
            selSettings.selectVertices = vSel;
            mEditor->setActive(vSel || fSel);
            mEditor->refreshSettings();
        }
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort))
            ImGui::SetTooltip("Vertex Selection");

        ImGui::SameLine(0, 2);
        if (ImGui::ToggleButton(ICON_CI_SYMBOL_STRUCTURE "##FSel", fSel)) {
            fSel                    = !fSel;
            selSettings.selectFaces = fSel;
            mEditor->setActive(vSel || fSel);
            mEditor->refreshSettings();
        }
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort))
            ImGui::SetTooltip("Face Selection");

        // small settings popup button
        ImGui::SameLine(0, 2);
        if (ImGui::Button(ICON_CI_CHEVRON_DOWN "##SelSettings")) {
            ImGui::OpenPopup("##SelSettingsPopup");
        }
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort))
            ImGui::SetTooltip("Selection Settings");

        if (ImGui::BeginPopup("##SelSettingsPopup")) {
            drawSelectionSettings();
            ImGui::EndPopup();
        }
    }

private:
    void drawSelectionSettings()
    {
        vcl::SelectionEditorSettings& sts = mEditor->settings();

        // Edit mode
        static const char* editModeNames[] = {
            "None", "Selected Object", "Visible Objects", "All Objects"};
        int currentMode = vcl::toUnderlying(sts.editMode);
        ImGui::Text("Apply to:");
        ImGui::SameLine();
        ImGui::SetNextItemWidth(130);
        if (ImGui::BeginCombo("##SelEditMode", editModeNames[currentMode])) {
            for (int n = 0; n < IM_ARRAYSIZE(editModeNames); n++) {
                bool selected = (n == currentMode);
                if (n == 0 || n == 3)
                    ImGui::BeginDisabled();
                if (ImGui::Selectable(editModeNames[n], selected)) {
                    sts.editMode =
                        static_cast<vcl::EditorSettings::EditMode>(n);
                    mEditor->refreshSettings();
                }
                if (n == 0 || n == 3)
                    ImGui::EndDisabled();
                if (selected)
                    ImGui::SetItemDefaultFocus();
            }
            ImGui::EndCombo();
        }

        // Only visible checkbox
        bool onlyVisible = sts.onlyVisible;
        ImGui::Checkbox(
            "Only Visible Faces",
            [&] { return onlyVisible; },
            [&](bool v) {
                sts.onlyVisible = v;
                mEditor->refreshSettings();
            });
    }
};

template<typename ViewerType>
struct EditorFrameTraits<vcl::SelectionEditor, ViewerType>
{
    using ToolbarFrameType = SelectionEditorFrameImgui<ViewerType>;
};

} // namespace vcl::imgui

#endif // VCL_IMGUI_GUI_TOOLBAR_FRAMES_SELECTION_EDITOR_FRAME_H
