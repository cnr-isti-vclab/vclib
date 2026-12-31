// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include "run_render_test.h"
#include "shared_objects.h"

#include <vclib/algorithms/mesh.h>

#include <optional>

static const std::string TEST_NAME = "006-mesh-pbr-headless";

TEST_CASE("PBR Rendering")
{
    std::vector<std::string> panoramas = {"pisa.hdr", "uffizi.exr"};
    std::vector<std::string> meshes    = {
        "DamagedHelmet/DamagedHelmet.gltf",
        "MetalRoughSpheres/MetalRoughSpheres.gltf",
        "CompareAmbientOcclusion/CompareAmbientOcclusion.gltf",
        "NormalTangentMirrorTest/NormalTangentMirrorTest.gltf",
        "AnisotropyRotationTest/AnisotropyRotationTest.gltf",
        "SpecularTest/SpecularTest.gltf",
        "ClearcoatWicker/ClearcoatWicker.gltf",
        "CompareEmissiveStrength/CompareEmissiveStrength.gltf"};
    std::vector<float> angles = {0.0f, 3.14159265f / 4.0f};

    for (const auto& meshName : meshes) {
        for (const auto& panoramaName : panoramas) {
            for (size_t i = 0; i < angles.size(); ++i) {
                float angle = angles[i];

                std::string cleanMeshName =
                    meshName.substr(0, meshName.find_first_of("/."));
                std::string cleanPanName =
                    panoramaName.substr(0, panoramaName.find_first_of("/."));
                std::string testName = cleanMeshName + "_" + cleanPanName +
                                       "_angle" + std::to_string(i);

                SECTION(testName)
                {
                    runRenderTest(
                        TEST_NAME,
                        testName,
                        [&](vcl::HeadlessMeshViewer& mv) {
                            // the drawable mesh and the environment are
                            // built once and shared by the renders that use
                            // them
                            mv.pushDrawableObject(
                                sharedDrawableMesh<vcl::TriMesh>(
                                    "gltf/" + meshName));
                            mv.setEnvironment(sharedEnvironment(
                                std::string(VCLIB_ASSETS_PATH) + "/panoramas/" +
                                panoramaName));

                            auto viewerSettings       = mv.viewerSettings();
                            viewerSettings.renderMode = vcl::RenderMode::PBR;
                            viewerSettings.renderBackgroundPanorama = true;
                            viewerSettings.imageBasedLighting       = true;

                            mv.setViewerSettings(viewerSettings);
                        },
                        angle,
                        -150.0f,
                        10,
                        0.02f);
                }
            }
        }
    }
}

TEST_CASE("PBR Environment Sharing")
{
    const std::string pisaPath =
        std::string(VCLIB_ASSETS_PATH) + "/panoramas/pisa.hdr";
    const std::string uffiziPath =
        std::string(VCLIB_ASSETS_PATH) + "/panoramas/uffizi.exr";

    // renders the helmet with the environment set by setEnvironment
    auto render = [](std::function<void(vcl::HeadlessMeshViewer&)> setEnv) {
        testApplication();
        vcl::HeadlessMeshViewer mv("Headless Mesh Viewer", 800, 600);
        mv.pushDrawableObject(
            sharedDrawableMesh<vcl::TriMesh>(
                "gltf/DamagedHelmet/DamagedHelmet.gltf"));
        setEnv(mv);

        auto settings                     = mv.viewerSettings();
        settings.renderMode               = vcl::RenderMode::PBR;
        settings.renderBackgroundPanorama = true;
        settings.imageBasedLighting       = true;
        mv.setViewerSettings(settings);
        mv.fitScene();

        vcl::Image image;
        mv.screenshot(image);
        REQUIRE_FALSE(image.isNull());
        return image;
    };

    // reference: the viewer loads the panorama of its settings
    vcl::Image loaded = render([&](vcl::HeadlessMeshViewer& mv) {
        mv.setPanorama(pisaPath);
        REQUIRE(mv.environment() != nullptr);
        CHECK(mv.environment()->panoramaPath() == pisaPath);
    });

    SECTION("Shared environment")
    {
        vcl::Image shared = render([&](vcl::HeadlessMeshViewer& mv) {
            mv.setEnvironment(sharedEnvironment(pisaPath));
            CHECK(mv.viewerSettings().panoramaPath == pisaPath);
        });
        CHECK(loaded.isAlmostEqual(shared, 2, 0.001f));
    }

    SECTION("Swapped environment")
    {
        vcl::Image swapped = render([&](vcl::HeadlessMeshViewer& mv) {
            mv.setEnvironment(sharedEnvironment(uffiziPath));
            vcl::Image image;
            mv.screenshot(image);
            mv.setEnvironment(sharedEnvironment(pisaPath));
        });
        CHECK(loaded.isAlmostEqual(swapped, 2, 0.001f));

        vcl::Image other = render([&](vcl::HeadlessMeshViewer& mv) {
            mv.setEnvironment(sharedEnvironment(uffiziPath));
        });
        CHECK_FALSE(loaded.isAlmostEqual(other, 2, 0.001f));
    }

    SECTION("No environment")
    {
        render([&](vcl::HeadlessMeshViewer& mv) {
            mv.setEnvironment(sharedEnvironment(pisaPath));
            mv.setEnvironment(nullptr);
            CHECK(mv.environment() == nullptr);
            CHECK(mv.viewerSettings().panoramaPath.empty());
        });
    }
}

