// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include "get_drawable_mesh.h"

#include <vclib/qt/application.h>
#include <vclib/render/mesh_viewer.h>

#include <vclib/algorithms/mesh/stat/bounding_box.h>
#include <vclib/algorithms/mesh/update/transform.h>

int main(int argc, char** argv)
{
    vcl::qt::Application app(argc, argv);

    vcl::MeshViewerT<vcl::MeshViewerType::IMGUI_QT> viewer(
        "Mesh Viewer ImGui Qt");
    vcl::pushDefaultEditors(viewer);

    // The viewer owns a copy, so we can transform the original independently.
    auto mesh = getDrawableMesh<vcl::TriMesh>();
    viewer.pushDrawableObject(mesh);

    const auto bb = vcl::boundingBox(mesh);
    vcl::scale(mesh, 0.5);
    vcl::translate(mesh, vcl::Point3d(bb.size().x(), 0, 0));
    mesh.name() += "_scaled";
    viewer.pushDrawableObject(mesh);

    viewer.fitScene();
    viewer.show();

    return app.exec();
}
