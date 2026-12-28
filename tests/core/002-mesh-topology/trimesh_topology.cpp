// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include <vclib/algorithms/mesh/face_topology.h>
#include <vclib/algorithms/mesh/update/normal.h>
#include <vclib/algorithms/mesh/update/topology.h>
#include <vclib/io/mesh/load_mesh.h>
#include <vclib/meshes/poly_mesh.h>
#include <vclib/meshes/tri_mesh.h>

#include <catch2/catch_template_test_macros.hpp>
#include <catch2/catch_test_macros.hpp>

#include <sstream>

TEMPLATE_TEST_CASE(
    "TriMesh Topology",
    "",
    vcl::TriMesh,
    vcl::TriMeshf,
    vcl::TriMesh64,
    vcl::TriMesh64f)
{
    using TriMesh = TestType;

    TriMesh tm =
        vcl::loadMesh<TriMesh>(VCLIB_EXAMPLE_MESHES_PATH "/cube_tri.ply");

    THEN("The mesh has 8 vertices, 12 triangles")
    {
        REQUIRE(tm.vertexCount() == 8);
        REQUIRE(tm.faceCount() == 12);
    }

    THEN("Test Face Vertices")
    {
        REQUIRE(tm.face(0).vertexCount() == 3);
        REQUIRE(tm.face(0).vertex(0) == tm.vertex(2));
        REQUIRE(tm.face(0).vertex(1) == tm.vertex(1));
        REQUIRE(tm.face(0).vertex(2) == tm.vertex(0));

        REQUIRE(tm.face(1).vertexCount() == 3);
        REQUIRE(tm.face(1).vertex(0) == tm.vertex(1));
        REQUIRE(tm.face(1).vertex(1) == tm.vertex(2));
        REQUIRE(tm.face(1).vertex(2) == tm.vertex(3));

        REQUIRE(tm.face(2).vertexCount() == 3);
        REQUIRE(tm.face(2).vertex(0) == tm.vertex(4));
        REQUIRE(tm.face(2).vertex(1) == tm.vertex(2));
        REQUIRE(tm.face(2).vertex(2) == tm.vertex(0));

        REQUIRE(tm.face(3).vertexCount() == 3);
        REQUIRE(tm.face(3).vertex(0) == tm.vertex(2));
        REQUIRE(tm.face(3).vertex(1) == tm.vertex(4));
        REQUIRE(tm.face(3).vertex(2) == tm.vertex(6));

        REQUIRE(tm.face(4).vertexCount() == 3);
        REQUIRE(tm.face(4).vertex(0) == tm.vertex(1));
        REQUIRE(tm.face(4).vertex(1) == tm.vertex(4));
        REQUIRE(tm.face(4).vertex(2) == tm.vertex(0));

        REQUIRE(tm.face(5).vertexCount() == 3);
        REQUIRE(tm.face(5).vertex(0) == tm.vertex(4));
        REQUIRE(tm.face(5).vertex(1) == tm.vertex(1));
        REQUIRE(tm.face(5).vertex(2) == tm.vertex(5));

        REQUIRE(tm.face(6).vertexCount() == 3);
        REQUIRE(tm.face(6).vertex(0) == tm.vertex(6));
        REQUIRE(tm.face(6).vertex(1) == tm.vertex(5));
        REQUIRE(tm.face(6).vertex(2) == tm.vertex(7));

        REQUIRE(tm.face(7).vertexCount() == 3);
        REQUIRE(tm.face(7).vertex(0) == tm.vertex(5));
        REQUIRE(tm.face(7).vertex(1) == tm.vertex(6));
        REQUIRE(tm.face(7).vertex(2) == tm.vertex(4));

        REQUIRE(tm.face(8).vertexCount() == 3);
        REQUIRE(tm.face(8).vertex(0) == tm.vertex(3));
        REQUIRE(tm.face(8).vertex(1) == tm.vertex(6));
        REQUIRE(tm.face(8).vertex(2) == tm.vertex(7));

        REQUIRE(tm.face(9).vertexCount() == 3);
        REQUIRE(tm.face(9).vertex(0) == tm.vertex(6));
        REQUIRE(tm.face(9).vertex(1) == tm.vertex(3));
        REQUIRE(tm.face(9).vertex(2) == tm.vertex(2));

        REQUIRE(tm.face(10).vertexCount() == 3);
        REQUIRE(tm.face(10).vertex(0) == tm.vertex(5));
        REQUIRE(tm.face(10).vertex(1) == tm.vertex(3));
        REQUIRE(tm.face(10).vertex(2) == tm.vertex(7));

        REQUIRE(tm.face(11).vertexCount() == 3);
        REQUIRE(tm.face(11).vertex(0) == tm.vertex(3));
        REQUIRE(tm.face(11).vertex(1) == tm.vertex(5));
        REQUIRE(tm.face(11).vertex(2) == tm.vertex(1));
    }

    THEN("Test Per Vertex Adjacent Faces")
    {
        tm.enableVertexAdjacentFaces();
        vcl::updateVertexAdjacentFaces(tm);

        REQUIRE(tm.vertex(0).adjFaceCount() == 3);
        REQUIRE(tm.vertex(0).adjFace(0) == tm.face(0));
        REQUIRE(tm.vertex(0).adjFace(1) == tm.face(2));
        REQUIRE(tm.vertex(0).adjFace(2) == tm.face(4));

        REQUIRE(tm.vertex(1).adjFaceCount() == 5);
        REQUIRE(tm.vertex(1).adjFace(0) == tm.face(0));
        REQUIRE(tm.vertex(1).adjFace(1) == tm.face(1));
        REQUIRE(tm.vertex(1).adjFace(2) == tm.face(4));
        REQUIRE(tm.vertex(1).adjFace(3) == tm.face(5));
        REQUIRE(tm.vertex(1).adjFace(4) == tm.face(11));

        REQUIRE(tm.vertex(2).adjFaceCount() == 5);
        REQUIRE(tm.vertex(2).adjFace(0) == tm.face(0));
        REQUIRE(tm.vertex(2).adjFace(1) == tm.face(1));
        REQUIRE(tm.vertex(2).adjFace(2) == tm.face(2));
        REQUIRE(tm.vertex(2).adjFace(3) == tm.face(3));
        REQUIRE(tm.vertex(2).adjFace(4) == tm.face(9));

        REQUIRE(tm.vertex(3).adjFaceCount() == 5);
        REQUIRE(tm.vertex(3).adjFace(0) == tm.face(1));
        REQUIRE(tm.vertex(3).adjFace(1) == tm.face(8));
        REQUIRE(tm.vertex(3).adjFace(2) == tm.face(9));
        REQUIRE(tm.vertex(3).adjFace(3) == tm.face(10));
        REQUIRE(tm.vertex(3).adjFace(4) == tm.face(11));

        REQUIRE(tm.vertex(4).adjFaceCount() == 5);
        REQUIRE(tm.vertex(4).adjFace(0) == tm.face(2));
        REQUIRE(tm.vertex(4).adjFace(1) == tm.face(3));
        REQUIRE(tm.vertex(4).adjFace(2) == tm.face(4));
        REQUIRE(tm.vertex(4).adjFace(3) == tm.face(5));
        REQUIRE(tm.vertex(4).adjFace(4) == tm.face(7));

        REQUIRE(tm.vertex(5).adjFaceCount() == 5);
        REQUIRE(tm.vertex(5).adjFace(0) == tm.face(5));
        REQUIRE(tm.vertex(5).adjFace(1) == tm.face(6));
        REQUIRE(tm.vertex(5).adjFace(2) == tm.face(7));
        REQUIRE(tm.vertex(5).adjFace(3) == tm.face(10));
        REQUIRE(tm.vertex(5).adjFace(4) == tm.face(11));

        REQUIRE(tm.vertex(6).adjFaceCount() == 5);
        REQUIRE(tm.vertex(6).adjFace(0) == tm.face(3));
        REQUIRE(tm.vertex(6).adjFace(1) == tm.face(6));
        REQUIRE(tm.vertex(6).adjFace(2) == tm.face(7));
        REQUIRE(tm.vertex(6).adjFace(3) == tm.face(8));
        REQUIRE(tm.vertex(6).adjFace(4) == tm.face(9));

        REQUIRE(tm.vertex(7).adjFaceCount() == 3);
        REQUIRE(tm.vertex(7).adjFace(0) == tm.face(6));
        REQUIRE(tm.vertex(7).adjFace(1) == tm.face(8));
        REQUIRE(tm.vertex(7).adjFace(2) == tm.face(10));
    }

    THEN("Test Per Vertex Adjacent Vertices")
    {
        tm.enableVertexAdjacentVertices();
        vcl::updateVertexAdjacentVertices(tm);

        REQUIRE(tm.vertex(0).adjVertexCount() == 3);
        REQUIRE(tm.vertex(0).adjVertex(0) == tm.vertex(1));
        REQUIRE(tm.vertex(0).adjVertex(1) == tm.vertex(2));
        REQUIRE(tm.vertex(0).adjVertex(2) == tm.vertex(4));

        REQUIRE(tm.vertex(1).adjVertexCount() == 5);
        REQUIRE(tm.vertex(1).adjVertex(0) == tm.vertex(0));
        REQUIRE(tm.vertex(1).adjVertex(1) == tm.vertex(2));
        REQUIRE(tm.vertex(1).adjVertex(2) == tm.vertex(3));
        REQUIRE(tm.vertex(1).adjVertex(3) == tm.vertex(4));
        REQUIRE(tm.vertex(1).adjVertex(4) == tm.vertex(5));

        REQUIRE(tm.vertex(2).adjVertexCount() == 5);
        REQUIRE(tm.vertex(2).adjVertex(0) == tm.vertex(0));
        REQUIRE(tm.vertex(2).adjVertex(1) == tm.vertex(1));
        REQUIRE(tm.vertex(2).adjVertex(2) == tm.vertex(3));
        REQUIRE(tm.vertex(2).adjVertex(3) == tm.vertex(4));
        REQUIRE(tm.vertex(2).adjVertex(4) == tm.vertex(6));

        REQUIRE(tm.vertex(3).adjVertexCount() == 5);
        REQUIRE(tm.vertex(3).adjVertex(0) == tm.vertex(1));
        REQUIRE(tm.vertex(3).adjVertex(1) == tm.vertex(2));
        REQUIRE(tm.vertex(3).adjVertex(2) == tm.vertex(5));
        REQUIRE(tm.vertex(3).adjVertex(3) == tm.vertex(6));
        REQUIRE(tm.vertex(3).adjVertex(4) == tm.vertex(7));

        REQUIRE(tm.vertex(4).adjVertexCount() == 5);
        REQUIRE(tm.vertex(4).adjVertex(0) == tm.vertex(0));
        REQUIRE(tm.vertex(4).adjVertex(1) == tm.vertex(1));
        REQUIRE(tm.vertex(4).adjVertex(2) == tm.vertex(2));
        REQUIRE(tm.vertex(4).adjVertex(3) == tm.vertex(5));
        REQUIRE(tm.vertex(4).adjVertex(4) == tm.vertex(6));

        REQUIRE(tm.vertex(5).adjVertexCount() == 5);
        REQUIRE(tm.vertex(5).adjVertex(0) == tm.vertex(1));
        REQUIRE(tm.vertex(5).adjVertex(1) == tm.vertex(3));
        REQUIRE(tm.vertex(5).adjVertex(2) == tm.vertex(4));
        REQUIRE(tm.vertex(5).adjVertex(3) == tm.vertex(6));
        REQUIRE(tm.vertex(5).adjVertex(4) == tm.vertex(7));

        REQUIRE(tm.vertex(6).adjVertexCount() == 5);
        REQUIRE(tm.vertex(6).adjVertex(0) == tm.vertex(2));
        REQUIRE(tm.vertex(6).adjVertex(1) == tm.vertex(3));
        REQUIRE(tm.vertex(6).adjVertex(2) == tm.vertex(4));
        REQUIRE(tm.vertex(6).adjVertex(3) == tm.vertex(5));
        REQUIRE(tm.vertex(6).adjVertex(4) == tm.vertex(7));

        REQUIRE(tm.vertex(7).adjVertexCount() == 3);
        REQUIRE(tm.vertex(7).adjVertex(0) == tm.vertex(3));
        REQUIRE(tm.vertex(7).adjVertex(1) == tm.vertex(5));
        REQUIRE(tm.vertex(7).adjVertex(2) == tm.vertex(6));
    }

    THEN("Test Per Face Adjacent Faces")
    {
        tm.enableFaceAdjacentFaces();
        vcl::updateFaceAdjacentFaces(tm);

        REQUIRE(tm.face(0).adjFaceCount() == 3);
        REQUIRE(tm.face(0).adjFace(0) == tm.face(1));
        REQUIRE(tm.face(0).adjFace(1) == tm.face(4));
        REQUIRE(tm.face(0).adjFace(2) == tm.face(2));

        REQUIRE(tm.face(1).adjFaceCount() == 3);
        REQUIRE(tm.face(1).adjFace(0) == tm.face(0));
        REQUIRE(tm.face(1).adjFace(1) == tm.face(9));
        REQUIRE(tm.face(1).adjFace(2) == tm.face(11));

        REQUIRE(tm.face(2).adjFaceCount() == 3);
        REQUIRE(tm.face(2).adjFace(0) == tm.face(3));
        REQUIRE(tm.face(2).adjFace(1) == tm.face(0));
        REQUIRE(tm.face(2).adjFace(2) == tm.face(4));

        REQUIRE(tm.face(3).adjFaceCount() == 3);
        REQUIRE(tm.face(3).adjFace(0) == tm.face(2));
        REQUIRE(tm.face(3).adjFace(1) == tm.face(7));
        REQUIRE(tm.face(3).adjFace(2) == tm.face(9));

        REQUIRE(tm.face(4).adjFaceCount() == 3);
        REQUIRE(tm.face(4).adjFace(0) == tm.face(5));
        REQUIRE(tm.face(4).adjFace(1) == tm.face(2));
        REQUIRE(tm.face(4).adjFace(2) == tm.face(0));

        REQUIRE(tm.face(5).adjFaceCount() == 3);
        REQUIRE(tm.face(5).adjFace(0) == tm.face(4));
        REQUIRE(tm.face(5).adjFace(1) == tm.face(11));
        REQUIRE(tm.face(5).adjFace(2) == tm.face(7));

        REQUIRE(tm.face(6).adjFaceCount() == 3);
        REQUIRE(tm.face(6).adjFace(0) == tm.face(7));
        REQUIRE(tm.face(6).adjFace(1) == tm.face(10));
        REQUIRE(tm.face(6).adjFace(2) == tm.face(8));

        REQUIRE(tm.face(7).adjFaceCount() == 3);
        REQUIRE(tm.face(7).adjFace(0) == tm.face(6));
        REQUIRE(tm.face(7).adjFace(1) == tm.face(3));
        REQUIRE(tm.face(7).adjFace(2) == tm.face(5));

        REQUIRE(tm.face(8).adjFaceCount() == 3);
        REQUIRE(tm.face(8).adjFace(0) == tm.face(9));
        REQUIRE(tm.face(8).adjFace(1) == tm.face(6));
        REQUIRE(tm.face(8).adjFace(2) == tm.face(10));

        REQUIRE(tm.face(9).adjFaceCount() == 3);
        REQUIRE(tm.face(9).adjFace(0) == tm.face(8));
        REQUIRE(tm.face(9).adjFace(1) == tm.face(1));
        REQUIRE(tm.face(9).adjFace(2) == tm.face(3));

        REQUIRE(tm.face(10).adjFaceCount() == 3);
        REQUIRE(tm.face(10).adjFace(0) == tm.face(11));
        REQUIRE(tm.face(10).adjFace(1) == tm.face(8));
        REQUIRE(tm.face(10).adjFace(2) == tm.face(6));

        REQUIRE(tm.face(11).adjFaceCount() == 3);
        REQUIRE(tm.face(11).adjFace(0) == tm.face(10));
        REQUIRE(tm.face(11).adjFace(1) == tm.face(5));
        REQUIRE(tm.face(11).adjFace(2) == tm.face(1));
    }
}

