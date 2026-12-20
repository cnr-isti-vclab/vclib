// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include "helpers.h"

#include <vclib/algorithms/mesh/import_export/export_buffer.h>

#include <catch2/catch_template_test_macros.hpp>
#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <cstdint>
#include <vector>

namespace {

template<typename TriMeshType>
TriMeshType makeTestTriMesh()
{
    using ScalarType = vcl::ScalarType<TriMeshType>;
    using PointType  = vcl::Point3<ScalarType>;

    TriMeshType m;
    m.addVertices(6);
    for (vcl::uint i = 0; i < 6; ++i) {
        ScalarType s           = static_cast<ScalarType>(i);
        m.vertex(i).position() = PointType(s + 0.25, s * 2.0 + 0.5, s * 3.0);
        m.vertex(i).normal()   = PointType(s + 1.0, 2.0, -3.0);
    }

    // Vertex 1 is intentionally unused by faces so we can test deleting it
    // cleanly while keeping all surviving face vertex indices valid.
    m.addFace(0, 2, 3);
    m.addFace(2, 4, 5);
    m.addFace(0, 3, 4);

    for (vcl::uint i = 0; i < 3; ++i) {
        ScalarType s       = static_cast<ScalarType>(i + 1);
        m.face(i).normal() = PointType(0.0, s * 3.0, s * 4.0);
    }

    m.enableVertexColor();
    m.enableFaceColor();
    m.enableVertexQuality();
    m.enableFaceQuality();
    m.enableVertexTexCoord();
    m.enableVertexTangent();
    m.enableVertexMaterialIndex();
    m.enableFaceMaterialIndex();

    for (vcl::uint i = 0; i < 6; ++i) {
        m.vertex(i).color() = vcl::Color(
            static_cast<uint8_t>(10 + i * 30),
            static_cast<uint8_t>(20 + i * 25),
            static_cast<uint8_t>(30 + i * 20),
            static_cast<uint8_t>(200 + i * 5));
        m.vertex(i).quality() = static_cast<ScalarType>(i * 1.5 - 2.0);
        m.vertex(i).texCoord() =
            vcl::TexCoord<ScalarType>(i * 0.1, 1.0 - i * 0.15);
        m.vertex(i).tangent()            = PointType(i + 1.0, -i * 0.5, 0.25);
        m.vertex(i).tangentRightHanded() = (i % 2 == 0);
        m.vertex(i).materialIndex() =
            (i == 2) ? vcl::USHORT_NULL : static_cast<vcl::ushort>(i + 3);
    }

    m.face(0).color()         = vcl::Color(11, 22, 33, 255);
    m.face(1).color()         = vcl::Color(44, 55, 66, 128);
    m.face(2).color()         = vcl::Color(77, 88, 99, 64);
    m.face(0).quality()       = static_cast<ScalarType>(3.25);
    m.face(1).quality()       = static_cast<ScalarType>(-7.5);
    m.face(2).quality()       = static_cast<ScalarType>(12.75);
    m.face(0).materialIndex() = 1;
    m.face(1).materialIndex() = vcl::USHORT_NULL;
    m.face(2).materialIndex() = 7;

    return m;
}

template<typename EdgeMeshType>
EdgeMeshType makeTestEdgeMesh()
{
    using ScalarType = vcl::ScalarType<EdgeMeshType>;
    using PointType  = vcl::Point3<ScalarType>;

    EdgeMeshType m;
    m.addVertices(5);
    for (vcl::uint i = 0; i < 5; ++i) {
        ScalarType s           = static_cast<ScalarType>(i);
        m.vertex(i).position() = PointType(s, s + 1.0, s + 2.0);
    }

    // Vertex 1 is intentionally unused by edges for clean non-compact tests.
    m.addEdge(0, 2);
    m.addEdge(2, 3);
    m.addEdge(3, 4);

    m.enableEdgeNormal();
    m.enableEdgeColor();
    m.enableEdgeQuality();

    for (vcl::uint i = 0; i < 3; ++i) {
        ScalarType s        = static_cast<ScalarType>(i + 1);
        m.edge(i).normal()  = PointType(s * 3.0, s * 4.0, 0.0);
        m.edge(i).color()   = vcl::Color(15 + i * 40, 35 + i * 30, 55, 250);
        m.edge(i).quality() = static_cast<ScalarType>(i * 2.5 - 1.0);
    }

    return m;
}

} // namespace

