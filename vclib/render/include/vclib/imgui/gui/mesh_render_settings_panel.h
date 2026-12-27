// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IMGUI_GUI_MESH_RENDER_SETTINGS_PANEL_H
#define VCL_IMGUI_GUI_MESH_RENDER_SETTINGS_PANEL_H

#include "../imgui_helpers.h"

#include <vclib/render/drawable/abstract_drawable_mesh.h>
#include <vclib/render/drawable/drawable_object_vector.h>

#include <imgui/imgui.h>

#include <algorithm>
#include <array>
#include <cassert>
#include <functional>
#include <iterator>
#include <memory>
#include <numeric>

namespace vcl::imgui {

/**
 * @brief Dockable ImGui panel for editing MeshRenderSettings (Points, Surface,
 * Wireframe, Edges) of the currently selected mesh or all meshes in a
 * DrawableObjectVector.
 *
 * This is the ImGui counterpart of vcl::qt::MeshRenderSettingsFrame.
 */
class MeshRenderSettingsPanel
{
    std::shared_ptr<vcl::DrawableObjectVector> mDrawList;
    bool                                       mApplyToAll = false;
    std::function<void()>                      mOnSettingsUpdated;

public:
    MeshRenderSettingsPanel() = default;

    /**
     * @brief Constructs a panel bound to the given `DrawableObjectVector`.
     * @param[in] drawList: Shared drawable object list whose selected mesh is
     * edited.
     */
    explicit MeshRenderSettingsPanel(
        std::shared_ptr<vcl::DrawableObjectVector> drawList) :
            mDrawList(std::move(drawList))
    {
    }

    /**
     * @brief Binds the panel to a `DrawableObjectVector`.
     */
    void setDrawableObjectVector(
        std::shared_ptr<vcl::DrawableObjectVector> drawList)
    {
        mDrawList = std::move(drawList);
    }

    /// Returns the currently bound `DrawableObjectVector`.
    const std::shared_ptr<vcl::DrawableObjectVector>& drawableObjectVector()
        const
    {
        return mDrawList;
    }

    /**
     * @brief Sets a callback invoked whenever render settings are modified.
     */
    void setOnSettingsUpdatedCallback(std::function<void()> callback)
    {
        mOnSettingsUpdated = std::move(callback);
    }

    /// Returns true if edits are propagated to all meshes in the bound list.
    bool applyToAll() const { return mApplyToAll; }

    /// Enables or disables propagating setting changes to all meshes.
    void setApplyToAll(bool applyToAll) { mApplyToAll = applyToAll; }

    /**
     * @brief Draws the render settings for the selected mesh in the bound
     * DrawableObjectVector.
     *
     * @return true if any mesh render setting was modified.
     */
    bool draw()
    {
        if (!mDrawList || mDrawList->empty()) {
            ImGui::TextDisabled("No mesh selected");
            return false;
        }

        const uint meshIndex = mDrawList->selectedObjectId();
        if (meshIndex >= mDrawList->size()) {
            ImGui::TextDisabled("No mesh selected");
            return false;
        }

        auto drawable = std::dynamic_pointer_cast<vcl::AbstractDrawableMesh>(
            mDrawList->at(meshIndex));
        if (!drawable) {
            ImGui::TextDisabled("Selected object is not a mesh");
            return false;
        }

        const bool applyToggled =
            ImGui::Checkbox("Apply to all meshes", &mApplyToAll);
        ImGui::Separator();

        const bool changed = draw(*drawable);

        // Propagate settings to every other mesh using updateIfCapable() so
        // modes unsupported by a target mesh (e.g. missing colors/UVs) are
        // safely skipped.
        if ((changed || (applyToggled && mApplyToAll)) && mApplyToAll) {
            const auto& targetSettings = drawable->renderSettings();
            for (uint i = 0; i < mDrawList->size(); ++i) {
                if (i == meshIndex)
                    continue;
                auto other =
                    std::dynamic_pointer_cast<vcl::AbstractDrawableMesh>(
                        mDrawList->at(i));
                if (other) {
                    vcl::MeshRenderSettings rs = other->renderSettings();
                    rs.updateIfCapable(targetSettings);
                    other->setRenderSettings(rs);
                }
            }
        }

        if (changed || (applyToggled && mApplyToAll)) {
            if (mOnSettingsUpdated)
                mOnSettingsUpdated();
            return true;
        }
        return false;
    }

