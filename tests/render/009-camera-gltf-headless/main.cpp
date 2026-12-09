// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include "get_drawable_mesh.h"
#include "run_render_test.h"

#include <vclib/io.h>

#include <catch2/catch_approx.hpp>

#include <filesystem>
#include <string>

static const std::string TEST_NAME = "009-camera-gltf-headless";

namespace {

struct TempDirGuard
{
    std::filesystem::path path;

    explicit TempDirGuard(const std::string& name) :
            path(std::filesystem::temp_directory_path() / name)
    {
        std::filesystem::remove_all(path);
        std::filesystem::create_directories(path);
    }

    ~TempDirGuard()
    {
        std::error_code ec;
        std::filesystem::remove_all(path, ec);
    }
};

void checkCameraEqual(
    const vcl::Camera<float>& actual,
    const vcl::Camera<float>& expected,
    bool                      checkAspectRatio = true,
    float                     tol              = 1e-4f)
{
    REQUIRE(actual.projectionMode() == expected.projectionMode());

    if (expected.projectionMode() ==
        vcl::Camera<float>::ProjectionMode::PERSPECTIVE) {
        REQUIRE(
            actual.fieldOfView() ==
            Catch::Approx(expected.fieldOfView()).margin(tol));
    }
    else {
        REQUIRE(
            actual.verticalHeight() ==
            Catch::Approx(expected.verticalHeight()).margin(tol));
    }

    if (checkAspectRatio) {
        REQUIRE(
            actual.aspectRatio() ==
            Catch::Approx(expected.aspectRatio()).margin(tol));
    }
    REQUIRE(
        actual.nearPlane() == Catch::Approx(expected.nearPlane()).margin(tol));
    REQUIRE(
        actual.farPlane() == Catch::Approx(expected.farPlane()).margin(tol));

    REQUIRE(actual.eye().isApprox(expected.eye(), tol));

    vcl::Point3f actualForward = (actual.center() - actual.eye()).normalized();
    vcl::Point3f expectedForward =
        (expected.center() - expected.eye()).normalized();
    REQUIRE(actualForward.isApprox(expectedForward, tol));
    REQUIRE(actual.up().normalized().isApprox(expected.up().normalized(), tol));
}

void setupDamagedHelmet(vcl::HeadlessMeshViewer& mv)
{
    auto mesh =
        getDrawableMesh<vcl::TriMesh>("gltf/DamagedHelmet/DamagedHelmet.gltf");
    auto settings = mesh.renderSettings();
    settings.setSurface(vcl::MeshRenderInfo::Surface::COLOR_VERTEX_TEX);
    mesh.setRenderSettings(settings);
    mv.pushDrawableObject(std::move(mesh));
}

} // namespace

TEST_CASE("Headless Camera glTF Rendering", "[render][camera][gltf]")
{
    TempDirGuard tmpDir("vclib_render_test_camera_gltf");

    SECTION("load_camera_gltf")
    {
        runRenderTest(
            TEST_NAME,
            "load_camera_gltf",
            setupDamagedHelmet,
            0.0f,
            0.0f,
            2,
            0.005f,
            [](vcl::HeadlessMeshViewer& mv) {
                auto cam = vcl::loadCamera<vcl::Camera<float>>(
                    VCLIB_EXAMPLE_MESHES_PATH "/gltf/camera.gltf");
                mv.setCamera(cam);
                checkCameraEqual(mv.camera(), cam, false);
            });
    }

    SECTION("save_and_reload_camera_gltf")
    {
        runRenderTest(
            TEST_NAME,
            "save_and_reload_camera_gltf",
            setupDamagedHelmet,
            0.6f,
            -20.0f,
            2,
            0.005f,
            [&](vcl::HeadlessMeshViewer& mv) {
                const vcl::Camera<float> origCam = mv.camera();
                const std::string        camFile =
                    (tmpDir.path / "saved_cam.gltf").string();
                vcl::saveCamera(origCam, camFile);

                const auto reloadedCam =
                    vcl::loadCamera<vcl::Camera<float>>(camFile);
                checkCameraEqual(reloadedCam, origCam);
                mv.setCamera(reloadedCam);
            });
    }

    SECTION("save_and_reload_camera_glb")
    {
        runRenderTest(
            TEST_NAME,
            "save_and_reload_camera_glb",
            setupDamagedHelmet,
            -0.75f,
            -15.0f,
            2,
            0.005f,
            [&](vcl::HeadlessMeshViewer& mv) {
                const vcl::Camera<float> origCam = mv.camera();
                const std::string        camFile =
                    (tmpDir.path / "saved_cam.glb").string();
                vcl::saveCamera(origCam, camFile);

                const auto reloadedCam =
                    vcl::loadCamera<vcl::Camera<float>>(camFile);
                checkCameraEqual(reloadedCam, origCam);
                mv.setCamera(reloadedCam);
            });
    }

    SECTION("save_and_reload_ortho_camera_gltf")
    {
        runRenderTest(
            TEST_NAME,
            "save_and_reload_ortho_camera_gltf",
            setupDamagedHelmet,
            0.5f,
            0.0f,
            2,
            0.005f,
            [&](vcl::HeadlessMeshViewer& mv) {
                vcl::Camera<float> orthoCam = mv.camera();
                orthoCam.projectionMode() =
                    vcl::Camera<float>::ProjectionMode::ORTHO;
                orthoCam.verticalHeight() = 2.5f;

                const std::string camFile =
                    (tmpDir.path / "saved_ortho_cam.gltf").string();
                vcl::saveCamera(orthoCam, camFile);

                const auto reloadedCam =
                    vcl::loadCamera<vcl::Camera<float>>(camFile);
                checkCameraEqual(reloadedCam, orthoCam);
                mv.setCamera(reloadedCam);
            });
    }
}

TEST_CASE(
    "Headless Camera glTF Screenshot Consistency",
    "[render][camera][gltf]")
{
    // shuts down the render context when the test ends, after the viewers
    int                      argc = 0;
    vcl::HeadlessApplication app(argc, nullptr);

    TempDirGuard tmpDir("vclib_render_test_camera_gltf_consistency");

    for (const std::string& ext : {".gltf", ".glb"}) {
        vcl::Camera<float> origCam;
        vcl::Image         imgBefore;
        {
            vcl::HeadlessMeshViewer mv1("Headless Camera Before", 1920, 1080);
            setupDamagedHelmet(mv1);
            mv1.fitScene();
            mv1.trackballRotate(vcl::Point3f(0.0f, 1.0f, 0.0f), 0.7f);
            mv1.trackballZoom(-25.0f);
            origCam = mv1.camera();
            mv1.screenshot(imgBefore);
            REQUIRE_FALSE(imgBefore.isNull());
        }

        const std::string camFile = (tmpDir.path / ("cam" + ext)).string();
        vcl::saveCamera(origCam, camFile);
        const auto reloadedCam = vcl::loadCamera<vcl::Camera<float>>(camFile);
        checkCameraEqual(reloadedCam, origCam);

        vcl::Image imgAfter;
        {
            vcl::HeadlessMeshViewer mv2("Headless Camera After", 1920, 1080);
            setupDamagedHelmet(mv2);
            mv2.fitScene();
            mv2.setCamera(reloadedCam);
            mv2.screenshot(imgAfter);
            REQUIRE_FALSE(imgAfter.isNull());
        }

        REQUIRE(imgBefore.width() == imgAfter.width());
        REQUIRE(imgBefore.height() == imgAfter.height());
        REQUIRE(imgBefore.isAlmostEqual(imgAfter, 2, 0.005f));
    }
}
