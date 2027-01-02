// VCLib - Visual Computing Library
// Copyright (C) 2021-2027 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include <vclib/algorithms/mesh.h>
#include <vclib/meshes.h>
#include <vclib/render/application.h>
#include <vclib/render/canvas.h>
#include <vclib/render/drawable/drawable_mesh.h>
#include <vclib/render/drawers/viewer_drawer.h>
#include <vclib/render/headless_manager.h>
#include <vclib/render/render_app.h>

#include <catch2/catch_test_macros.hpp>

#include <memory>
#include <vector>

// Counts the requests of a paint.
template<typename App>
class CountingManager : public vcl::HeadlessManager<App>
{
public:
    using vcl::HeadlessManager<App>::HeadlessManager;

    vcl::uint requests = 0;

    void update() { ++requests; }

    void paint() { App::WM::paint(static_cast<App*>(this)); }
};

using Viewer = vcl::RenderApp<CountingManager, vcl::Canvas, vcl::ViewerDrawer>;

// A window manager may paint only when it is asked to (e.g. Qt): what changes
// the picture must ask for a paint.
TEST_CASE("A viewer asks for a paint when what it draws changes")
{
    vcl::HeadlessApplication app;
    Viewer                   viewer("Viewer", 64, 64);

    const auto mesh = std::make_shared<vcl::DrawableMesh<vcl::TriMesh>>(
        vcl::createCube<vcl::TriMesh>());

    auto asksForPaint = [&](auto&& change) {
        viewer.requests = 0;
        change();
        return viewer.requests > 0;
    };

    SECTION("the objects")
    {
        CHECK(asksForPaint([&] { viewer.pushDrawableObject(*mesh); }));
        CHECK(asksForPaint([&] { viewer.pushDrawableObject(mesh); }));
        CHECK(asksForPaint([&] {
            viewer.pushDrawableObjects(
                std::vector<std::shared_ptr<vcl::DrawableObject>> {mesh});
        }));
        CHECK(asksForPaint([&] { viewer.insertDrawableObject(0, *mesh); }));
        CHECK(asksForPaint([&] { viewer.insertDrawableObject(0, mesh); }));
        CHECK(asksForPaint([&] { viewer.refreshEditors(); }));
        CHECK(asksForPaint([&] { viewer.removeDrawableObject(0); }));
        CHECK(asksForPaint([&] { viewer.clearDrawableObjects(); }));
        CHECK(asksForPaint([&] {
            viewer.setDrawableObjectVector(
                std::make_shared<vcl::DrawableObjectVector>());
        }));
    }

    SECTION("the camera")
    {
        viewer.pushDrawableObject(mesh);
        CHECK(asksForPaint([&] { viewer.fitScene(); }));
        CHECK(asksForPaint([&] { viewer.fitView(); }));
        CHECK(asksForPaint([&] { viewer.reset(); }));
        CHECK(asksForPaint([&] { viewer.focus({0.1f, 0.2f, 0.3f}); }));
        CHECK(asksForPaint([&] { viewer.setCamera(viewer.camera()); }));
        CHECK(asksForPaint([&] { viewer.trackballRotate({0, 1, 0}, 0.1f); }));
    }

    SECTION("the settings")
    {
        nlohmann::json settings;
        viewer.saveSettings(settings);

        CHECK(
            asksForPaint([&] { viewer.setBackgroundColor(vcl::Color::Red); }));
        CHECK(asksForPaint(
            [&] { viewer.setViewerSettings(viewer.viewerSettings()); }));
        CHECK(asksForPaint([&] { viewer.loadSettings(settings); }));
        CHECK(asksForPaint([&] { viewer.setEnvironment(nullptr); }));
        CHECK(asksForPaint([&] { viewer.setPanorama(""); }));
    }

    SECTION("not a paint, that would never stop")
    {
        viewer.pushDrawableObject(mesh);
        viewer.fitScene();
        viewer.paint();
        CHECK_FALSE(asksForPaint([&] { viewer.paint(); }));
    }
}