    /**
     * @brief Draws the tabbed render settings directly for a given mesh.
     *
     * @return true if the mesh's render settings were modified.
     */
    static bool draw(vcl::AbstractDrawableMesh& drawable)
    {
        using MRI = vcl::MeshRenderInfo;

        const auto settings    = drawable.renderSettings();
        auto       newSettings = settings;

        if (ImGui::BeginTabBar("##MeshRenderSettingsTabs")) {
            if (newSettings.canPoints(MRI::Points::VISIBLE) &&
                ImGui::BeginTabItem("Points")) {
                drawPointSettings(newSettings);
                ImGui::EndTabItem();
            }

            if (newSettings.canSurface(MRI::Surface::VISIBLE)) {
                if (ImGui::BeginTabItem("Surface")) {
                    drawSurfaceSettings(newSettings);
                    ImGui::EndTabItem();
                }
                if (ImGui::BeginTabItem("Wireframe")) {
                    drawWireframeSettings(newSettings);
                    ImGui::EndTabItem();
                }
            }

            if (newSettings.canEdges(MRI::Edges::VISIBLE) &&
                ImGui::BeginTabItem("Edges")) {
                drawEdgeSettings(newSettings);
                ImGui::EndTabItem();
            }

            ImGui::EndTabBar();
        }

        if (newSettings != settings) {
            drawable.setRenderSettings(newSettings);
            return true;
        }
        return false;
    }

private:
    static void drawPointSettings(vcl::MeshRenderSettings& settings)
    {
        using enum vcl::MeshRenderInfo::Points;

        ImGui::BeginDisabled(!settings.canPoints(VISIBLE));

        ImGui::Checkbox(
            "Visible",
            [&] { return settings.isPoints(VISIBLE); },
            [&](bool vis) { settings.setPoints(VISIBLE, vis); });

        ImGui::RowLabel("Shape:");
        ImGui::RadioButton(
            "Circle",
            [&] { return settings.isPoints(SHAPE_CIRCLE); },
            [&](bool v) {
                if (v)
                    settings.setPoints(SHAPE_CIRCLE);
            });
        ImGui::SameLine();
        ImGui::RadioButton(
            "Pixel",
            [&] { return settings.isPoints(SHAPE_PIXEL); },
            [&](bool v) {
                if (v)
                    settings.setPoints(SHAPE_PIXEL);
            });

        ImGui::RowLabel("Shading:");
        ImGui::BeginDisabled(!settings.canPoints(SHADING_VERT));
        ImGui::RadioButton(
            "Vertex",
            [&] { return settings.isPoints(SHADING_VERT); },
            [&](bool v) {
                if (v)
                    settings.setPoints(SHADING_VERT);
            });
        ImGui::SameLine();
        ImGui::EndDisabled();
        ImGui::RadioButton(
            "None",
            [&] { return settings.isPoints(SHADING_NONE); },
            [&](bool vis) {
                if (vis)
                    settings.setPoints(SHADING_NONE);
            });

        ImGui::RowLabel("Color:");
        const char*               pointColorNames[] = {"Vertex", "Mesh", "User"};
        const std::array<bool, 3> colorSelected     = {
            settings.isPoints(COLOR_VERTEX),
            settings.isPoints(COLOR_MESH),
            settings.isPoints(COLOR_USER)};

        assert(
            std::accumulate(
                std::begin(colorSelected), std::end(colorSelected), 0) == 1);
        const int idx = static_cast<int>(std::distance(
            std::begin(colorSelected),
            std::find(
                std::begin(colorSelected), std::end(colorSelected), true)));
        assert(idx >= 0 && idx < 3);

        ImGui::SetNextItemWidth(-40);
        if (ImGui::BeginCombo("##ComboPointColor", pointColorNames[idx])) {
            for (int n = 0; n < IM_ARRAYSIZE(pointColorNames); n++) {
                const bool selected = (n == idx);
                switch (n) {
                case 0:
                    ImGui::BeginDisabled(!settings.canPoints(COLOR_VERTEX));
                    if (ImGui::Selectable(pointColorNames[n], selected))
                        settings.setPoints(COLOR_VERTEX);
                    ImGui::EndDisabled();
                    break;
                case 1:
                    ImGui::BeginDisabled(!settings.canPoints(COLOR_MESH));
                    if (ImGui::Selectable(pointColorNames[n], selected))
                        settings.setPoints(COLOR_MESH);
                    ImGui::EndDisabled();
                    break;
                case 2:
                    if (ImGui::Selectable(pointColorNames[n], selected))
                        settings.setPoints(COLOR_USER);
                    break;
                default: assert(false); break;
                }
                if (selected)
                    ImGui::SetItemDefaultFocus();
            }
            ImGui::EndCombo();
        }

        ImGui::SameLine();
        ImGui::BeginDisabled(!settings.isPoints(COLOR_USER));
        ImGui::ColorEdit4(
            "##PointColor",
            [&] { return settings.pointUserColor(); },
            [&](vcl::Color c) { settings.setPointsUserColor(c); },
            ImGuiColorEditFlags_NoInputs);
        ImGui::EndDisabled();

        ImGui::RowLabel("Size:");
        ImGui::SetNextItemWidth(-10);
        ImGui::SliderFloat(
            "##PointSize",
            [&] { return settings.pointWidth(); },
            [&](float v) { settings.setPointsWidth(v); },
            1.0f,
            32.0f);

        ImGui::Checkbox(
            "Selection",
            [&] { return settings.isPoints(SELECTION); },
            [&](bool vis) { settings.setPoints(SELECTION, vis); });

        ImGui::SameLine();
        ImGui::Text("Selection Color:");
        ImGui::SameLine();
        ImGui::ColorEdit4(
            "##PointSelectionColor",
            [&] { return settings.pointSelectionColor(); },
            [&](vcl::Color c) {
                c.alpha() = 128;
                settings.setPointSelectionColor(c);
            },
            ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoAlpha);

        ImGui::EndDisabled();
    }