TEMPLATE_TEST_CASE(
    "Export Buffer Fast Paths - Positions, Sizes, Indices",
    "[export][buffer][fast_path]",
    Meshes,
    Meshesf,
    Meshes64,
    Meshes64f)
{
    using TriMesh    = std::tuple_element_t<0, TestType>;
    using PolyMesh   = std::tuple_element_t<1, TestType>;
    using EdgeMesh   = std::tuple_element_t<2, TestType>;
    using ScalarType = vcl::ScalarType<TriMesh>;
    using IndexType  = vcl::IndexType<TriMesh>;
    using AltScalar =
        std::conditional_t<std::is_same_v<ScalarType, double>, float, double>;

    TriMesh tm = makeTestTriMesh<TriMesh>();

    SECTION("vertexPositionsToBuffer - compact, cross-type, padded, empty")
    {
        // Compact ROW_MAJOR same scalar (memcpy path)
        std::vector<ScalarType> sameRow(tm.vertexCount() * 3);
        vcl::vertexPositionsToBuffer(tm, sameRow.data());
        for (vcl::uint i = 0; i < tm.vertexCount(); ++i) {
            const auto& p = tm.vertex(i).position();
            REQUIRE(sameRow[i * 3 + 0] == p.x());
            REQUIRE(sameRow[i * 3 + 1] == p.y());
            REQUIRE(sameRow[i * 3 + 2] == p.z());
        }

        // Compact ROW_MAJOR cross scalar (SIMD cast path)
        std::vector<AltScalar> altRow(tm.vertexCount() * 3);
        vcl::vertexPositionsToBuffer(tm, altRow.data());
        for (vcl::uint i = 0; i < tm.vertexCount(); ++i) {
            const auto& p = tm.vertex(i).position();
            REQUIRE(altRow[i * 3 + 0] == static_cast<AltScalar>(p.x()));
            REQUIRE(altRow[i * 3 + 1] == static_cast<AltScalar>(p.y()));
            REQUIRE(altRow[i * 3 + 2] == static_cast<AltScalar>(p.z()));
        }

        // Compact COLUMN_MAJOR with padded numRows
        const IndexType         paddedRows = tm.vertexCount() + 2;
        std::vector<ScalarType> colBuf(paddedRows * 3, ScalarType(-99));
        vcl::vertexPositionsToBuffer(
            tm,
            colBuf.data(),
            vcl::MatrixStorageType::COLUMN_MAJOR,
            paddedRows);
        for (vcl::uint i = 0; i < tm.vertexCount(); ++i) {
            const auto& p = tm.vertex(i).position();
            REQUIRE(colBuf[0 * paddedRows + i] == p.x());
            REQUIRE(colBuf[1 * paddedRows + i] == p.y());
            REQUIRE(colBuf[2 * paddedRows + i] == p.z());
        }
        // Trailing padded rows remain untouched
        for (vcl::uint c = 0; c < 3; ++c) {
            REQUIRE(colBuf[c * paddedRows + tm.vertexCount()] == -99);
            REQUIRE(colBuf[c * paddedRows + tm.vertexCount() + 1] == -99);
        }

        // Non-compact fallback matches compacted mesh
        TriMesh nonCompact = tm;
        nonCompact.deleteVertex(1);
        REQUIRE_FALSE(nonCompact.vertices().isCompact());

        std::vector<ScalarType> ncBuf(nonCompact.vertexCount() * 3);
        vcl::vertexPositionsToBuffer(nonCompact, ncBuf.data());

        TriMesh compacted = nonCompact;
        compacted.compactVertices();
        std::vector<ScalarType> cBuf(compacted.vertexCount() * 3);
        vcl::vertexPositionsToBuffer(compacted, cBuf.data());
        REQUIRE(ncBuf == cBuf);

        // Empty mesh with nullptr buffer does not crash or trigger UB
        TriMesh     emptyMesh;
        ScalarType* nullBuf = nullptr;
        vcl::vertexPositionsToBuffer(emptyMesh, nullBuf);
    }

    SECTION("vertexQuadIndicesToBuffer and faceSizesToBuffer")
    {
        TriMesh nonCompact = tm;
        nonCompact.deleteVertex(1);
        nonCompact.deleteFace(1);

        std::vector<vcl::uint> quads(nonCompact.vertexCount() * 6);
        vcl::vertexQuadIndicesToBuffer(nonCompact, quads.data());
        for (vcl::uint i = 0; i < nonCompact.vertexCount(); ++i) {
            REQUIRE(quads[i * 6 + 0] == i * 4 + 0);
            REQUIRE(quads[i * 6 + 1] == i * 4 + 1);
            REQUIRE(quads[i * 6 + 2] == i * 4 + 2);
            REQUIRE(quads[i * 6 + 3] == i * 4 + 1);
            REQUIRE(quads[i * 6 + 4] == i * 4 + 3);
            REQUIRE(quads[i * 6 + 5] == i * 4 + 2);
        }

        // Static TriMesh (both compact and non-compact)
        std::vector<int> sizes(nonCompact.faceCount(), -1);
        auto             sum = vcl::faceSizesToBuffer(nonCompact, sizes.data());
        REQUIRE(sum == nonCompact.faceCount() * 3);
        for (int s : sizes)
            REQUIRE(s == 3);

        // Polygonal fallback
        PolyMesh pm;
        pm.addVertices(5);
        pm.addFace(0, 1, 2);
        pm.addFace(0, 1, 2, 3);
        pm.addFace(0, 1, 2, 3, 4);
        pm.deleteFace(1);

        std::vector<vcl::uint> polySizes(pm.faceCount());
        auto polySum = vcl::faceSizesToBuffer(pm, polySizes.data());
        REQUIRE(polySum == 8);
        REQUIRE(polySizes == std::vector<vcl::uint> {3, 5});
    }

    SECTION("faceVertexIndicesToBuffer - both overloads and fallbacks")
    {
        // Overload 1: compact same type (memcpy) and int (SIMD cast)
        std::vector<IndexType> flatSame(tm.faceCount() * 3);
        vcl::faceVertexIndicesToBuffer(tm, flatSame.data());

        std::vector<int> flatInt(tm.faceCount() * 3);
        vcl::faceVertexIndicesToBuffer(tm, flatInt.data());

        for (vcl::uint i = 0; i < tm.faceCount(); ++i) {
            for (vcl::uint j = 0; j < 3; ++j) {
                REQUIRE(flatSame[i * 3 + j] == tm.face(i).vertexIndex(j));
                REQUIRE(
                    flatInt[i * 3 + j] ==
                    static_cast<int>(tm.face(i).vertexIndex(j)));
            }
        }

        // Overload 2: largestFaceSize == 3 (ROW_MAJOR & padded COLUMN_MAJOR)
        std::vector<IndexType> rowSame(tm.faceCount() * 3);
        vcl::faceVertexIndicesToBuffer(tm, rowSame.data(), 3u);
        REQUIRE(rowSame == flatSame);

        const IndexType  paddedRows = tm.faceCount() + 2;
        std::vector<int> colInt(paddedRows * 3, -42);
        vcl::faceVertexIndicesToBuffer(
            tm,
            colInt.data(),
            3u,
            vcl::MatrixStorageType::COLUMN_MAJOR,
            true,
            paddedRows);
        for (vcl::uint i = 0; i < tm.faceCount(); ++i) {
            for (vcl::uint j = 0; j < 3; ++j) {
                REQUIRE(
                    colInt[j * paddedRows + i] ==
                    static_cast<int>(tm.face(i).vertexIndex(j)));
            }
        }
        for (vcl::uint j = 0; j < 3; ++j) {
            REQUIRE(colInt[j * paddedRows + tm.faceCount()] == -42);
            REQUIRE(colInt[j * paddedRows + tm.faceCount() + 1] == -42);
        }

        // Overload 2: largestFaceSize == 4 on TriMesh must pad with sentinel
        std::vector<int> lfs4(tm.faceCount() * 4, 0);
        vcl::faceVertexIndicesToBuffer(tm, lfs4.data(), 4u);
        for (vcl::uint i = 0; i < tm.faceCount(); ++i) {
            for (vcl::uint j = 0; j < 3; ++j) {
                REQUIRE(
                    lfs4[i * 4 + j] ==
                    static_cast<int>(tm.face(i).vertexIndex(j)));
            }
            REQUIRE(lfs4[i * 4 + 3] == -1);
        }

        // Deleted vertex: compact indices vs raw indices
        TriMesh delVert = tm;
        delVert.deleteVertex(1);
        REQUIRE_FALSE(delVert.vertices().isCompact());
        REQUIRE(delVert.faces().isCompact());

        // Raw indices (getIndicesAsIfContainerCompact == false) uses fast path
        std::vector<IndexType> rawFlat(delVert.faceCount() * 3);
        vcl::faceVertexIndicesToBuffer(delVert, rawFlat.data(), false);
        REQUIRE(rawFlat == flatSame);

        std::vector<IndexType> rawFixed(delVert.faceCount() * 3);
        vcl::faceVertexIndicesToBuffer(
            delVert,
            rawFixed.data(),
            3u,
            vcl::MatrixStorageType::ROW_MAJOR,
            false);
        REQUIRE(rawFixed == flatSame);

        // Compacted indices (getIndicesAsIfContainerCompact == true):
        // indices >= 2 shift down by 1 (0->0, 2->1, 3->2, 4->3, 5->4)
        std::vector<IndexType> remapped(delVert.faceCount() * 3);
        vcl::faceVertexIndicesToBuffer(delVert, remapped.data(), true);
        REQUIRE(remapped == std::vector<IndexType> {0, 1, 2, 1, 3, 4, 0, 2, 3});

        // Deleted face fallback
        TriMesh delFace = tm;
        delFace.deleteFace(1);
        std::vector<IndexType> dfBuf(delFace.faceCount() * 3);
        vcl::faceVertexIndicesToBuffer(delFace, dfBuf.data(), 3u);
        REQUIRE(dfBuf == std::vector<IndexType> {0, 2, 3, 0, 3, 4});
    }

    SECTION("triangulatedFaceVertexIndicesToBuffer - TriMesh fast path")
    {
        // Compact TriMesh fills trivial indexMap via setTrivial
        vcl::TriPolyIndexBiMap indexMap;
        indexMap.insert(0, 1); // pre-populate non-trivial to ensure overwrite
        std::vector<IndexType> buf(tm.faceCount() * 3);
        vcl::triangulatedFaceVertexIndicesToBuffer(tm, buf.data(), indexMap);

        REQUIRE(indexMap.triangleCount() == tm.faceCount());
        REQUIRE(indexMap.polygonCount() == tm.faceCount());
        REQUIRE(indexMap.isMappingTrivial());
        REQUIRE(buf == std::vector<IndexType> {0, 2, 3, 2, 4, 5, 0, 3, 4});

        // Padded COLUMN_MAJOR with explicit numTriangles
        const IndexType  paddedTris = tm.faceCount() + 2;
        std::vector<int> colBuf(paddedTris * 3, -7);
        vcl::triangulatedFaceVertexIndicesToBuffer(
            tm,
            colBuf.data(),
            vcl::detail::indexMap,
            vcl::MatrixStorageType::COLUMN_MAJOR,
            paddedTris);
        REQUIRE(vcl::detail::indexMap.triangleCount() == 0);
        for (vcl::uint i = 0; i < tm.faceCount(); ++i) {
            for (vcl::uint j = 0; j < 3; ++j) {
                REQUIRE(
                    colBuf[j * paddedTris + i] ==
                    static_cast<int>(tm.face(i).vertexIndex(j)));
            }
        }
        for (vcl::uint j = 0; j < 3; ++j) {
            REQUIRE(colBuf[j * paddedTris + tm.faceCount()] == -7);
        }

        // Non-compact TriMesh produces non-trivial indexMap
        TriMesh delFace = tm;
        delFace.deleteFace(1);
        vcl::TriPolyIndexBiMap ncMap;
        std::vector<IndexType> ncBuf(delFace.faceCount() * 3);
        vcl::triangulatedFaceVertexIndicesToBuffer(
            delFace, ncBuf.data(), ncMap);

        REQUIRE_FALSE(ncMap.isMappingTrivial());
        REQUIRE(ncMap.triangleCount() == 2);
        REQUIRE(ncMap.polygon(0) == 0);
        REQUIRE(ncMap.polygon(1) == 2);
    }

    SECTION("edgeVertexIndicesToBuffer - compact, padded, non-compact")
    {
        EdgeMesh em = makeTestEdgeMesh<EdgeMesh>();

        std::vector<IndexType> rowSame(em.edgeCount() * 2);
        vcl::edgeVertexIndicesToBuffer(em, rowSame.data());
        REQUIRE(rowSame == std::vector<IndexType> {0, 2, 2, 3, 3, 4});

        const IndexType  paddedRows = em.edgeCount() + 1;
        std::vector<int> colInt(paddedRows * 2, -5);
        vcl::edgeVertexIndicesToBuffer(
            em,
            colInt.data(),
            vcl::MatrixStorageType::COLUMN_MAJOR,
            true,
            paddedRows);
        for (vcl::uint i = 0; i < em.edgeCount(); ++i) {
            REQUIRE(
                colInt[0 * paddedRows + i] ==
                static_cast<int>(em.edge(i).vertexIndex(0)));
            REQUIRE(
                colInt[1 * paddedRows + i] ==
                static_cast<int>(em.edge(i).vertexIndex(1)));
        }
        REQUIRE(colInt[0 * paddedRows + em.edgeCount()] == -5);
        REQUIRE(colInt[1 * paddedRows + em.edgeCount()] == -5);

        // Deleted vertex: raw vs compacted indices
        EdgeMesh delVert = em;
        delVert.deleteVertex(1);
        std::vector<IndexType> rawBuf(delVert.edgeCount() * 2);
        vcl::edgeVertexIndicesToBuffer(
            delVert, rawBuf.data(), vcl::MatrixStorageType::ROW_MAJOR, false);
        REQUIRE(rawBuf == rowSame);

        std::vector<IndexType> compBuf(delVert.edgeCount() * 2);
        vcl::edgeVertexIndicesToBuffer(
            delVert, compBuf.data(), vcl::MatrixStorageType::ROW_MAJOR, true);
        REQUIRE(compBuf == std::vector<IndexType> {0, 1, 1, 2, 2, 3});

        // Deleted edge fallback
        EdgeMesh delEdge = em;
        delEdge.deleteEdge(1);
        std::vector<IndexType> deBuf(delEdge.edgeCount() * 2);
        vcl::edgeVertexIndicesToBuffer(delEdge, deBuf.data());
        REQUIRE(deBuf == std::vector<IndexType> {0, 2, 3, 4});
    }
}

