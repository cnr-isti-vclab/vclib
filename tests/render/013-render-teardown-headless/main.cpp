// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include "get_drawable_mesh.h"

#include <vclib/bgfx/context.h>
#include <vclib/render/application.h>
#include <vclib/render/drawable/drawable_mesh.h>
#include <vclib/render/headless_mesh_viewer.h>
#include <vclib/render/mesh_viewer.h>

#include <catch2/catch_test_macros.hpp>

#include <optional>

// Render objects can be created before any viewer, and destroyed before or
// after the application that shuts down the context.
TEST_CASE("Render objects outlive the application")
{
    std::optional<vcl::DrawableMesh<vcl::TriMesh>> mesh;
    std::optional<vcl::HeadlessMeshViewer>         viewer;
    {
        vcl::HeadlessApplication app;

        // no viewer yet: the context is created when the GPU data is uploaded
        mesh.emplace(getDrawableMesh<vcl::TriMesh>("bimba.obj"));
        REQUIRE(vcl::Context::isInitialized());

        viewer.emplace("Render teardown", 320, 240);
        vcl::pushDefaultEditors(*viewer);
        viewer->pushDrawableObject(*mesh);
        viewer->fitScene();
        REQUIRE_FALSE(viewer->screenshot().isNull());
    }
    REQUIRE_FALSE(vcl::Context::isInitialized());

    // destroying them must neither crash nor create a new context
    viewer.reset();
    mesh.reset();
    REQUIRE_FALSE(vcl::Context::isInitialized());

    // a new application renders again from scratch
    vcl::HeadlessApplication app;
    vcl::HeadlessMeshViewer  other("Render teardown", 320, 240);
    other.pushDrawableObject(getDrawableMesh<vcl::TriMesh>("bimba.obj"));
    other.fitScene();
    REQUIRE_FALSE(other.screenshot().isNull());
}