    static void drawSurfaceSettings(vcl::MeshRenderSettings& settings)
    {
        using enum vcl::MeshRenderInfo::Surface;

        ImGui::BeginDisabled(!settings.canSurface(VISIBLE));

        ImGui::Checkbox(
            "Visible",
            [&] { return settings.isSurface(VISIBLE); },
            [&](bool vis) { settings.setSurface(VISIBLE, vis); });

        assert(
            (settings.isSurface(SHADING_SMOOTH) +
             settings.isSurface(SHADING_NORMAL_MAP) +
             settings.isSurface(SHADING_FLAT) +
             settings.isSurface(SHADING_NONE)) == 1);
        ImGui::RowLabel("Shading:");
        ImGui::RadioButton(
            "Smooth",
            [&] { return settings.isSurface(SHADING_SMOOTH); },
            [&](bool vis) {
                if (vis)
                    settings.setSurface(SHADING_SMOOTH);
            });
        ImGui::SameLine();
        ImGui::BeginDisabled(!settings.canSurface(SHADING_NORMAL_MAP));
        ImGui::RadioButton(
            "Normal Map",
            [&] { return settings.isSurface(SHADING_NORMAL_MAP); },
            [&](bool vis) {
                if (vis)
                    settings.setSurface(SHADING_NORMAL_MAP);
            });
        ImGui::EndDisabled();
        ImGui::SameLine();
        ImGui::RadioButton(
            "Flat",
            [&] { return settings.isSurface(SHADING_FLAT); },
            [&](bool vis) {
                if (vis)
                    settings.setSurface(SHADING_FLAT);
            });
        ImGui::SameLine();
        ImGui::RadioButton(
            "None",
            [&] { return settings.isSurface(SHADING_NONE); },
            [&](bool vis) {
                if (vis)
                    settings.setSurface(SHADING_NONE);
            });

        ImGui::BeginDisabled(!settings.canSurface(SPECULAR));
        ImGui::Checkbox(
            "Specular",
            [&] { return settings.isSurface(SPECULAR); },
            [&](bool vis) { settings.setSurface(SPECULAR, vis); });
        ImGui::EndDisabled();

        constexpr uint CS_COUNT =
            toUnderlying(COLOR_USER) - toUnderlying(COLOR_VERTEX) + 1;

        ImGui::RowLabel("Color:");
        const char* surfColorNames[CS_COUNT] = {
            "Vertex", "Face", "Mesh", "PerVertexTex", "PerWedgeTex", "User"};

        const std::array<bool, CS_COUNT> colorSelected = {
            settings.isSurface(COLOR_VERTEX),
            settings.isSurface(COLOR_FACE),
            settings.isSurface(COLOR_MESH),
            settings.isSurface(COLOR_VERTEX_TEX),
            settings.isSurface(COLOR_WEDGE_TEX),
            settings.isSurface(COLOR_USER)};
        assert(
            std::accumulate(
                std::begin(colorSelected), std::end(colorSelected), 0) == 1);
        const int idx = static_cast<int>(std::distance(
            std::begin(colorSelected),
            std::find(
                std::begin(colorSelected), std::end(colorSelected), true)));
        assert(idx >= 0 && idx < int(CS_COUNT));

        ImGui::SetNextItemWidth(-40);
        if (ImGui::BeginCombo("##ComboSurfColor", surfColorNames[idx])) {
            for (int n = 0; n < int(CS_COUNT); n++) {
                const bool selected = (n == idx);
                switch (n) {
                case 0:
                    ImGui::BeginDisabled(!settings.canSurface(COLOR_VERTEX));
                    if (ImGui::Selectable(surfColorNames[n], selected))
                        settings.setSurface(COLOR_VERTEX);
                    ImGui::EndDisabled();
                    break;
                case 1:
                    ImGui::BeginDisabled(!settings.canSurface(COLOR_FACE));
                    if (ImGui::Selectable(surfColorNames[n], selected))
                        settings.setSurface(COLOR_FACE);
                    ImGui::EndDisabled();
                    break;
                case 2:
                    ImGui::BeginDisabled(!settings.canSurface(COLOR_MESH));
                    if (ImGui::Selectable(surfColorNames[n], selected))
                        settings.setSurface(COLOR_MESH);
                    ImGui::EndDisabled();
                    break;
                case 3:
                    ImGui::BeginDisabled(
                        !settings.canSurface(COLOR_VERTEX_TEX));
                    if (ImGui::Selectable(surfColorNames[n], selected))
                        settings.setSurface(COLOR_VERTEX_TEX);
                    ImGui::EndDisabled();
                    break;
                case 4:
                    ImGui::BeginDisabled(!settings.canSurface(COLOR_WEDGE_TEX));
                    if (ImGui::Selectable(surfColorNames[n], selected))
                        settings.setSurface(COLOR_WEDGE_TEX);
                    ImGui::EndDisabled();
                    break;
                case 5:
                    if (ImGui::Selectable(surfColorNames[n], selected))
                        settings.setSurface(COLOR_USER);
                    break;
                default: assert(false); break;
                }
                if (selected)
                    ImGui::SetItemDefaultFocus();
            }
            ImGui::EndCombo();
        }

        ImGui::SameLine();
        ImGui::BeginDisabled(!settings.isSurface(COLOR_USER));
        ImGui::ColorEdit4(
            "##SurfUserColor",
            [&] { return settings.surfaceUserColor(); },
            [&](vcl::Color c) { settings.setSurfaceUserColor(c); },
            ImGuiColorEditFlags_NoInputs);
        ImGui::EndDisabled();

        ImGui::Checkbox(
            "Selection",
            [&] { return settings.isSurface(SELECTION); },
            [&](bool vis) { settings.setSurface(SELECTION, vis); });

        ImGui::SameLine();
        ImGui::Text("Selection Color:");
        ImGui::SameLine();
        ImGui::ColorEdit4(
            "##SurfaceSelectionColor",
            [&] { return settings.surfaceSelectionColor(); },
            [&](vcl::Color c) {
                c.alpha() = 128;
                settings.setSurfaceSelectionColor(c);
            },
            ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoAlpha);

        ImGui::RowLabel("Backface:");
        ImGui::RadioButton(
            "Single",
            [&] { return settings.isSurface(BACKFACE_SINGLE); },
            [&](bool vis) {
                if (vis)
                    settings.setSurface(BACKFACE_SINGLE);
            });
        ImGui::SameLine();
        ImGui::RadioButton(
            "Double",
            [&] { return settings.isSurface(BACKFACE_DOUBLE); },
            [&](bool vis) {
                if (vis)
                    settings.setSurface(BACKFACE_DOUBLE);
            });
        ImGui::SameLine();
        ImGui::RadioButton(
            "Cull",
            [&] { return settings.isSurface(BACKFACE_CULL); },
            [&](bool vis) {
                if (vis)
                    settings.setSurface(BACKFACE_CULL);
            });

        ImGui::EndDisabled();
    }

