// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IMGUI_MESH_VIEWER_IMGUI_DRAWER_H
#define VCL_IMGUI_MESH_VIEWER_IMGUI_DRAWER_H

#include "icons_codicons.h"

#include <vclib/imgui/gui/drawable_object_vector_panel.h>
#include <vclib/imgui/gui/editor_frame.h>
#include <vclib/imgui/gui/logger_panel.h>
#include <vclib/imgui/gui/mesh_render_settings_panel.h>
#include <vclib/imgui/gui/toolbar_frames/bounding_box_editor_frame.h>
#include <vclib/imgui/gui/toolbar_frames/info_editor_frame.h>
#include <vclib/imgui/gui/toolbar_frames/selection_editor_frame.h>
#include <vclib/imgui/gui/toolbar_frames/show_normals_editor_frame.h>
#include <vclib/imgui/gui/toolbar_panel.h>
#include <vclib/imgui/gui/viewer_settings_panel.h>
#include <vclib/render/concepts/viewer.h>
#include <vclib/render/drawers/viewer_drawer.h>
#include <vclib/render/editors.h>
#include <vclib/render/settings/render_mode.h>
#include <vclib/render/settings/viewer_settings.h>

#include <imgui/imgui.h>

#include <algorithm>
#include <memory>
#include <utility>

namespace vcl::imgui {

template<typename DerivedRenderApp>
class MeshViewerDrawerImgui : public vcl::ViewerDrawer<DerivedRenderApp>
{
    using Base = vcl::ViewerDrawer<DerivedRenderApp>;

    bool mShowViewerSettings = false;
    bool mShowLogger         = false;

    // height of the tallest mesh settings drawn so far
    float mMeshSettingsHeight = 0.0f;

    // Declared before the other panels, so it is destroyed after them: the
    // toolbar frames, and the objects that their editors keep, can log in their
    // destructors.
    LoggerPanel               mLoggerPanel;
    DrawableObjectVectorPanel mMeshListPanel;
    MeshRenderSettingsPanel   mMeshRenderSettingsPanel;
    ViewerSettingsPanel       mViewerSettingsPanel;
    ToolbarPanel              mToolbarPanel;

public:
    MeshViewerDrawerImgui(uint width = 1024, uint height = 768) :
            Base(width, height)
    {
    }

    void addEditorFrame(std::shared_ptr<EditorFrameImgui> frame)
    {
        mToolbarPanel.addEditorFrame(std::move(frame));
    }

    LoggerPanel& logger() { return mLoggerPanel; }

