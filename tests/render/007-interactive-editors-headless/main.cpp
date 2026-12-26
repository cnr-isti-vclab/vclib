// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include "get_drawable_mesh.h"
#include "run_render_test.h"

static const std::string TEST_NAME = "007-interactive-editors-headless";

static void testFaceInfo()
{
    runRenderTest(
        TEST_NAME,
        "face_info",
        [](vcl::HeadlessMeshViewer& mv) {
            auto mesh = getDrawableMesh<vcl::TriMesh>("bunny_simplified.obj");
            mv.pushDrawableObject(std::move(mesh));
        },
        0.0f,
        -150.0f,
        2,
        0.005f,
        [](vcl::HeadlessMeshViewer& mv) {
            mv.pushEditor<vcl::InfoEditorBGFX>(true);
            mv.simulateMousePress(
                vcl::MouseButton::LEFT, mv.width() / 2.0, mv.height() / 2.0);
        });
}

static void testFaceSelection()
{
    runRenderTest(
        TEST_NAME,
        "face_selection",
        [](vcl::HeadlessMeshViewer& mv) {
            auto mesh = getDrawableMesh<vcl::TriMesh>("bimba.obj");
            mv.pushDrawableObject(std::move(mesh));
        },
        0.0f,
        0.0f,
        2,
        0.005f,
        [](vcl::HeadlessMeshViewer& mv) {
            auto selectionEditor = mv.pushEditor<vcl::SelectionEditor>(true);
            selectionEditor->settings().selectFaces = true;

            mv.simulateMousePress(vcl::MouseButton::Enum::LEFT, 1046, 384);
            mv.simulateMouseMove(1219, 621);
            mv.simulateMouseRelease(vcl::MouseButton::Enum::LEFT, 1219, 621);

            auto mesh =
                std::dynamic_pointer_cast<vcl::DrawableMesh<vcl::TriMesh>>(
                    mv.drawableObject(0));
            REQUIRE(mesh != nullptr);

            vcl::uint selectedFaces = 0;
            for (const auto& f : mesh->faces()) {
                if (f.selected()) {
                    ++selectedFaces;
                }
            }
            REQUIRE(selectedFaces > 0);
        });
}

TEST_CASE("Info Editor Rendering")
{
    SECTION("face_info")
    {
        testFaceInfo();
    }

    SECTION("poly_info")
    {
        runRenderTest(
            TEST_NAME,
            "poly_info",
            [](vcl::HeadlessMeshViewer& mv) {
                auto mesh = getDrawableMesh<vcl::PolyMesh>(
                    "spot/spot_quadrangulated.obj");
                mv.pushDrawableObject(std::move(mesh));
            },
            1.57079632679f,
            -150.0f,
            2,
            0.005f,
            [](vcl::HeadlessMeshViewer& mv) {
                mv.pushEditor<vcl::InfoEditorBGFX>(true);
                mv.simulateMousePress(
                    vcl::MouseButton::LEFT,
                    mv.width() / 2.0,
                    mv.height() / 2.0);
            });
    }
}

TEST_CASE("Selection Editor Rendering")
{
    SECTION("vertex_selection")
    {
        runRenderTest(
            TEST_NAME,
            "vertex_selection",
            [](vcl::HeadlessMeshViewer& mv) {
                using MRI = vcl::MeshRenderInfo;

                auto mesh = getDrawableMesh<vcl::TriMesh>("bimba.obj");

                auto mrs = mesh.renderSettings();
                mrs.setPoints(MRI::Points::VISIBLE, true);
                mrs.setSurface(MRI::Surface::VISIBLE, false);
                mesh.setRenderSettings(mrs);

                mv.pushDrawableObject(std::move(mesh));
            },
            0.0f,
            0.0f,
            2,
            0.005f,
            [](vcl::HeadlessMeshViewer& mv) {
                auto selectionEditor =
                    mv.pushEditor<vcl::SelectionEditor>(true);
                selectionEditor->settings().selectVertices = true;

                mv.simulateMousePress(vcl::MouseButton::Enum::LEFT, 628, 911);
                mv.simulateMouseMove(1285, 634);
                mv.simulateMouseRelease(
                    vcl::MouseButton::Enum::LEFT, 1285, 634);

                auto mesh =
                    std::dynamic_pointer_cast<vcl::DrawableMesh<vcl::TriMesh>>(
                        mv.drawableObject(0));
                REQUIRE(mesh != nullptr);

                vcl::uint selectedVertices = 0;
                for (const auto& v : mesh->vertices()) {
                    if (v.selected()) {
                        ++selectedVertices;
                    }
                }
                REQUIRE(selectedVertices > 0);
            });
    }

    SECTION("face_selection")
    {
        testFaceSelection();
    }

    auto runFaceSelectionOnlyVisible = [](const std::string& innerTestName,
                                          bool               rotateBack) {
        runRenderTest(
            TEST_NAME,
            innerTestName,
            [](vcl::HeadlessMeshViewer& mv) {
                auto mesh = getDrawableMesh<vcl::TriMesh>("bimba.obj");
                mv.pushDrawableObject(std::move(mesh));
            },
            0.0f,
            0.0f,
            2,
            0.005f,
            [rotateBack](vcl::HeadlessMeshViewer& mv) {
                auto selectionEditor =
                    mv.pushEditor<vcl::SelectionEditor>(true);
                selectionEditor->settings().selectFaces = true;
                selectionEditor->settings().onlyVisible = true;

                mv.simulateMousePress(vcl::MouseButton::Enum::LEFT, 769, 225);
                mv.simulateMouseMove(1242, 436);
                mv.simulateMouseRelease(
                    vcl::MouseButton::Enum::LEFT, 1242, 436);

                auto mesh =
                    std::dynamic_pointer_cast<vcl::DrawableMesh<vcl::TriMesh>>(
                        mv.drawableObject(0));
                REQUIRE(mesh != nullptr);

                vcl::uint selectedFaces = 0;
                for (const auto& f : mesh->faces()) {
                    if (f.selected()) {
                        ++selectedFaces;
                    }
                }
                REQUIRE(selectedFaces > 0);

                if (rotateBack) {
                    mv.trackballRotate(
                        vcl::Point3f(0.0f, 1.0f, 0.0f), vcl::toRad(140.0f));
                }
            });
    };

    SECTION("face_selection_only_visible_front")
    {
        runFaceSelectionOnlyVisible("face_selection_only_visible_front", false);
    }

    SECTION("face_selection_only_visible_back")
    {
        runFaceSelectionOnlyVisible("face_selection_only_visible_back", true);
    }
}

TEST_CASE("A viewer does not inherit the view settings of a closed viewer")
{
    // the text of the info editor uses a view that the first viewer cleared at
    // each frame
    testFaceSelection();
    testFaceInfo();
}