    static void drawWireframeSettings(vcl::MeshRenderSettings& settings)
    {
        using enum vcl::MeshRenderInfo::Wireframe;

        ImGui::BeginDisabled(!settings.canWireframe(VISIBLE));

        ImGui::Checkbox(
            "Visible",
            [&] { return settings.isWireframe(VISIBLE); },
            [&](bool v) { settings.setWireframe(VISIBLE, v); });

        assert(
            settings.isWireframe(SHADING_VERT) !=
            settings.isWireframe(SHADING_NONE));
        ImGui::RowLabel("Shading:");
        ImGui::RadioButton(
            "Vertex",
            [&] { return settings.isWireframe(SHADING_VERT); },
            [&](bool vis) {
                if (vis)
                    settings.setWireframe(SHADING_VERT);
            });
        ImGui::SameLine();
        ImGui::RadioButton(
            "None",
            [&] { return settings.isWireframe(SHADING_NONE); },
            [&](bool vis) {
                if (vis)
                    settings.setWireframe(SHADING_NONE);
            });

        ImGui::RowLabel("Color:");
        const char*               wireColorNames[] = {"Vertex", "Mesh", "User"};
        const std::array<bool, 3> colorSelected    = {
            settings.isWireframe(COLOR_VERTEX),
            settings.isWireframe(COLOR_MESH),
            settings.isWireframe(COLOR_USER)};
        assert(
            std::accumulate(
                std::begin(colorSelected), std::end(colorSelected), 0) == 1);
        const int idx = static_cast<int>(std::distance(
            std::begin(colorSelected),
            std::find(
                std::begin(colorSelected), std::end(colorSelected), true)));
        assert(idx >= 0 && idx < 3);

        ImGui::SetNextItemWidth(-40);
        if (ImGui::BeginCombo("##ComboWireColor", wireColorNames[idx])) {
            for (int n = 0; n < IM_ARRAYSIZE(wireColorNames); n++) {
                const bool selected = (n == idx);
                switch (n) {
                case 0:
                    ImGui::BeginDisabled(!settings.canWireframe(COLOR_VERTEX));
                    if (ImGui::Selectable(wireColorNames[n], selected))
                        settings.setWireframe(COLOR_VERTEX);
                    ImGui::EndDisabled();
                    break;
                case 1:
                    ImGui::BeginDisabled(!settings.canWireframe(COLOR_MESH));
                    if (ImGui::Selectable(wireColorNames[n], selected))
                        settings.setWireframe(COLOR_MESH);
                    ImGui::EndDisabled();
                    break;
                case 2:
                    if (ImGui::Selectable(wireColorNames[n], selected))
                        settings.setWireframe(COLOR_USER);
                    break;
                default: assert(false); break;
                }
                if (selected)
                    ImGui::SetItemDefaultFocus();
            }
            ImGui::EndCombo();
        }

        ImGui::SameLine();
        ImGui::BeginDisabled(!settings.isWireframe(COLOR_USER));
        ImGui::ColorEdit4(
            "##WireUserColor",
            [&] { return settings.wireframeUserColor(); },
            [&](vcl::Color c) { settings.setWireframeUserColor(c); },
            ImGuiColorEditFlags_NoInputs);
        ImGui::EndDisabled();

        ImGui::RowLabel("Size:");
        ImGui::SetNextItemWidth(-10);
        ImGui::SliderFloat(
            "##WireframeSize",
            [&] { return settings.wireframeWidth(); },
            [&](float v) { settings.setWireframeWidth(v); },
            1.0f,
            32.0f);

        ImGui::EndDisabled();
    }