SCENARIO("Test updateFaceAdjacentFaces on mesh with boundary edges")
{
    GIVEN("A single-triangle mesh with boundary edges")
    {
        vcl::TriMesh tm;
        tm.addVertices(3);
        tm.vertex(0).position() = vcl::Point3d(0, 0, 0);
        tm.vertex(1).position() = vcl::Point3d(1, 0, 0);
        tm.vertex(2).position() = vcl::Point3d(0, 1, 0);

        tm.addFace(0, 1, 2);

        tm.enableFaceAdjacentFaces();
        // Initialize with non-null values to verify they are all set to
        // NULL_INDEX
        tm.face(0).setAdjFace(0, 0);
        tm.face(0).setAdjFace(1, 0);
        tm.face(0).setAdjFace(2, 0);

        vcl::updateFaceAdjacentFaces(tm);

        REQUIRE(tm.face(0).adjFaceIndex(0) == vcl::TriMesh::NULL_INDEX);
        REQUIRE(tm.face(0).adjFaceIndex(1) == vcl::TriMesh::NULL_INDEX);
        REQUIRE(tm.face(0).adjFaceIndex(2) == vcl::TriMesh::NULL_INDEX);
    }

    GIVEN("A two-triangle mesh sharing one edge")
    {
        vcl::TriMesh tm;
        tm.addVertices(4);
        tm.vertex(0).position() = vcl::Point3d(0, 0, 0);
        tm.vertex(1).position() = vcl::Point3d(1, 0, 0);
        tm.vertex(2).position() = vcl::Point3d(1, 1, 0);
        tm.vertex(3).position() = vcl::Point3d(0, 1, 0);

        tm.addFace(0, 1, 2);
        tm.addFace(0, 2, 3);

        tm.enableFaceAdjacentFaces();
        vcl::updateFaceAdjacentFaces(tm);

        // Edge (0, 2) is shared between face 0 (edge index 2) and face 1 (edge
        // index 0)
        REQUIRE(tm.face(0).adjFaceIndex(2) == 1);
        REQUIRE(tm.face(1).adjFaceIndex(0) == 0);

        // All boundary edges (including the last in the sorted list) must be
        // NULL_INDEX
        REQUIRE(tm.face(0).adjFaceIndex(0) == vcl::TriMesh::NULL_INDEX);
        REQUIRE(tm.face(0).adjFaceIndex(1) == vcl::TriMesh::NULL_INDEX);
        REQUIRE(tm.face(1).adjFaceIndex(1) == vcl::TriMesh::NULL_INDEX);
        REQUIRE(tm.face(1).adjFaceIndex(2) == vcl::TriMesh::NULL_INDEX);
    }
}

