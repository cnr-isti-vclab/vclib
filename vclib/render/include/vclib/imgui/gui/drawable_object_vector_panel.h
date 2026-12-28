// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IMGUI_GUI_DRAWABLE_OBJECT_VECTOR_PANEL_H
#define VCL_IMGUI_GUI_DRAWABLE_OBJECT_VECTOR_PANEL_H

#include "../imgui_helpers.h"

#include <vclib/render/drawable/drawable_object_vector.h>

#include <imgui/imgui.h>

#include <functional>
#include <memory>

namespace vcl::imgui {

/**
 * @brief ImGui panel displaying a DrawableObjectVector with per-object
 * visibility toggles, selection, and hover tooltips.
 *
 * This is the ImGui counterpart of vcl::qt::DrawableObjectVectorTree.
 *
 * The panel does not store the list: it is passed to draw() at each frame, so
 * the panel never keeps the drawable objects alive.
 */
class DrawableObjectVectorPanel
{
    std::function<void()>     mOnVisibilityChanged;
    std::function<void(uint)> mOnSelectionChanged;

public:
    DrawableObjectVectorPanel() = default;

    /**
     * @brief Sets a callback invoked whenever an object's visibility checkbox
     * is toggled.
     */
    void setOnVisibilityChangedCallback(std::function<void()> callback)
    {
        mOnVisibilityChanged = std::move(callback);
    }

    /**
     * @brief Sets a callback invoked when the user selects an object row.
     *
     * The callback receives the newly selected object's index.
     */
    void setOnSelectionChangedCallback(std::function<void(uint)> callback)
    {
        mOnSelectionChanged = std::move(callback);
    }

    /**
     * @brief Draws the object list inside the current ImGui window.
     *
     * @param[in] drawList: the drawable objects to display and edit.
     */
    void draw(vcl::DrawableObjectVector& drawList)
    {
        if (drawList.empty()) {
            ImGui::TextDisabled("No objects loaded");
            return;
        }

        const uint selectedId = drawList.selectedObjectId();

        static constexpr ImGuiTableFlags TABLE_FLAGS =
            ImGuiTableFlags_BordersH | ImGuiTableFlags_RowBg |
            ImGuiTableFlags_ScrollY;

        if (ImGui::BeginTable("##DrawableObjectTable", 2, TABLE_FLAGS)) {
            ImGui::TableSetupColumn(
                "Visible", ImGuiTableColumnFlags_WidthFixed);
            ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthStretch);

            for (uint i = 0; i < drawList.size(); ++i) {
                auto& drawable = *(drawList.at(i));
                ImGui::TableNextRow();
                ImGui::PushID(static_cast<int>(i));

                ImGui::TableSetColumnIndex(0);
                if (ImGui::Checkbox(
                        "##Visible",
                        [&] { return drawable.isVisible(); },
                        [&](bool vis) { drawable.setVisibility(vis); })) {
                    if (mOnVisibilityChanged)
                        mOnVisibilityChanged();
                }

                ImGui::TableSetColumnIndex(1);
                const bool isSelected = (selectedId == i);
                if (ImGui::Selectable(
                        drawable.name().c_str(),
                        isSelected,
                        ImGuiSelectableFlags_SpanAllColumns)) {
                    drawList.setSelectedObjectId(i);
                    if (mOnSelectionChanged)
                        mOnSelectionChanged(i);
                }

                if (!drawable.info().empty() &&
                    ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip)) {
                    ImGui::BeginTooltip();
                    ImGui::TextUnformatted(drawable.info().c_str());
                    ImGui::EndTooltip();
                }

                ImGui::PopID();
            }

            ImGui::EndTable();
        }
    }
};

} // namespace vcl::imgui

#endif // VCL_IMGUI_GUI_DRAWABLE_OBJECT_VECTOR_PANEL_H
