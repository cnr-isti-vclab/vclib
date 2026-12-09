// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include "../common/get_drawable_mesh.h"

#include <vclib/glfw/application.h>
#include <vclib/imgui/mesh_viewer.h>
#include <vclib/render/mesh_viewer.h>

// Each viewer owns its own window and its own ImGui context: the two GUIs are
// completely independent.
int main(int argc, char** argv)
{
    vcl::glfw::Application app(argc, argv);

    vcl::imgui::MeshViewer viewer1("ImGui Viewer 1");
    vcl::imgui::MeshViewer viewer2("ImGui Viewer 2");

    vcl::pushDefaultEditors(viewer1);
    vcl::pushDefaultEditors(viewer2);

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

    for (auto* v : {&viewer1, &viewer2}) {
        v->refreshEditors();
        v->fitScene();
        v->show();
    }

    return app.exec();
}
