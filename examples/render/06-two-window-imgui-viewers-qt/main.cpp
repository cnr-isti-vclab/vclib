// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include "get_drawable_mesh.h"

#include <vclib/imgui/imgui_drawer.h>
#include <vclib/imgui/imgui_stats_drawer.h>
#include <vclib/qt/application.h>
#include <vclib/qt/widget_manager.h>
#include <vclib/render/canvas.h>
#include <vclib/render/drawers/viewer_drawer.h>
#include <vclib/render/render_app.h>

// Each viewer owns its own window and its own ImGui context: the two GUIs are
// completely independent.
int main(int argc, char** argv)
{
    auto app = vcl::qt::Application(argc, argv);

    using ImGuiViewer = vcl::RenderApp<
        vcl::qt::WidgetManager,
        vcl::Canvas,
        vcl::imgui::ImGuiDrawer,
        vcl::ViewerDrawer,
        vcl::imgui::ImguiStatsDrawer>;

    ImGuiViewer viewer1("ImGui Viewer Qt 1");
    ImGuiViewer viewer2("ImGui Viewer Qt 2");

    vcl::DrawableMesh<vcl::TriMesh> drawable = getDrawableMesh<vcl::TriMesh>();

    // the viewers own a copy of the drawable mesh
    viewer1.pushDrawableObject(drawable);

    using enum vcl::MeshRenderInfo::Buffers;
    drawable.color() = vcl::Color::Yellow;
    drawable.updateBuffers({MESH_ADDITIONAL_DATA});

    auto mrs = drawable.renderSettings();
    mrs.setSurface(vcl::MeshRenderInfo::Surface::COLOR_MESH);
    mrs.setSurface(vcl::MeshRenderInfo::Surface::SHADING_FLAT);
    drawable.setRenderSettings(mrs);

    viewer2.pushDrawableObject(drawable);

    viewer1.fitScene();
    viewer2.fitScene();

    viewer1.show();
    viewer2.show();

    return app.exec();
}
