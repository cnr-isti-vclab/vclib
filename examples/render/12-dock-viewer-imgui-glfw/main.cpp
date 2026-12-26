// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include "get_drawable_mesh.h"

#include <vclib/glfw/application.h>
#include <vclib/imgui/dock_window.h>
#include <vclib/imgui/viewer_widget.h>
#include <vclib/render/editors.h>

#include <imgui/imgui.h>

int main(int argc, char** argv)
{
    vcl::glfw::Application app(argc, argv);

    // Top-level dockable ImGui window hosted on GLFW.
    vcl::imgui::DockWindow window("Dock Viewer ImGui (GLFW)", 1280, 800);
    window.setIniFilename(""); // always start with the default layout

    // Two independent embedded 3D ViewerWidgets sharing the same mesh list.
    auto drawList = std::make_shared<vcl::DrawableObjectVector>();
    drawList->pushBack(getDrawableMesh<vcl::TriMesh>());

    vcl::imgui::ViewerWidget mainViewport("Viewport 1", 800, 600, &window);
    mainViewport.setDefaultDockArea(vcl::imgui::DockArea::CENTER);
    mainViewport.setDrawableObjectVector(drawList);
    mainViewport.pushEditor<vcl::ObjectSelectorEditor>(true);
    mainViewport.pushEditor<vcl::SelectionEditor>();
    mainViewport.pushEditor<vcl::InfoEditor>();
    mainViewport.fitScene();

    vcl::imgui::ViewerWidget sideViewport("Viewport 2", 400, 600, &window);
    sideViewport.setDefaultDockArea(vcl::imgui::DockArea::RIGHT);
    sideViewport.setClosable(true);
    sideViewport.setDrawableObjectVector(drawList);
    sideViewport.fitScene();

    // Simple dockable control panel on the left.
    vcl::imgui::DockPanel controlsPanel;
    controlsPanel.title       = "Controls";
    controlsPanel.defaultArea = vcl::imgui::DockArea::LEFT;
    controlsPanel.drawCallback = [&]() {
        bool axis = mainViewport.isAxisVisible();
        if (ImGui::Checkbox("Show Axis (Viewport 1)", &axis)) {
            mainViewport.toggleAxisVisibility();
        }
        bool trackball = mainViewport.isTrackBallVisible();
        if (ImGui::Checkbox("Show Trackball (Viewport 1)", &trackball)) {
            mainViewport.toggleTrackBallVisibility();
        }
        if (ImGui::Button("Fit Scene (Both)")) {
            mainViewport.fitScene();
            sideViewport.fitScene();
        }
        ImGui::Separator();
        ImGui::TextWrapped(
            "Drag panel/viewport tabs to dock, split, or float. "
            "Shortcuts in Viewport 1: R (fit), A (axis), T (trackball), "
            "F/V (face/vertex selection), I (info).");
    };
    window.addDockPanel(std::move(controlsPanel));

    window.setMenuBarCallback([&]() {
        if (ImGui::BeginMenu("View")) {
            bool vp2Open = sideViewport.isOpen();
            if (ImGui::MenuItem("Viewport 2", nullptr, &vp2Open)) {
                sideViewport.setOpen(vp2Open);
            }
            ImGui::Separator();
            window.drawViewMenuItems();
            ImGui::EndMenu();
        }
    });

    window.show();
    return app.exec();
}