TEST_CASE("floodFacePatch returns mutable/const vector and visits once")
{
    vcl::TriMesh tm =
        vcl::loadMesh<vcl::TriMesh>(VCLIB_EXAMPLE_MESHES_PATH "/cube_tri.ply");

    // Missing adjacent faces throws
    REQUIRE_THROWS_AS(
        vcl::floodFacePatch(tm.face(0), [](const auto&) { return true; }),
        vcl::MissingComponentException);

    tm.enableFaceAdjacentFaces();
    tm.enableFaceColor();
    vcl::updateFaceAdjacentFaces(tm);
    vcl::updateFaceNormals(tm);

    // Flood all faces on the same cube side (matching face 0 normal)
    const auto       refNormal = tm.face(0).normal();
    std::vector<int> evalCounts(tm.faceCount(), 0);
    auto             selector = [&](const auto& f) {
        evalCounts[f.index()]++;
        return f.normal().dot(refNormal) > 0.99;
    };

    auto patch = vcl::floodFacePatch(tm.face(0), selector);
    static_assert(std::is_same_v<
                  decltype(patch),
                  std::vector<vcl::FaceType<vcl::TriMesh>>>);
    REQUIRE(patch.size() == 2);

    // Every face tested at most once (including rejected boundary neighbors)
    for (int count : evalCounts) {
        REQUIRE(count <= 1);
    }

    // Direct mutation through returned proxies works
    for (auto ff : patch) {
        ff.color() = vcl::Color::Green;
    }
    for (auto ff : patch) {
        REQUIRE(tm.face(ff.index()).color() == vcl::Color::Green);
    }

    // Const face preserves constness
    const vcl::TriMesh& ctm = tm;
    auto constPatch = vcl::floodFacePatch(ctm.face(0), [&](const auto& f) {
        return f.normal().dot(refNormal) > 0.99;
    });
    static_assert(std::is_same_v<
                  decltype(constPatch),
                  std::vector<vcl::ConstFaceType<vcl::TriMesh>>>);
    REQUIRE(constPatch.size() == 2);

    // Rejected seed returns empty vector
    auto emptyPatch =
        vcl::floodFacePatch(tm.face(0), [](const auto&) { return false; });
    REQUIRE(emptyPatch.empty());
}

