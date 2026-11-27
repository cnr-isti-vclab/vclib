// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include "get_drawable_mesh.h"

#include <vclib/qt/application.h>
#include <vclib/qt/viewer_widget.h>

#include <QHBoxLayout>
#include <QWidget>

int main(int argc, char** argv)
{
    auto app = vcl::qt::Application(argc, argv);

    QWidget window1;
    window1.setWindowTitle("Viewer Qt 1");
    window1.resize(1200, 600);
    auto* layout       = new QHBoxLayout(&window1);
    auto* viewer1      = new vcl::qt::ViewerWidget(&window1);
    auto* viewer1Right = new vcl::qt::ViewerWidget(&window1);
    layout->addWidget(viewer1);
    layout->addWidget(viewer1Right);

    vcl::qt::ViewerWidget viewer2("Viewer Qt 2");

    // load and set up a drawable mesh
    vcl::DrawableMesh<vcl::TriMesh> drawable = getDrawableMesh<vcl::TriMesh>();

    using enum vcl::MeshRenderInfo::Buffers;
    drawable.color() = vcl::Color::Yellow;
    drawable.updateBuffers({MESH_ADDITIONAL_DATA});

    auto mrs = drawable.renderSettings();
    mrs.setSurface(vcl::MeshRenderInfo::Surface::COLOR_MESH);
    mrs.setSurface(vcl::MeshRenderInfo::Surface::SHADING_FLAT);
    drawable.setRenderSettings(mrs);

    // add the drawable mesh to the scene
    // the viewer will own **a copy** of the drawable mesh
    viewer1->pushDrawableObject(drawable);
    viewer1->fitScene();

    mrs.setSurface(vcl::MeshRenderInfo::Surface::SHADING_SMOOTH);
    mrs.setSurface(vcl::MeshRenderInfo::Surface::COLOR_VERTEX);
    drawable.setRenderSettings(mrs);

    viewer1Right->pushDrawableObject(drawable);
    viewer1Right->fitScene();

    // add the drawable mesh to the scene
    // the viewer will own **a copy** of the drawable mesh
    viewer2.pushDrawableObject(drawable);

    viewer2.fitScene();

    window1.show();
    viewer2.show();

    return app.exec();
}
