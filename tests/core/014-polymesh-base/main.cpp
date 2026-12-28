// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include <vclib/meshes.h>

#include <catch2/catch_template_test_macros.hpp>
#include <catch2/catch_test_macros.hpp>

#include <sstream>
#include <vector>

TEMPLATE_TEST_CASE(
    "PolyMesh Usage - An empty PolyMesh",
    "",
    vcl::PolyMesh,
    vcl::PolyMeshf,
    vcl::PolyMesh64,
    vcl::PolyMesh64f)
{
    using PolyMesh = TestType;

    using PolyMeshPoint = vcl::PositionType<PolyMesh>;
    PolyMesh m;

    THEN("The size for each container start at 0")
    {
        REQUIRE(m.vertexCount() == 0);
        REQUIRE(m.faceCount() == 0);
    }

    THEN("The optional components are all disabled")
    {
        REQUIRE(m.isVertexQualityAvailable() == false);
        REQUIRE(m.isVertexColorAvailable() == false);
        REQUIRE(m.isVertexAdjacentFacesAvailable() == false);
        REQUIRE(m.isVertexAdjacentVerticesAvailable() == false);
        REQUIRE(m.isVertexPrincipalCurvatureAvailable() == false);
        REQUIRE(m.isVertexTexCoordAvailable() == false);
        REQUIRE(m.vertexCustomComponentNames().size() == 0);
        REQUIRE(m.isFaceQualityAvailable() == false);
        REQUIRE(m.isFaceColorAvailable() == false);
        REQUIRE(m.isFaceAdjacentFacesAvailable() == false);
        REQUIRE(m.isFaceWedgeTexCoordsAvailable() == false);
        REQUIRE(m.faceCustomComponentNames().size() == 0);
    }

    WHEN("Enabling and disabling all the per vertex optional components")
    {
        m.enableAllVertexOptionalComponents();

        REQUIRE(m.isVertexQualityAvailable() == true);
        REQUIRE(m.isVertexColorAvailable() == true);
        REQUIRE(m.isVertexAdjacentFacesAvailable() == true);
        REQUIRE(m.isVertexAdjacentVerticesAvailable() == true);
        REQUIRE(m.isVertexPrincipalCurvatureAvailable() == true);
        REQUIRE(m.isVertexTexCoordAvailable() == true);

        m.disableAllVertexOptionalComponents();

        REQUIRE(m.isVertexQualityAvailable() == false);
        REQUIRE(m.isVertexColorAvailable() == false);
        REQUIRE(m.isVertexAdjacentFacesAvailable() == false);
        REQUIRE(m.isVertexAdjacentVerticesAvailable() == false);
        REQUIRE(m.isVertexPrincipalCurvatureAvailable() == false);
        REQUIRE(m.isVertexTexCoordAvailable() == false);
    }

    WHEN("Adding and removing vertices")
    {
        unsigned int vi0 = m.addVertex();

        REQUIRE(m.vertexCount() == 1);
        REQUIRE(m.faceCount() == 0);
        REQUIRE(m.vertex(0).position() == PolyMeshPoint(0, 0, 0));
        REQUIRE(m.vertex(vi0) == m.vertex(0));

        unsigned int vi1 = m.addVertex();

        REQUIRE(m.vertexCount() == 2);
        REQUIRE(m.vertex(1).position() == PolyMeshPoint(0, 0, 0));
        REQUIRE(m.vertex(vi0) == m.vertex(0));
        REQUIRE(m.vertex(vi1) == m.vertex(1));

        unsigned int vi2 = m.addVertices(5);
        REQUIRE(m.vertexCount() == 7);
        REQUIRE(m.vertex(vi0) == m.vertex(0));
        REQUIRE(m.vertex(vi1) == m.vertex(1));
        REQUIRE(m.vertex(vi2) == m.vertex(2));
    }

    WHEN("Adding and removing vertices and faces")
    {
        REQUIRE(m.vertexCount() == 0);
        REQUIRE(m.faceCount() == 0);
        m.addVertices(4);
        REQUIRE(m.vertexCount() == 4);
        unsigned int fi0 = m.addFace();
        REQUIRE(m.faceCount() == 1);
        REQUIRE(m.face(fi0) == m.face(0));
        m.addFace(0, 1, 2);
        m.face(1).edgeSelected(0) = true;
        m.face(1).edgeSelected(2) = true;
        REQUIRE(m.faceCount() == 2);
        REQUIRE(m.face(1).vertexIndex(0) == 0);
        REQUIRE(m.face(1).vertexIndex(1) == 1);
        REQUIRE(m.face(1).vertexIndex(2) == 2);
        REQUIRE(m.face(1).vertex(0) == m.vertex(0));
        REQUIRE(m.face(1).vertex(1) == m.vertex(1));
        REQUIRE(m.face(1).vertex(2) == m.vertex(2));
        REQUIRE(m.face(1).vertexMod(0) == m.vertex(0));
        REQUIRE(m.face(1).vertexMod(-1) == m.vertex(2));
        REQUIRE(m.face(1).vertexMod(5) == m.vertex(2));
        REQUIRE(m.face(1).vertexMod(-5) == m.vertex(1));
        REQUIRE(m.face(1).vertexIndexMod(0) == 0);
        REQUIRE(m.face(1).vertexIndexMod(-1) == 2);
        REQUIRE(m.face(1).vertexIndexMod(5) == 2);
        REQUIRE(m.face(1).vertexIndexMod(-5) == 1);
        m.face(1).edgeSelected(0) = true;
        m.face(1).edgeSelected(2) = true;
        REQUIRE(m.face(1).edgeSelected(0) == true);
        REQUIRE(m.face(1).edgeSelected(1) == false);
        REQUIRE(m.face(1).edgeSelected(2) == true);
        m.face(1).pushVertex(m.vertex(3));
        REQUIRE(m.face(1).vertexCount() == 4);
        REQUIRE(m.face(1).vertex(3) == m.vertex(3));
        REQUIRE(m.face(1).vertexIndex(3) == 3);
        REQUIRE(m.face(1).edgeSelected(0) == true);
        REQUIRE(m.face(1).edgeSelected(1) == false);
        REQUIRE(m.face(1).edgeSelected(2) == true);
        REQUIRE(m.face(1).edgeSelected(3) == false);
        m.face(1).insertVertex(2, m.vertex(2));
        REQUIRE(m.face(1).vertexCount() == 5);
        REQUIRE(m.face(1).vertexIndex(0) == 0);
        REQUIRE(m.face(1).vertexIndex(1) == 1);
        REQUIRE(m.face(1).vertexIndex(2) == 2);
        REQUIRE(m.face(1).vertexIndex(3) == 2);
        REQUIRE(m.face(1).vertexIndex(4) == 3);
        REQUIRE(m.face(1).edgeSelected(0) == true);
        REQUIRE(m.face(1).edgeSelected(1) == false);
        REQUIRE(m.face(1).edgeSelected(2) == false);
        REQUIRE(m.face(1).edgeSelected(3) == true);
        REQUIRE(m.face(1).edgeSelected(4) == false);
        m.face(1).resizeVertices(6);
        REQUIRE(m.face(1).vertexCount() == 6);
        REQUIRE(m.face(1).vertexIndex(0) == 0);
        REQUIRE(m.face(1).vertexIndex(1) == 1);
        REQUIRE(m.face(1).vertexIndex(2) == 2);
        REQUIRE(m.face(1).vertexIndex(3) == 2);
        REQUIRE(m.face(1).vertexIndex(4) == 3);
        REQUIRE(m.face(1).vertex(5) == nullptr);
        REQUIRE(m.face(1).vertexIndex(5) == m.NULL_INDEX);
        m.face(1).eraseVertex(1);
        REQUIRE(m.face(1).vertexCount() == 5);
        REQUIRE(m.face(1).vertexIndex(0) == 0);
        REQUIRE(m.face(1).vertexIndex(1) == 2);
        REQUIRE(m.face(1).vertexIndex(2) == 2);
        REQUIRE(m.face(1).vertexIndex(3) == 3);
        REQUIRE(m.face(1).vertex(4) == nullptr);
        REQUIRE(m.face(1).vertexIndex(4) == m.NULL_INDEX);
        m.face(1).clearVertices();
        REQUIRE(m.face(1).vertexCount() == 0);

        // restore face 1
        m.face(1).pushVertex(m.vertex(0));
        m.face(1).pushVertex(m.vertex(1));
        m.face(1).pushVertex(m.vertex(2));
        REQUIRE(m.face(1).edgeSelected(0) == false);
        REQUIRE(m.face(1).edgeSelected(1) == false);
        REQUIRE(m.face(1).edgeSelected(2) == false);

        // force reallocation of vertex container
        m.addVertices(100);
        REQUIRE(m.vertexCount() == 104);
        REQUIRE(m.vertexContainerSize() == 104);
        REQUIRE(m.face(1).vertexIndex(0) == 0);
        REQUIRE(m.face(1).vertexIndex(1) == 1);
        REQUIRE(m.face(1).vertexIndex(2) == 2);
        REQUIRE(m.face(1).vertex(0) == m.vertex(0));
        REQUIRE(m.face(1).vertex(1) == m.vertex(1));
        REQUIRE(m.face(1).vertex(2) == m.vertex(2));

        m.face(1).setVertex(2, m.vertex(3));
        m.deleteVertex(2);
        REQUIRE(m.vertexCount() == 103);
        REQUIRE(m.vertexContainerSize() == 104);
        REQUIRE(m.face(1).vertexIndex(0) == 0);
        REQUIRE(m.face(1).vertexIndex(1) == 1);
        REQUIRE(m.face(1).vertexIndex(2) == 3);
        REQUIRE(m.face(1).vertex(0) == m.vertex(0));
        REQUIRE(m.face(1).vertex(1) == m.vertex(1));
        REQUIRE(m.face(1).vertex(2) == m.vertex(3));
        m.compactVertices();
        REQUIRE(m.vertexCount() == 103);
        REQUIRE(m.vertexContainerSize() == 103);
        REQUIRE(m.face(1).vertexIndex(0) == 0);
        REQUIRE(m.face(1).vertexIndex(1) == 1);
        REQUIRE(m.face(1).vertexIndex(2) == 2);
        REQUIRE(m.face(1).vertex(0) == m.vertex(0));
        REQUIRE(m.face(1).vertex(1) == m.vertex(1));
        REQUIRE(m.face(1).vertex(2) == m.vertex(2));
    }
}