// A viewer sets its light and its settings once for all its objects, which bgfx
// can draw in another order: they must not get the ones of another viewer.
TEST_CASE("Two viewers keep their own light and settings")
{
    testApplication();

    auto sphere = [](double radius) {
        auto mesh = vcl::createSphereSpherifiedCube<vcl::TriMesh>(
            vcl::Sphered(vcl::Point3d(0, 0, 0), radius), 8);
        vcl::updateFaceNormals(mesh);
        vcl::updateVertexNormalsFromFaceNormals(mesh);
        vcl::updateBoundingBox(mesh);
        return vcl::makeDrawable(std::move(mesh));
    };

    auto setup = [](vcl::HeadlessMeshViewer& mv) {
        auto settings       = mv.viewerSettings();
        settings.renderMode = vcl::RenderMode::PBR;
        mv.setViewerSettings(settings);
        mv.fitScene();
    };

    auto screenshot = [](vcl::HeadlessMeshViewer& mv) {
        vcl::Image image;
        mv.screenshot(image);
        REQUIRE_FALSE(image.isNull());
        return image;
    };

    vcl::HeadlessMeshViewer first("First", 320, 240);
    first.pushDrawableObject(sphere(1.0));
    setup(first);
    screenshot(first);

    // The screenshots of the second viewer use the lowest free view id, the one
    // of the closed viewer: bgfx draws them before the canvas, which would set
    // the right values.
    std::optional<vcl::HeadlessMeshViewer> closed;
    closed.emplace("Closed", 320, 240);
    vcl::HeadlessMeshViewer second("Second", 320, 240);
    closed.reset();

    // The first object is a wireframe, hidden inside the second one: bgfx draws
    // it last, because it is blended.
    auto wireframe = sphere(0.5);
    auto settings  = wireframe.renderSettings();
    settings.setSurface(vcl::MeshRenderInfo::Surface::VISIBLE, false);
    settings.setWireframe(vcl::MeshRenderInfo::Wireframe::VISIBLE);
    wireframe.setRenderSettings(settings);
    second.pushDrawableObject(std::move(wireframe));
    second.pushDrawableObject(sphere(1.0));
    setup(second);

    const vcl::Image expected = screenshot(second);

    SECTION("Light")
    {
        first.setLightDirection(vcl::Point3f(1.0f, 0.0f, 0.0f));
    }

    SECTION("Exposure")
    {
        auto viewerSettings     = first.viewerSettings();
        viewerSettings.exposure = 4.0f;
        first.setViewerSettings(viewerSettings);
    }

    screenshot(first);

    CHECK(screenshot(second).isAlmostEqual(expected, 2, 0.0f));
}