    virtual void onDraw(vcl::uint viewId) override
    {
        // draw parent
        Base::onDraw(viewId);

        if constexpr (ViewerConcept<Base>) {
            ViewerSettings viewerSettings = Base::viewerSettings();

            // Main Menu Bar
            if (ImGui::BeginMainMenuBar()) {
                if (ImGui::BeginMenu("View")) {
                    ImGui::MenuItem(
                        ICON_CI_INFO " Logger", nullptr, &mShowLogger);
                    ImGui::EndMenu();
                }

                if (ImGui::BeginMenu("Render")) {
                    if (ImGui::BeginMenu("Render Mode")) {
                        bool classicChecked =
                            (viewerSettings.renderMode == RenderMode::CLASSIC);
                        if (ImGui::MenuItem(
                                "Classic", nullptr, &classicChecked)) {
                            viewerSettings.renderMode = RenderMode::CLASSIC;
                            Base::setViewerSettings(viewerSettings);
                        }
                        bool pbrChecked =
                            (viewerSettings.renderMode == RenderMode::PBR);
                        if (ImGui::MenuItem("PBR", nullptr, &pbrChecked)) {
                            viewerSettings.renderMode = RenderMode::PBR;
                            Base::setViewerSettings(viewerSettings);
                        }
                        bool gaussianSplatChecked =
                            (viewerSettings.renderMode == RenderMode::GAUSSIAN_SPLAT);
                        if (ImGui::MenuItem(
                                "Gaussian Splat", nullptr, &gaussianSplatChecked)) {
                            viewerSettings.renderMode = RenderMode::GAUSSIAN_SPLAT;
                            Base::setViewerSettings(viewerSettings);
                        }
                        ImGui::EndMenu();
                    }
                    ImGui::MenuItem(
                        ICON_CI_SETTINGS_GEAR " Viewer Settings",
                        nullptr,
                        &mShowViewerSettings);
                    ImGui::EndMenu();
                }
                ImGui::EndMainMenuBar();
            }

            // Viewer Settings Window
            if (mShowViewerSettings) {
                if (ImGui::Begin(
                        ICON_CI_SETTINGS_GEAR
                        " Viewer Settings###ViewerSettings",
                        &mShowViewerSettings)) {
                    if (mViewerSettingsPanel.draw(viewerSettings)) {
                        Base::setViewerSettings(viewerSettings);
                    }
                }
                ImGui::End();
            }
        }

        // On the first frame the viewport work area still includes the menu.
        const auto* viewport = ImGui::GetMainViewport();
        const float top = viewport->Pos.y + ImGui::GetFrameHeight() + 10.0f;
        ImGui::SetNextWindowPos(
            ImVec2(viewport->Pos.x + 10.0f, top), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(ImVec2(300, 0), ImGuiCond_FirstUseEver);
        if (ImGui::Begin(ICON_CI_LAYERS " Meshes###Meshes")) {
            // The list fills the height left by the settings below it, measured
            // when they are drawn. The tallest ones count, otherwise the tabs
            // would move when switching to a shorter one.
            const ImVec2 avail = ImGui::GetContentRegionAvail();
            const float  listHeight =
                std::max(avail.y - mMeshSettingsHeight, 260.0f);
            if (ImGui::BeginChild(
                    "##ListContainer",
                    ImVec2(avail.x, listHeight),
                    ImGuiChildFlags_None,
                    ImGuiWindowFlags_HorizontalScrollbar)) {
                if (mMeshListPanel.draw(Base::drawableObjectVector()))
                    Base::requestUpdate();
            }
            ImGui::EndChild();

            const float settingsTop = ImGui::GetCursorPosY();
            ImGui::Separator();
            if (mMeshRenderSettingsPanel.draw(Base::drawableObjectVector()))
                Base::requestUpdate();
            mMeshSettingsHeight = std::max(
                mMeshSettingsHeight, ImGui::GetCursorPosY() - settingsTop);
        }
        ImGui::End();

        // Optional Logger Window
        if (mShowLogger) {
            ImGui::SetNextWindowSize(
                ImVec2(520.0f, 220.0f), ImGuiCond_FirstUseEver);
            if (ImGui::Begin(ICON_CI_INFO " Logger###Logger", &mShowLogger)) {
                mLoggerPanel.draw();
            }
            ImGui::End();
        }

        // Floating editors toolbar
        drawToolbar(ImVec2(viewport->Pos.x + viewport->Size.x - 10.0f, top));
    }

private:
    void drawToolbar(const ImVec2& toolbarPos)
    {
        ImGui::SetNextWindowPos(
            toolbarPos, ImGuiCond_FirstUseEver, ImVec2(1.0f, 0.0f));
        ImGui::SetNextWindowBgAlpha(0.85f);

        const ImGuiWindowFlags flags =
            ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse |
            ImGuiWindowFlags_AlwaysAutoResize |
            ImGuiWindowFlags_NoSavedSettings |
            ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav;

        if (ImGui::Begin("Toolbar", nullptr, flags)) {
            mToolbarPanel.draw(*this);
        }
        ImGui::End();
    }
};

} // namespace vcl::imgui

#endif // VCL_IMGUI_MESH_VIEWER_IMGUI_DRAWER_H