    static void drawEdgeSettings(vcl::MeshRenderSettings& settings)
    {
        using enum vcl::MeshRenderInfo::Edges;

        ImGui::BeginDisabled(!settings.canEdges(VISIBLE));

        ImGui::Checkbox(
            "Visible",
            [&] { return settings.isEdges(VISIBLE); },
            [&](bool v) { settings.setEdges(VISIBLE, v); });

        assert(
            (settings.isEdges(SHADING_SMOOTH) + settings.isEdges(SHADING_FLAT) +
             settings.isEdges(SHADING_NONE)) == 1);
        ImGui::RowLabel("Shading:");
        ImGui::BeginDisabled(!settings.canEdges(SHADING_SMOOTH));
        ImGui::RadioButton(
            "Smooth",
            [&] { return settings.isEdges(SHADING_SMOOTH); },
            [&](bool v) {
                if (v)
                    settings.setEdges(SHADING_SMOOTH);
            });
        ImGui::EndDisabled();
        ImGui::SameLine();
        ImGui::BeginDisabled(!settings.canEdges(SHADING_FLAT));
        ImGui::RadioButton(
            "Flat",
            [&] { return settings.isEdges(SHADING_FLAT); },
            [&](bool v) {
                if (v)
                    settings.setEdges(SHADING_FLAT);
            });
        ImGui::EndDisabled();
        ImGui::SameLine();
        ImGui::BeginDisabled(!settings.canEdges(SHADING_NONE));
        ImGui::RadioButton(
            "None",
            [&] { return settings.isEdges(SHADING_NONE); },
            [&](bool vis) {
                if (vis)
                    settings.setEdges(SHADING_NONE);
            });
        ImGui::EndDisabled();

        ImGui::RowLabel("Color:");
        const char* edgeColorNames[] = {"Vertex", "Edge", "Mesh", "User"};
        const std::array<bool, 4> colorSelected = {
            settings.isEdges(COLOR_VERTEX),
            settings.isEdges(COLOR_EDGE),
            settings.isEdges(COLOR_MESH),
            settings.isEdges(COLOR_USER)};
        assert(
            std::accumulate(
                std::begin(colorSelected), std::end(colorSelected), 0) == 1);
        const int idx = static_cast<int>(std::distance(
            std::begin(colorSelected),
            std::find(
                std::begin(colorSelected), std::end(colorSelected), true)));
        assert(idx >= 0 && idx < 4);

        ImGui::SetNextItemWidth(-40);
        if (ImGui::BeginCombo("##ComboEdgeColor", edgeColorNames[idx])) {
            for (int n = 0; n < IM_ARRAYSIZE(edgeColorNames); n++) {
                const bool selected = (n == idx);
                switch (n) {
                case 0:
                    ImGui::BeginDisabled(!settings.canEdges(COLOR_VERTEX));
                    if (ImGui::Selectable(edgeColorNames[n], selected))
                        settings.setEdges(COLOR_VERTEX);
                    ImGui::EndDisabled();
                    break;
                case 1:
                    ImGui::BeginDisabled(!settings.canEdges(COLOR_EDGE));
                    if (ImGui::Selectable(edgeColorNames[n], selected))
                        settings.setEdges(COLOR_EDGE);
                    ImGui::EndDisabled();
                    break;
                case 2:
                    ImGui::BeginDisabled(!settings.canEdges(COLOR_MESH));
                    if (ImGui::Selectable(edgeColorNames[n], selected))
                        settings.setEdges(COLOR_MESH);
                    ImGui::EndDisabled();
                    break;
                case 3:
                    if (ImGui::Selectable(edgeColorNames[n], selected))
                        settings.setEdges(COLOR_USER);
                    break;
                default: assert(false); break;
                }
                if (selected)
                    ImGui::SetItemDefaultFocus();
            }
            ImGui::EndCombo();
        }

        ImGui::SameLine();
        ImGui::BeginDisabled(!settings.isEdges(COLOR_USER));
        ImGui::ColorEdit4(
            "##EdgeUserColor",
            [&] { return settings.edgesUserColor(); },
            [&](vcl::Color c) { settings.setEdgesUserColor(c); },
            ImGuiColorEditFlags_NoInputs);
        ImGui::EndDisabled();

        ImGui::RowLabel("Size:");
        ImGui::SetNextItemWidth(-10);
        ImGui::SliderFloat(
            "##EdgeSize",
            [&] { return settings.edgesWidth(); },
            [&](float v) { settings.setEdgesWidth(v); },
            1.0f,
            32.0f);

        ImGui::EndDisabled();
    }
};

} // namespace vcl::imgui

#endif // VCL_IMGUI_GUI_MESH_RENDER_SETTINGS_PANEL_H