TEMPLATE_TEST_CASE(
    "PolyMesh SBO inline-to-heap boundary transitions",
    "",
    vcl::PolyMesh,
    vcl::PolyMeshf,
    vcl::PolyMesh64,
    vcl::PolyMesh64f)
{
    using PolyMesh  = TestType;
    using IndexType = typename PolyMesh::IndexType;
    using Scalar    = typename vcl::PositionType<PolyMesh>::ScalarType;

    PolyMesh m;
    m.enableFaceAdjacentFaces();
    m.enableFaceWedgeTexCoords();
    m.addVertices(24);

    // Create faces spanning inline (3, 4), past K=4 (5, 16), and past
    // edgeFlags INLINE_CAPACITY=16 (20).
    const std::vector<vcl::uint> degrees = {3, 4, 5, 16, 20};
    for (vcl::uint d : degrees) {
        IndexType fi = m.addFace();
        auto      f  = m.face(fi);
        f.resizeVertices(d);
        REQUIRE(f.vertexCount() == d);
        REQUIRE(f.edgeCount() == d);
        REQUIRE(f.adjFaceCount() == d);
        REQUIRE(f.wedges().size() == d);

        for (vcl::uint k = 0; k < d; ++k) {
            f.setVertex(k, static_cast<IndexType>(k));
            f.edgeSelected(k) = (k % 2 == 0);
            f.edgeOnBorder(k) = (k % 3 == 0);
            f.setAdjFace(k, fi);
            f.wedge(k).texCoord() = vcl::TexCoord<Scalar>(
                static_cast<Scalar>(fi + k), static_cast<Scalar>(d - k));
        }
    }

    // Grow an inline quad face (face 1) across K=4 and edgeFlags=16 boundaries
    {
        auto f = m.face(1);
        for (vcl::uint k = 4; k < 18; ++k) {
            f.pushVertex(static_cast<IndexType>(k));
            f.edgeSelected(k)     = (k % 2 == 1);
            f.wedge(k).texCoord() = vcl::TexCoord<Scalar>(
                static_cast<Scalar>(k), static_cast<Scalar>(k * 2));
        }
        f.insertVertex(0, static_cast<IndexType>(23));
        f.edgeSelected(0) = true;
        REQUIRE(f.vertexCount() == 19);
        REQUIRE(f.edgeCount() == 19);
        REQUIRE(f.adjFaceCount() == 19);
        REQUIRE(f.wedges().size() == 19);
        REQUIRE(f.vertexIndex(0) == 23);
        REQUIRE(f.vertexIndex(1) == 0);
        REQUIRE(f.edgeSelected(0) == true);
        REQUIRE(f.edgeSelected(1) == true);  // old edge 0
        REQUIRE(f.edgeSelected(2) == false); // old edge 1
        REQUIRE(f.wedge(1).texCoord() == vcl::TexCoord<Scalar>(1, 4));
    }

    // Shrink the 20-gon face (face 4) back below K=4
    {
        auto f = m.face(4);
        f.eraseVertex(19);
        f.resizeVertices(3);
        REQUIRE(f.vertexCount() == 3);
        REQUIRE(f.edgeCount() == 3);
        REQUIRE(f.adjFaceCount() == 3);
        REQUIRE(f.wedges().size() == 3);
        for (vcl::uint k = 0; k < 3; ++k) {
            REQUIRE(f.vertexIndex(k) == k);
            REQUIRE(f.edgeSelected(k) == (k % 2 == 0));
            REQUIRE(f.edgeOnBorder(k) == (k % 3 == 0));
            REQUIRE(
                f.wedge(k).texCoord() ==
                vcl::TexCoord<Scalar>(
                    static_cast<Scalar>(4 + k), static_cast<Scalar>(20 - k)));
        }
    }

    // Delete an inline face (0) and a heap face (2), then compact
    m.deleteFace(0);
    m.deleteFace(2);
    m.compactFaces();
    REQUIRE(m.faceCount() == 3);
    REQUIRE(m.face(0).vertexCount() == 19); // old face 1
    REQUIRE(m.face(1).vertexCount() == 16); // old face 3
    REQUIRE(m.face(2).vertexCount() == 3);  // old face 4

    // Append another PolyMesh (without FaceWedgeTexCoords enabled) containing
    // both an inline triangle and a 20-gon, verifying TTVC resize + shift
    PolyMesh other;
    other.addVertices(20);
    {
        IndexType fTri                   = other.addFace(0, 1, 2);
        other.face(fTri).edgeSelected(1) = true;
        IndexType fBig                   = other.addFace();
        other.face(fBig).resizeVertices(20);
        for (vcl::uint k = 0; k < 20; ++k) {
            other.face(fBig).setVertex(k, static_cast<IndexType>(k));
            other.face(fBig).edgeOnBorder(k) = (k % 4 == 0);
        }
    }
    m.append(other);
    REQUIRE(m.faceCount() == 5);
    REQUIRE(m.face(3).vertexCount() == 3);
    REQUIRE(m.face(3).vertexIndex(0) == 24);
    REQUIRE(m.face(3).edgeSelected(1) == true);
    REQUIRE(m.face(3).wedges().size() == 3);
    REQUIRE(m.face(4).vertexCount() == 20);
    REQUIRE(m.face(4).vertexIndex(19) == 43);
    REQUIRE(m.face(4).edgeOnBorder(16) == true);
    REQUIRE(m.face(4).wedges().size() == 20);
    REQUIRE(m.face(4).adjFaceCount() == 20);

    // Binary serialization round-trip of mixed inline and heap faces
    std::stringstream ss;
    vcl::serialize(ss, m);
    PolyMesh loaded;
    vcl::deserialize(ss, loaded);

    REQUIRE(loaded.vertexCount() == m.vertexCount());
    REQUIRE(loaded.faceCount() == m.faceCount());
    for (IndexType fi = 0; fi < m.faceCount(); ++fi) {
        const auto fOrig = m.face(fi);
        const auto fLoad = loaded.face(fi);
        REQUIRE(fLoad.vertexCount() == fOrig.vertexCount());
        REQUIRE(fLoad.edgeCount() == fOrig.edgeCount());
        REQUIRE(fLoad.adjFaceCount() == fOrig.adjFaceCount());
        REQUIRE(fLoad.wedges().size() == fOrig.wedges().size());
        for (vcl::uint k = 0; k < fOrig.vertexCount(); ++k) {
            REQUIRE(fLoad.vertexIndex(k) == fOrig.vertexIndex(k));
            REQUIRE(fLoad.edgeSelected(k) == fOrig.edgeSelected(k));
            REQUIRE(fLoad.edgeOnBorder(k) == fOrig.edgeOnBorder(k));
            REQUIRE(fLoad.adjFaceIndex(k) == fOrig.adjFaceIndex(k));
            REQUIRE(fLoad.wedge(k).texCoord() == fOrig.wedge(k).texCoord());
        }
    }
}