TEMPLATE_TEST_CASE(
    "Vertex adjacencies SBO boundary (valence <= 8 inline vs > 8 heap)",
    "",
    vcl::TriMesh,
    vcl::TriMeshf,
    vcl::TriMesh64,
    vcl::TriMesh64f,
    vcl::PolyMesh,
    vcl::PolyMeshf,
    vcl::PolyMesh64,
    vcl::PolyMesh64f)
{
    using Mesh      = TestType;
    using IndexType = typename Mesh::IndexType;

    // Closed triangle fan with 12 triangles around hub vertex 0:
    // - vertex 0 has valence 12 (> K=8, spills to heap)
    // - ring vertices 1..12 have valence 3 (<= K=8, stay inline)
    constexpr vcl::uint FAN_SIZE = 12;

    Mesh m;
    m.addVertices(FAN_SIZE + 1);
    for (vcl::uint i = 0; i < FAN_SIZE; ++i) {
        const IndexType v1 = static_cast<IndexType>(1 + i);
        const IndexType v2 = static_cast<IndexType>(1 + ((i + 1) % FAN_SIZE));
        m.addFace(IndexType(0), v1, v2);
    }

    m.enableVertexAdjacentFaces();
    m.enableVertexAdjacentVertices();
    m.enableFaceAdjacentFaces();
    vcl::updateVertexAdjacentFaces(m);
    vcl::updateVertexAdjacentVertices(m);
    vcl::updateFaceAdjacentFaces(m);

    // Hub vertex 0 (spilled > 8)
    REQUIRE(m.vertex(0).adjFaceCount() == FAN_SIZE);
    REQUIRE(m.vertex(0).adjVertexCount() == FAN_SIZE);
    for (vcl::uint i = 0; i < FAN_SIZE; ++i) {
        REQUIRE(m.vertex(0).containsAdjFace(static_cast<IndexType>(i)));
        REQUIRE(
            m.vertex(0).indexOfAdjFace(static_cast<IndexType>(i)) !=
            vcl::UINT_NULL);
        REQUIRE(m.vertex(0).containsAdjVertex(static_cast<IndexType>(1 + i)));
        REQUIRE(
            m.vertex(0).indexOfAdjVertex(static_cast<IndexType>(1 + i)) !=
            vcl::UINT_NULL);
    }
    REQUIRE(!m.vertex(0).containsAdjVertex(IndexType(0)));
    REQUIRE(m.vertex(0).indexOfAdjVertex(IndexType(0)) == vcl::UINT_NULL);

    // Ring vertices 1..12 (inline <= 8)
    for (vcl::uint i = 1; i <= FAN_SIZE; ++i) {
        REQUIRE(m.vertex(i).adjFaceCount() == 2);
        REQUIRE(m.vertex(i).adjVertexCount() == 3);
        REQUIRE(m.vertex(i).containsAdjVertex(IndexType(0)));
    }

    // Delete 2 triangles + 1 isolated ring vertex, compact (remaps deleted
    // entries to NULL_INDEX), then recompute adjacencies and verify hub still
    // has valence > 8 while ring vertices stay inline (<= 8).
    m.deleteFace(0);
    m.deleteFace(1);
    m.deleteVertex(2);
    m.compact();

    REQUIRE(m.vertexCount() == FAN_SIZE);
    REQUIRE(m.faceCount() == FAN_SIZE - 2);
    REQUIRE(m.vertex(0).adjFaceCount() == FAN_SIZE);
    REQUIRE(m.vertex(0).adjFaceIndex(0) == Mesh::NULL_INDEX);
    REQUIRE(m.vertex(0).adjFaceIndex(1) == Mesh::NULL_INDEX);
    REQUIRE(m.vertex(0).adjVertexCount() == FAN_SIZE);
    REQUIRE(m.vertex(0).containsAdjVertex(Mesh::NULL_INDEX));

    vcl::updateVertexAdjacentFaces(m);
    vcl::updateVertexAdjacentVertices(m);
    REQUIRE(m.vertex(0).adjFaceCount() == FAN_SIZE - 2);
    REQUIRE(m.vertex(0).adjVertexCount() == FAN_SIZE - 1);

    // Binary serialization round-trip preserves both heap and inline
    // adjacencies
    std::stringstream ss;
    vcl::serialize(ss, m);
    Mesh loaded;
    vcl::deserialize(ss, loaded);

    REQUIRE(loaded.vertexCount() == m.vertexCount());
    REQUIRE(loaded.faceCount() == m.faceCount());
    REQUIRE(loaded.vertex(0).adjFaceCount() == FAN_SIZE - 2);
    REQUIRE(loaded.vertex(0).adjVertexCount() == FAN_SIZE - 1);
    for (IndexType vi = 0; vi < m.vertexCount(); ++vi) {
        const auto vOrig = m.vertex(vi);
        const auto vLoad = loaded.vertex(vi);
        REQUIRE(vLoad.adjFaceCount() == vOrig.adjFaceCount());
        REQUIRE(vLoad.adjVertexCount() == vOrig.adjVertexCount());
        for (vcl::uint k = 0; k < vOrig.adjFaceCount(); ++k) {
            REQUIRE(vLoad.adjFaceIndex(k) == vOrig.adjFaceIndex(k));
        }
        for (vcl::uint k = 0; k < vOrig.adjVertexCount(); ++k) {
            REQUIRE(vLoad.adjVertexIndex(k) == vOrig.adjVertexIndex(k));
        }
    }
}
