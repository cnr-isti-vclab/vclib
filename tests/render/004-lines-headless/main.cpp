// VCLib - Visual Computing Library
// Copyright (C) 2021-2027 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include "run_render_test.h"

#include <vclib/bgfx/drawable/drawable_lines.h>
#include <vclib/meshes.h>

#include <ranges>
#include <vector>

static const std::string TEST_NAME = "004-lines-headless";

// We need a helper to create the edge mesh and wrap it in a drawable mesh
vcl::DrawableMesh<vcl::EdgeMesh> getDrawableEdgeMesh()
{
    // 1. Create Icosahedron
    vcl::TriMesh icosahedron = vcl::createIcosahedron<vcl::TriMesh>();

    // 2. Compute normals on faces and vertices
    vcl::updateFaceNormals(icosahedron);
    vcl::updateVertexNormalsFromFaceNormals(icosahedron);

    // 3. Compute adjacency
    icosahedron.enableFaceAdjacentFaces();
    vcl::updateFaceAdjacentFaces(icosahedron);

    // 4. Select crease edges (all edges of icosahedron since it's angular)
    vcl::selectCreaseFaceEdges(icosahedron, -vcl::toRad(1.f), vcl::toRad(1.f));

    // 5. Extract edge mesh
    vcl::EdgeMesh em =
        vcl::faceEdgeSelectionMeshFilter<vcl::EdgeMesh>(icosahedron);

    // Ensure the edge mesh has the required components
    em.enableVertexColor();
    em.enableEdgeColor();

    // Deterministically assign colors
    for (auto v : em.vertices()) {
        if (v.index() % 3 == 0)
            v.color() = vcl::Color::Red;
        else if (v.index() % 3 == 1)
            v.color() = vcl::Color::Green;
        else
            v.color() = vcl::Color::Blue;
    }

    for (auto e : em.edges()) {
        if (e.index() % 3 == 0)
            e.color() = vcl::Color::Yellow;
        else if (e.index() % 3 == 1)
            e.color() = vcl::Color::Cyan;
        else
            e.color() = vcl::Color::Magenta;
    }

    // Set mesh color
    em.color() = vcl::Color::Magenta;

    return vcl::makeDrawable(std::move(em));
}

TEST_CASE("Lines Shading Modes")
{
    SECTION("Shading None")
    {
        runRenderTest(
            TEST_NAME,
            "shading_none",
            [](vcl::HeadlessMeshViewer& mv) {
                auto mesh = getDrawableEdgeMesh();

                auto settings = mesh.renderSettings();
                settings.setEdges(vcl::MeshRenderInfo::Edges::VISIBLE, true);
                settings.setEdges(vcl::MeshRenderInfo::Edges::SHADING_NONE);
                settings.setEdgesWidth(4);
                mesh.setRenderSettings(settings);

                mv.pushDrawableObject(std::move(mesh));
            },
            0.f,
            150.f);
    }

    SECTION("Shading Smooth")
    {
        runRenderTest(
            TEST_NAME,
            "shading_smooth",
            [](vcl::HeadlessMeshViewer& mv) {
                auto mesh = getDrawableEdgeMesh();

                auto settings = mesh.renderSettings();
                settings.setEdges(vcl::MeshRenderInfo::Edges::VISIBLE, true);
                settings.setEdges(vcl::MeshRenderInfo::Edges::SHADING_SMOOTH);
                settings.setEdgesWidth(4);
                mesh.setRenderSettings(settings);

                mv.pushDrawableObject(std::move(mesh));
            },
            0.f,
            150.f);
    }
}

TEST_CASE("Lines Color Modes")
{
    SECTION("Color User")
    {
        runRenderTest(
            TEST_NAME,
            "color_user",
            [](vcl::HeadlessMeshViewer& mv) {
                auto mesh = getDrawableEdgeMesh();

                auto settings = mesh.renderSettings();
                settings.setEdges(vcl::MeshRenderInfo::Edges::VISIBLE, true);
                settings.setEdgesUserColor(vcl::Color::DarkYellow);
                settings.setEdges(vcl::MeshRenderInfo::Edges::COLOR_USER);
                settings.setEdgesWidth(4);
                mesh.setRenderSettings(settings);

                mv.pushDrawableObject(std::move(mesh));
            },
            0.f,
            150.f);
    }

    SECTION("Color Mesh")
    {
        runRenderTest(
            TEST_NAME,
            "color_mesh",
            [](vcl::HeadlessMeshViewer& mv) {
                auto mesh = getDrawableEdgeMesh();

                auto settings = mesh.renderSettings();
                settings.setEdges(vcl::MeshRenderInfo::Edges::VISIBLE, true);
                settings.setEdges(vcl::MeshRenderInfo::Edges::COLOR_MESH);
                settings.setEdgesUserColor(
                    vcl::Color::Green); // Different color to ensure it's not
                                        // used
                settings.setEdgesWidth(4);
                mesh.setRenderSettings(settings);

                mv.pushDrawableObject(std::move(mesh));
            },
            0.f,
            150.f);
    }

    SECTION("Color Vertex")
    {
        runRenderTest(
            TEST_NAME,
            "color_vertex",
            [](vcl::HeadlessMeshViewer& mv) {
                auto mesh = getDrawableEdgeMesh();

                auto settings = mesh.renderSettings();
                settings.setEdges(vcl::MeshRenderInfo::Edges::VISIBLE, true);
                settings.setEdges(vcl::MeshRenderInfo::Edges::COLOR_VERTEX);
                settings.setEdgesWidth(4);
                mesh.setRenderSettings(settings);

                mv.pushDrawableObject(std::move(mesh));
            },
            0.f,
            150.f);
    }

    SECTION("Color Edge")
    {
        runRenderTest(
            TEST_NAME,
            "color_edge",
            [](vcl::HeadlessMeshViewer& mv) {
                auto mesh = getDrawableEdgeMesh();

                auto settings = mesh.renderSettings();
                settings.setEdges(vcl::MeshRenderInfo::Edges::VISIBLE, true);
                settings.setEdges(vcl::MeshRenderInfo::Edges::COLOR_EDGE);
                settings.setEdgesWidth(4);
                mesh.setRenderSettings(settings);

                mv.pushDrawableObject(std::move(mesh));
            },
            0.f,
            150.f);
    }
}