TEMPLATE_TEST_CASE(
    "Export Buffer Fast Paths - Normals, Colors, Quality, Tangents, TexCoords, "
    "Materials",
    "[export][buffer][fast_path]",
    Meshes,
    Meshesf,
    Meshes64,
    Meshes64f)
{
    using TriMesh    = std::tuple_element_t<0, TestType>;
    using EdgeMesh   = std::tuple_element_t<2, TestType>;
    using ScalarType = vcl::ScalarType<TriMesh>;
    using IndexType  = vcl::IndexType<TriMesh>;
    using AltScalar =
        std::conditional_t<std::is_same_v<ScalarType, double>, float, double>;

    TriMesh  tm = makeTestTriMesh<TriMesh>();
    EdgeMesh em = makeTestEdgeMesh<EdgeMesh>();

    SECTION("elementNormalsToBuffer and triangulatedFaceNormalsToBuffer")
    {
        // Unnormalized ROW_MAJOR (same scalar memcpy & cross scalar SIMD)
        std::vector<ScalarType> vnSame(tm.vertexCount() * 3);
        vcl::vertexNormalsToBuffer(tm, vnSame.data(), false);
        std::vector<AltScalar> vnAlt(tm.vertexCount() * 3);
        vcl::vertexNormalsToBuffer(tm, vnAlt.data(), false);

        for (vcl::uint i = 0; i < tm.vertexCount(); ++i) {
            const auto& n = tm.vertex(i).normal();
            REQUIRE(vnSame[i * 3 + 0] == n.x());
            REQUIRE(vnSame[i * 3 + 1] == n.y());
            REQUIRE(vnSame[i * 3 + 2] == n.z());
            REQUIRE(vnAlt[i * 3 + 0] == static_cast<AltScalar>(n.x()));
            REQUIRE(vnAlt[i * 3 + 1] == static_cast<AltScalar>(n.y()));
            REQUIRE(vnAlt[i * 3 + 2] == static_cast<AltScalar>(n.z()));
        }

        // Normalized ROW_MAJOR and padded COLUMN_MAJOR
        std::vector<ScalarType> fnNormRow(tm.faceCount() * 3);
        vcl::faceNormalsToBuffer(tm, fnNormRow.data(), true);

        const IndexType         paddedRows = tm.faceCount() + 1;
        std::vector<ScalarType> fnNormCol(paddedRows * 3, ScalarType(-9));
        vcl::faceNormalsToBuffer(
            tm,
            fnNormCol.data(),
            true,
            vcl::MatrixStorageType::COLUMN_MAJOR,
            paddedRows);

        for (vcl::uint i = 0; i < tm.faceCount(); ++i) {
            auto expected = tm.face(i).normal();
            expected.normalize();
            REQUIRE(
                std::abs(fnNormRow[i * 3 + 0] - expected.x()) <
                ScalarType(1e-5));
            REQUIRE(
                std::abs(fnNormRow[i * 3 + 1] - expected.y()) <
                ScalarType(1e-5));
            REQUIRE(
                std::abs(fnNormRow[i * 3 + 2] - expected.z()) <
                ScalarType(1e-5));
            REQUIRE(fnNormCol[0 * paddedRows + i] == fnNormRow[i * 3 + 0]);
            REQUIRE(fnNormCol[1 * paddedRows + i] == fnNormRow[i * 3 + 1]);
            REQUIRE(fnNormCol[2 * paddedRows + i] == fnNormRow[i * 3 + 2]);
        }
        REQUIRE(fnNormCol[0 * paddedRows + tm.faceCount()] == -9);

        // Edge normals fast path
        std::vector<ScalarType> enRow(em.edgeCount() * 3);
        vcl::edgeNormalsToBuffer(em, enRow.data(), false);
        for (vcl::uint i = 0; i < em.edgeCount(); ++i) {
            REQUIRE(enRow[i * 3 + 0] == em.edge(i).normal().x());
            REQUIRE(enRow[i * 3 + 1] == em.edge(i).normal().y());
            REQUIRE(enRow[i * 3 + 2] == em.edge(i).normal().z());
        }

        // triangulatedFaceNormalsToBuffer: trivial vs permuted indexMap
        vcl::TriPolyIndexBiMap trivMap;
        trivMap.setTrivial(tm.faceCount());
        std::vector<ScalarType> tfnTriv(tm.faceCount() * 3);
        vcl::triangulatedFaceNormalsToBuffer(tm, tfnTriv.data(), trivMap);
        for (vcl::uint i = 0; i < tm.faceCount(); ++i) {
            REQUIRE(tfnTriv[i * 3 + 0] == tm.face(i).normal().x());
            REQUIRE(tfnTriv[i * 3 + 1] == tm.face(i).normal().y());
            REQUIRE(tfnTriv[i * 3 + 2] == tm.face(i).normal().z());
        }

        // Permuted indexMap: face 0->tri 2, face 1->tri 0, face 2->tri 1
        vcl::TriPolyIndexBiMap permMap;
        permMap.insert(2, 0);
        permMap.insert(0, 1);
        permMap.insert(1, 2);
        REQUIRE_FALSE(permMap.isMappingTrivial());

        std::vector<ScalarType> tfnPerm(tm.faceCount() * 3);
        vcl::triangulatedFaceNormalsToBuffer(tm, tfnPerm.data(), permMap);
        for (vcl::uint t = 0; t < tm.faceCount(); ++t) {
            const auto& n = tm.face(permMap.polygon(t)).normal();
            REQUIRE(tfnPerm[t * 3 + 0] == n.x());
            REQUIRE(tfnPerm[t * 3 + 1] == n.y());
            REQUIRE(tfnPerm[t * 3 + 2] == n.z());
        }
    }

    SECTION("elementColorsToBuffer and triangulatedFaceColorsToBuffer")
    {
        // RGBA INT_0_255: uint8_t (memcpy) & int (cast)
        std::vector<uint8_t> vcU8(tm.vertexCount() * 4);
        vcl::vertexColorsToBuffer(tm, vcU8.data());
        std::vector<int> vcInt(tm.vertexCount() * 4);
        vcl::vertexColorsToBuffer(tm, vcInt.data());

        // RGBA FLOAT_0_1: ROW_MAJOR & padded COLUMN_MAJOR
        std::vector<float> vcFloatRow(tm.vertexCount() * 4);
        vcl::vertexColorsToBuffer(
            tm,
            vcFloatRow.data(),
            vcl::MatrixStorageType::ROW_MAJOR,
            vcl::Color::Representation::FLOAT_0_1);

        const IndexType     paddedRows = tm.vertexCount() + 1;
        std::vector<double> vcDoubleCol(paddedRows * 4, -1.0);
        vcl::vertexColorsToBuffer(
            tm,
            vcDoubleCol.data(),
            vcl::MatrixStorageType::COLUMN_MAJOR,
            vcl::Color::Representation::FLOAT_0_1,
            paddedRows);

        for (vcl::uint i = 0; i < tm.vertexCount(); ++i) {
            const auto& c = tm.vertex(i).color();
            REQUIRE(vcU8[i * 4 + 0] == c.red());
            REQUIRE(vcU8[i * 4 + 1] == c.green());
            REQUIRE(vcU8[i * 4 + 2] == c.blue());
            REQUIRE(vcU8[i * 4 + 3] == c.alpha());
            REQUIRE(vcInt[i * 4 + 0] == c.red());
            REQUIRE(vcInt[i * 4 + 3] == c.alpha());
            REQUIRE(vcFloatRow[i * 4 + 0] == c.redF());
            REQUIRE(vcFloatRow[i * 4 + 1] == c.greenF());
            REQUIRE(vcFloatRow[i * 4 + 2] == c.blueF());
            REQUIRE(vcFloatRow[i * 4 + 3] == c.alphaF());
            REQUIRE(vcDoubleCol[0 * paddedRows + i] == c.redF());
            REQUIRE(vcDoubleCol[1 * paddedRows + i] == c.greenF());
            REQUIRE(vcDoubleCol[2 * paddedRows + i] == c.blueF());
            REQUIRE(vcDoubleCol[3 * paddedRows + i] == c.alphaF());
        }
        REQUIRE(vcDoubleCol[0 * paddedRows + tm.vertexCount()] == -1.0);

        // Packed 32-bit formats: ABGR (uint32_t memcpy + uint64_t cast),
        // ARGB, RGBA, BGRA
        std::vector<uint32_t> abgr32(tm.vertexCount());
        std::vector<uint64_t> abgr64(tm.vertexCount());
        std::vector<uint32_t> argb32(tm.vertexCount());
        std::vector<uint32_t> rgba32(tm.vertexCount());
        std::vector<uint32_t> bgra32(tm.vertexCount());

        vcl::vertexColorsToBuffer(tm, abgr32.data(), vcl::Color::Format::ABGR);
        vcl::vertexColorsToBuffer(tm, abgr64.data(), vcl::Color::Format::ABGR);
        vcl::vertexColorsToBuffer(tm, argb32.data(), vcl::Color::Format::ARGB);
        vcl::vertexColorsToBuffer(tm, rgba32.data(), vcl::Color::Format::RGBA);
        vcl::vertexColorsToBuffer(tm, bgra32.data(), vcl::Color::Format::BGRA);

        for (vcl::uint i = 0; i < tm.vertexCount(); ++i) {
            const auto& c = tm.vertex(i).color();
            REQUIRE(abgr32[i] == c.abgr());
            REQUIRE(abgr64[i] == c.abgr());
            REQUIRE(argb32[i] == c.argb());
            REQUIRE(rgba32[i] == c.rgba());
            REQUIRE(bgra32[i] == c.bgra());
        }

        // Non-compact fallback for packed ABGR matches compacted mesh
        TriMesh nonCompact = tm;
        nonCompact.deleteVertex(1);
        std::vector<uint32_t> ncAbgr(nonCompact.vertexCount());
        vcl::vertexColorsToBuffer(
            nonCompact, ncAbgr.data(), vcl::Color::Format::ABGR);
        TriMesh compacted = nonCompact;
        compacted.compactVertices();
        std::vector<uint32_t> cAbgr(compacted.vertexCount());
        vcl::vertexColorsToBuffer(
            compacted, cAbgr.data(), vcl::Color::Format::ABGR);
        REQUIRE(ncAbgr == cAbgr);

        // triangulatedFaceColorsToBuffer (both overloads): trivial vs permuted
        vcl::TriPolyIndexBiMap trivMap;
        trivMap.setTrivial(tm.faceCount());
        std::vector<uint8_t>  tfcRgba(tm.faceCount() * 4);
        std::vector<uint32_t> tfcAbgr(tm.faceCount());
        vcl::triangulatedFaceColorsToBuffer(tm, tfcRgba.data(), trivMap);
        vcl::triangulatedFaceColorsToBuffer(
            tm, tfcAbgr.data(), trivMap, vcl::Color::Format::ABGR);
        for (vcl::uint i = 0; i < tm.faceCount(); ++i) {
            const auto& c = tm.face(i).color();
            REQUIRE(tfcRgba[i * 4 + 0] == c.red());
            REQUIRE(tfcRgba[i * 4 + 3] == c.alpha());
            REQUIRE(tfcAbgr[i] == c.abgr());
        }

        vcl::TriPolyIndexBiMap permMap;
        permMap.insert(2, 0);
        permMap.insert(0, 1);
        permMap.insert(1, 2);
        std::vector<uint32_t> tfcPerm(tm.faceCount());
        vcl::triangulatedFaceColorsToBuffer(
            tm, tfcPerm.data(), permMap, vcl::Color::Format::ABGR);
        for (vcl::uint t = 0; t < tm.faceCount(); ++t) {
            REQUIRE(tfcPerm[t] == tm.face(permMap.polygon(t)).color().abgr());
        }
    }

    SECTION(
        "elementQualityToBuffer, vertexTangentsToBuffer, "
        "vertexTexCoordsToBuffer")
    {
        // Quality: same scalar (memcpy), cross scalar, edge, non-compact, empty
        std::vector<ScalarType> vqSame(tm.vertexCount());
        std::vector<AltScalar>  vqAlt(tm.vertexCount());
        vcl::vertexQualityToBuffer(tm, vqSame.data());
        vcl::vertexQualityToBuffer(tm, vqAlt.data());
        for (vcl::uint i = 0; i < tm.vertexCount(); ++i) {
            REQUIRE(vqSame[i] == tm.vertex(i).quality());
            REQUIRE(vqAlt[i] == static_cast<AltScalar>(tm.vertex(i).quality()));
        }

        std::vector<ScalarType> eqSame(em.edgeCount());
        vcl::edgeQualityToBuffer(em, eqSame.data());
        for (vcl::uint i = 0; i < em.edgeCount(); ++i)
            REQUIRE(eqSame[i] == em.edge(i).quality());

        TriMesh emptyMesh;
        emptyMesh.enableVertexQuality();
        ScalarType* nullQ = nullptr;
        vcl::vertexQualityToBuffer(emptyMesh, nullQ);

        // Tangents: 4-col (with handedness) and 3-col (without handedness)
        std::vector<AltScalar> tan4(tm.vertexCount() * 4);
        std::vector<AltScalar> tan3(tm.vertexCount() * 3);
        vcl::vertexTangentsToBuffer(tm, tan4.data(), true);
        vcl::vertexTangentsToBuffer(tm, tan3.data(), false);
        for (vcl::uint i = 0; i < tm.vertexCount(); ++i) {
            const auto& t = tm.vertex(i).tangent();
            AltScalar   w = tm.vertex(i).tangentRightHanded() ? 1 : -1;
            REQUIRE(tan4[i * 4 + 0] == static_cast<AltScalar>(t.x()));
            REQUIRE(tan4[i * 4 + 1] == static_cast<AltScalar>(t.y()));
            REQUIRE(tan4[i * 4 + 2] == static_cast<AltScalar>(t.z()));
            REQUIRE(tan4[i * 4 + 3] == w);
            REQUIRE(tan3[i * 3 + 0] == static_cast<AltScalar>(t.x()));
            REQUIRE(tan3[i * 3 + 1] == static_cast<AltScalar>(t.y()));
            REQUIRE(tan3[i * 3 + 2] == static_cast<AltScalar>(t.z()));
        }

        // TexCoords: ROW_MAJOR same & cross scalar, padded COLUMN_MAJOR
        std::vector<ScalarType> uvSame(tm.vertexCount() * 2);
        std::vector<AltScalar>  uvAlt(tm.vertexCount() * 2);
        vcl::vertexTexCoordsToBuffer(tm, uvSame.data());
        vcl::vertexTexCoordsToBuffer(tm, uvAlt.data());

        const IndexType         paddedRows = tm.vertexCount() + 1;
        std::vector<ScalarType> uvCol(paddedRows * 2, ScalarType(-3));
        vcl::vertexTexCoordsToBuffer(
            tm, uvCol.data(), vcl::MatrixStorageType::COLUMN_MAJOR, paddedRows);

        for (vcl::uint i = 0; i < tm.vertexCount(); ++i) {
            const auto& uv = tm.vertex(i).texCoord();
            REQUIRE(uvSame[i * 2 + 0] == uv.u());
            REQUIRE(uvSame[i * 2 + 1] == uv.v());
            REQUIRE(uvAlt[i * 2 + 0] == static_cast<AltScalar>(uv.u()));
            REQUIRE(uvAlt[i * 2 + 1] == static_cast<AltScalar>(uv.v()));
            REQUIRE(uvCol[0 * paddedRows + i] == uv.u());
            REQUIRE(uvCol[1 * paddedRows + i] == uv.v());
        }
        REQUIRE(uvCol[0 * paddedRows + tm.vertexCount()] == -3);
    }

    SECTION("Material indices - ushort memcpy, signed sentinel, triangulated")
    {
        // Vertex material indices: ushort (memcpy) vs int (sentinel -1)
        std::vector<vcl::ushort> vMatU16(tm.vertexCount());
        std::vector<int>         vMatInt(tm.vertexCount());
        vcl::vertexMaterialIndicesToBuffer(tm, vMatU16.data());
        vcl::vertexMaterialIndicesToBuffer(tm, vMatInt.data());

        for (vcl::uint i = 0; i < tm.vertexCount(); ++i) {
            auto mi = tm.vertex(i).materialIndex();
            REQUIRE(vMatU16[i] == mi);
            REQUIRE(
                vMatInt[i] ==
                (mi == vcl::USHORT_NULL ? -1 : static_cast<int>(mi)));
        }

        // Face material indices: ushort (memcpy) vs int (sentinel -1)
        std::vector<vcl::ushort> fMatU16(tm.faceCount());
        std::vector<int>         fMatInt(tm.faceCount());
        vcl::faceMaterialIndicesToBuffer(tm, fMatU16.data());
        vcl::faceMaterialIndicesToBuffer(tm, fMatInt.data());

        REQUIRE(fMatU16 == std::vector<vcl::ushort> {1, vcl::USHORT_NULL, 7});
        REQUIRE(fMatInt == std::vector<int> {1, -1, 7});

        // Non-compact fallback for face material indices
        TriMesh delFace = tm;
        delFace.deleteFace(1);
        std::vector<vcl::ushort> dfMat(delFace.faceCount());
        vcl::faceMaterialIndicesToBuffer(delFace, dfMat.data());
        REQUIRE(dfMat == std::vector<vcl::ushort> {1, 7});

        // Triangulated face material indices: trivial vs permuted indexMap
        vcl::TriPolyIndexBiMap trivMap;
        trivMap.setTrivial(tm.faceCount());
        std::vector<vcl::ushort> tfMatTriv(tm.faceCount());
        vcl::triangulatedFaceMaterialIndicesToBuffer(
            tm, tfMatTriv.data(), trivMap);
        REQUIRE(tfMatTriv == fMatU16);

        std::vector<int> vAsTfTriv(tm.faceCount());
        vcl::vertexMaterialIndicesAsTriangulatedFaceMaterialIndicesToBuffer(
            tm, vAsTfTriv.data(), trivMap);
        REQUIRE(vAsTfTriv == std::vector<int> {3, -1, 3});

        vcl::TriPolyIndexBiMap permMap;
        permMap.insert(2, 0);
        permMap.insert(0, 1);
        permMap.insert(1, 2);
        std::vector<vcl::ushort> tfMatPerm(tm.faceCount());
        vcl::triangulatedFaceMaterialIndicesToBuffer(
            tm, tfMatPerm.data(), permMap);
        REQUIRE(tfMatPerm == std::vector<vcl::ushort> {vcl::USHORT_NULL, 7, 1});

        std::vector<int> vAsTfPerm(tm.faceCount());
        vcl::vertexMaterialIndicesAsTriangulatedFaceMaterialIndicesToBuffer(
            tm, vAsTfPerm.data(), permMap);
        REQUIRE(vAsTfPerm == std::vector<int> {-1, 3, 3});
    }
}
