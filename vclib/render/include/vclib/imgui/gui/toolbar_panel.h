// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IMGUI_GUI_TOOLBAR_PANEL_H
#define VCL_IMGUI_GUI_TOOLBAR_PANEL_H

#include "../icons_codicons.h"
#include "../imgui_helpers.h"
#include "editor_frame.h"

#include <imgui/imgui.h>

#include <memory>
#include <vector>

namespace vcl::imgui {

/**
 * @brief Dockable ImGui toolbar panel containing common viewer toggles (Axis,
 * Trackball, Not Editing) and registered EditorFrameImgui controls.
 *
 * Adapts automatically to horizontal (top/bottom dock) or vertical (left/right
 * dock) orientation based on the available content region.
 */
class ToolbarPanel
{
    std::vector<std::shared_ptr<EditorFrameImgui>> mEditorFrames;

public:
    ToolbarPanel() = default;

    void addEditorFrame(std::shared_ptr<EditorFrameImgui> frame)
    {
        if (frame) {
            mEditorFrames.push_back(std::move(frame));
        }
    }

    void clearEditorFrames() { mEditorFrames.clear(); }

    const std::vector<std::shared_ptr<EditorFrameImgui>>& editorFrames() const
    {
        return mEditorFrames;
    }

    /**
     * @brief Draws the toolbar inside the current ImGui window.
     *
     * @tparam ViewerAppT A viewer/widget exposing axis, trackball, and editor
     * event toggles (e.g. vcl::imgui::ViewerWidget).
     */
    template<typename ViewerAppT>
    void draw(ViewerAppT& viewer)
    {
        const ImVec2 avail      = ImGui::GetContentRegionAvail();
        const bool   horizontal = (avail.x >= avail.y);

        auto nextItem = [&](float spacing = 4.0f) {
            if (horizontal) {
                ImGui::SameLine(0.0f, spacing);
            }
        };

        // Axis toggle
        const bool axisActive = viewer.isAxisVisible();
        if (ImGui::ToggleButton(ICON_CI_COMPASS "##Axis", axisActive)) {
            viewer.toggleAxisVisibility();
            viewer.update();
        }
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort))
            ImGui::SetTooltip("Show Axis");

        nextItem();

        // Trackball toggle
        const bool trackballActive = viewer.isTrackBallVisible();
        if (ImGui::ToggleButton(ICON_CI_GLOBE "##Trackball", trackballActive)) {
            viewer.toggleTrackBallVisibility();
            viewer.update();
        }
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort))
            ImGui::SetTooltip("Show Trackball");

        nextItem(8.0f);

        // Not editing toggle
        const bool notEditing = !viewer.isEditorsEventsEnabled();
        if (ImGui::ToggleButton(
                ICON_CI_CIRCLE_SLASH "##NotEditing", notEditing)) {
            viewer.toggleEditorsEventsEnabled();
            viewer.update();
        }
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort))
            ImGui::SetTooltip("Not Editing Mode");

        // Registered editor frames
        for (auto& frame : mEditorFrames) {
            nextItem(6.0f);
            ImGui::BeginGroup();
            frame->draw();
            ImGui::EndGroup();
        }
    }
};

} // namespace vcl::imgui

#endif // VCL_IMGUI_GUI_TOOLBAR_PANEL_H