TEST_CASE("Lines Selection")
{
    SECTION("Edge Selection")
    {
        runRenderTest(
            TEST_NAME,
            "edge_selection",
            [](vcl::HeadlessMeshViewer& mv) {
                auto mesh = getDrawableEdgeMesh();

                mesh.updateRenderSettingsCapabilities();

                // Deterministically assign selection to edges
                for (auto e : mesh.edges()) {
                    if (e.index() % 2 == 0)
                        e.selected() = true;
                }
                mesh.updateBuffers(
                    {vcl::MeshRenderInfo::Buffers::EDGE_SELECTION});

                auto settings = mesh.renderSettings();
                settings.setPoints(vcl::MeshRenderInfo::Points::VISIBLE, false);
                settings.setEdges(vcl::MeshRenderInfo::Edges::VISIBLE, true);
                settings.setEdges(vcl::MeshRenderInfo::Edges::COLOR_USER);
                settings.setEdges(vcl::MeshRenderInfo::Edges::SELECTION);
                settings.setEdgesWidth(4);
                mesh.setRenderSettings(settings);

                mv.pushDrawableObject(std::move(mesh));
            },
            0.f,
            150.f);
    }
}

// With these counts, most buffers are not a multiple of 16 bytes: DirectX would
// cut the last lines if the shaders read them as vec4. Each line covers more
// pixels than the test tolerates.
TEST_CASE("Lines Small Counts")
{
    SECTION("1, 2 and 5 lines")
    {
        runRenderTest(
            TEST_NAME, "small_counts", [](vcl::HeadlessMeshViewer& mv) {
                using Lines = vcl::DrawableLines;

                const std::vector<vcl::Color> colors = {
                    vcl::Color::Red,
                    vcl::Color::Green,
                    vcl::Color::Blue,
                    vcl::Color::Yellow,
                    vcl::Color::Cyan};

                for (double y = 0; vcl::uint n : {1, 2, 5}) {
                    // two vertices per line
                    std::vector<vcl::Point3d> left, right;
                    std::vector<vcl::Point3d> vertNormals, lineNormals;
                    std::vector<vcl::Color>   vertColors;
                    for (vcl::uint i = 0; i < n; ++i, y += 1.0) {
                        const auto normal =
                            vcl::Point3d(0.0, double(i), 2.0).normalized();

                        left.push_back({0.0, y, 0.0});
                        left.push_back({5.0, y, 0.0});
                        right.push_back({6.0, y, 0.0});
                        right.push_back({11.0, y, 0.0});
                        vertNormals.push_back(vcl::Point3d(0.0, 0.0, 1.0));
                        vertNormals.push_back(normal);
                        lineNormals.push_back(normal);
                        vertColors.push_back(vcl::Color::White);
                        vertColors.push_back(colors[i]);
                    }

                    Lines perVertex;
                    perVertex.setVertices(left);
                    perVertex.setVertexNormals(vertNormals);
                    perVertex.setVertexColors(vertColors);
                    perVertex.setShading(Lines::Shading::PER_VERTEX);
                    perVertex.setColorSetting(Lines::ColorSetting::PER_VERTEX);
                    perVertex.setWidth(50.0f);
                    mv.pushDrawableObject(std::move(perVertex));

                    Lines perLine;
                    perLine.setVertices(right);
                    perLine.setLineNormals(lineNormals);
                    perLine.setLineColors(colors | std::views::take(n));
                    perLine.setShading(Lines::Shading::PER_LINE);
                    perLine.setColorSetting(Lines::ColorSetting::PER_LINE);
                    perLine.setWidth(50.0f);
                    mv.pushDrawableObject(std::move(perLine));
                }
            });
    }

    SECTION("5 edges of a mesh")
    {
        runRenderTest(
            TEST_NAME, "small_counts_mesh", [](vcl::HeadlessMeshViewer& mv) {
                vcl::EdgeMesh em;
                em.enableEdgeNormal();
                for (vcl::uint i = 0; i < 5; ++i) {
                    const vcl::uint v = em.addVertices(
                        vcl::Point3d(0.0, i, 0.0), vcl::Point3d(5.0, i, 0.0));
                    em.edge(em.addEdge(v, v + 1)).normal() =
                        vcl::Point3d(0.0, i, 2.0).normalized();
                }

                auto mesh     = vcl::makeDrawable(std::move(em));
                auto settings = mesh.renderSettings();
                settings.setPoints(vcl::MeshRenderInfo::Points::VISIBLE, false);
                settings.setEdges(vcl::MeshRenderInfo::Edges::VISIBLE, true);
                settings.setEdges(vcl::MeshRenderInfo::Edges::SHADING_FLAT);
                settings.setEdges(vcl::MeshRenderInfo::Edges::COLOR_USER);
                settings.setEdgesUserColor(vcl::Color::Yellow);
                settings.setEdgesWidth(50);
                mesh.setRenderSettings(settings);

                mv.pushDrawableObject(std::move(mesh));
            });
    }
}
