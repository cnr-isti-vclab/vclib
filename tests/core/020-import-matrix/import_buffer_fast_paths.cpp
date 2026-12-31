// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include "helpers.h"

#include <vclib/algorithms/mesh/import_export/export_buffer.h>
#include <vclib/algorithms/mesh/import_export/import_buffer.h>
#include <vclib/meshes/edge_mesh.h>

#include <catch2/catch_template_test_macros.hpp>
#include <catch2/catch_test_macros.hpp>

#include <cstdint>
#include <limits>
#include <tuple>
#include <vector>

namespace {

using ImportMeshes  = std::tuple<vcl::TriMesh, vcl::PolyMesh, vcl::EdgeMesh>;
using ImportMeshesf = std::tuple<vcl::TriMeshf, vcl::PolyMeshf, vcl::EdgeMeshf>;
using ImportMeshes64 =
    std::tuple<vcl::TriMesh64, vcl::PolyMesh64, vcl::EdgeMesh64>;
using ImportMeshes64f =
    std::tuple<vcl::TriMesh64f, vcl::PolyMesh64f, vcl::EdgeMesh64f>;

} // namespace

TEMPLATE_TEST_CASE(
    "Import Buffer Fast Paths - Positions, Faces, Edges",
    "[import][buffer][fast_path]",
    ImportMeshes,
    ImportMeshesf,
    ImportMeshes64,
    ImportMeshes64f)
{
    using TriMesh    = std::tuple_element_t<0, TestType>;
    using PolyMesh   = std::tuple_element_t<1, TestType>;
    using EdgeMesh   = std::tuple_element_t<2, TestType>;
    using ScalarType = vcl::ScalarType<TriMesh>;
    using IndexType  = vcl::IndexType<TriMesh>;
    using AltScalar =
        std::conditional_t<std::is_same_v<ScalarType, double>, float, double>;

    SECTION("vertexPositionsFromBuffer - memcpy, cast, padded col, non-compact")
    {
        const std::vector<ScalarType> rowSame = {
            ScalarType(1.25),
            ScalarType(2.5),
            ScalarType(3.75),
            ScalarType(-1.0),
            ScalarType(0.5),
            ScalarType(4.0),
            ScalarType(7.5),
            ScalarType(-2.0),
            ScalarType(9.25),
            ScalarType(0.0),
            ScalarType(1.0),
            ScalarType(-3.5),
        };
        const std::vector<AltScalar> rowAlt(rowSame.begin(), rowSame.end());

        // Same scalar ROW_MAJOR (memcpy path)
        TriMesh m;
        vcl::vertexPositionsFromBuffer(m, rowSame.data(), 4);
        REQUIRE(m.vertexCount() == 4);
        for (vcl::uint i = 0; i < 4; ++i) {
            REQUIRE(m.vertex(i).position().x() == rowSame[i * 3 + 0]);
            REQUIRE(m.vertex(i).position().y() == rowSame[i * 3 + 1]);
            REQUIRE(m.vertex(i).position().z() == rowSame[i * 3 + 2]);
        }

        // Cross scalar ROW_MAJOR (SIMD cast path)
        TriMesh mAlt;
        vcl::vertexPositionsFromBuffer(mAlt, rowAlt.data(), 4);
        for (vcl::uint i = 0; i < 4; ++i) {
            REQUIRE(
                mAlt.vertex(i).position().x() ==
                static_cast<ScalarType>(rowAlt[i * 3 + 0]));
            REQUIRE(
                mAlt.vertex(i).position().y() ==
                static_cast<ScalarType>(rowAlt[i * 3 + 1]));
            REQUIRE(
                mAlt.vertex(i).position().z() ==
                static_cast<ScalarType>(rowAlt[i * 3 + 2]));
        }

        // Padded COLUMN_MAJOR (numRows > vertexCount)
        const IndexType         paddedRows = 6;
        std::vector<ScalarType> colBuf(paddedRows * 3, ScalarType(-99));
        for (vcl::uint i = 0; i < 4; ++i) {
            colBuf[0 * paddedRows + i] = rowSame[i * 3 + 0];
            colBuf[1 * paddedRows + i] = rowSame[i * 3 + 1];
            colBuf[2 * paddedRows + i] = rowSame[i * 3 + 2];
        }
        TriMesh mCol;
        vcl::vertexPositionsFromBuffer(
            mCol,
            colBuf.data(),
            4,
            true,
            vcl::MatrixStorageType::COLUMN_MAJOR,
            paddedRows);
        for (vcl::uint i = 0; i < 4; ++i) {
            REQUIRE(mCol.vertex(i).position() == m.vertex(i).position());
        }

        // clearBeforeSet == false on compact mesh preserves other components
        m.enableVertexColor();
        m.vertex(2).color() = vcl::Color::Red;
        std::vector<ScalarType> updated(rowSame.size(), ScalarType(42));
        vcl::vertexPositionsFromBuffer(m, updated.data(), 4, false);
        REQUIRE(m.vertex(2).color() == vcl::Color::Red);
        REQUIRE(m.vertex(2).position() == vcl::Point3<ScalarType>(42, 42, 42));

        // clearBeforeSet == false on non-compact mesh (fallback path)
        m.deleteVertex(1);
        REQUIRE_FALSE(m.vertices().isCompact());
        const std::vector<ScalarType> ncPos = {
            ScalarType(10),
            ScalarType(11),
            ScalarType(12),
            ScalarType(20),
            ScalarType(21),
            ScalarType(22),
            ScalarType(30),
            ScalarType(31),
            ScalarType(32),
        };
        vcl::vertexPositionsFromBuffer(m, ncPos.data(), 3, false);
        REQUIRE(m.vertex(0).position() == vcl::Point3<ScalarType>(10, 11, 12));
        REQUIRE(m.vertex(2).position() == vcl::Point3<ScalarType>(20, 21, 22));
        REQUIRE(m.vertex(3).position() == vcl::Point3<ScalarType>(30, 31, 32));

        // Empty import with nullptr buffer is safe
        const ScalarType* nullBuf = nullptr;
        vcl::vertexPositionsFromBuffer(m, nullBuf, 0, true);
        REQUIRE(m.vertexCount() == 0);
    }

    SECTION("faceIndicesFromBuffer - memcpy, cast, padded col, non-compact")
    {
        const std::vector<IndexType> fSame = {0, 1, 2, 2, 3, 0, 1, 3, 2};
        const std::vector<int>       fInt  = {0, 1, 2, 2, 3, 0, 1, 3, 2};

        TriMesh m;
        m.addVertices(4);

        // Same IndexType ROW_MAJOR (memcpy)
        vcl::faceIndicesFromBuffer(m, fSame.data(), 3, 3);
        REQUIRE(m.faceCount() == 3);
        for (vcl::uint i = 0; i < 3; ++i) {
            for (vcl::uint j = 0; j < 3; ++j) {
                REQUIRE(m.face(i).vertexIndex(j) == fSame[i * 3 + j]);
            }
        }

        // Cross int type ROW_MAJOR (SIMD cast)
        TriMesh mInt;
        mInt.addVertices(4);
        vcl::faceIndicesFromBuffer(mInt, fInt.data(), 3, 3);
        for (vcl::uint i = 0; i < 3; ++i) {
            for (vcl::uint j = 0; j < 3; ++j) {
                REQUIRE(mInt.face(i).vertexIndex(j) == fSame[i * 3 + j]);
            }
        }

        // Padded COLUMN_MAJOR
        const IndexType  paddedRows = 5;
        std::vector<int> fCol(paddedRows * 3, -1);
        for (vcl::uint i = 0; i < 3; ++i) {
            for (vcl::uint j = 0; j < 3; ++j) {
                fCol[j * paddedRows + i] = fInt[i * 3 + j];
            }
        }
        TriMesh mCol;
        mCol.addVertices(4);
        vcl::faceIndicesFromBuffer(
            mCol,
            fCol.data(),
            3,
            3,
            true,
            vcl::MatrixStorageType::COLUMN_MAJOR,
            paddedRows);
        for (vcl::uint i = 0; i < 3; ++i) {
            for (vcl::uint j = 0; j < 3; ++j) {
                REQUIRE(mCol.face(i).vertexIndex(j) == fSame[i * 3 + j]);
            }
        }

        // clearBeforeSet == false on compact & non-compact preserves attributes
        m.enableFaceQuality();
        m.face(2).quality()                   = ScalarType(9.5);
        const std::vector<IndexType> fUpdated = {0, 2, 1, 0, 3, 2, 2, 3, 1};
        vcl::faceIndicesFromBuffer(m, fUpdated.data(), 3, 3, false);
        REQUIRE(m.face(2).quality() == ScalarType(9.5));
        REQUIRE(m.face(2).vertexIndex(0) == 2);
        REQUIRE(m.face(2).vertexIndex(1) == 3);
        REQUIRE(m.face(2).vertexIndex(2) == 1);

        m.deleteFace(1);
        REQUIRE_FALSE(m.faces().isCompact());
        const std::vector<IndexType> fNc = {3, 2, 1, 1, 0, 3};
        vcl::faceIndicesFromBuffer(m, fNc.data(), 2, 3, false);
        REQUIRE(m.face(0).vertexIndex(0) == 3);
        REQUIRE(m.face(0).vertexIndex(1) == 2);
        REQUIRE(m.face(0).vertexIndex(2) == 1);
        REQUIRE(m.face(2).vertexIndex(0) == 1);
        REQUIRE(m.face(2).vertexIndex(1) == 0);
        REQUIRE(m.face(2).vertexIndex(2) == 3);
        REQUIRE(m.face(2).quality() == ScalarType(9.5));

        // Wrong faceSize throws
        REQUIRE_THROWS_AS(
            vcl::faceIndicesFromBuffer(m, fSame.data(), 3, 4, true),
            vcl::WrongSizeException);

        // Empty import with nullptr buffer is safe
        const IndexType* nullIdx = nullptr;
        vcl::faceIndicesFromBuffer(m, nullIdx, 0, 3, true);
        REQUIRE(m.faceCount() == 0);

        // Polygonal mesh fallback still handles sentinels
        PolyMesh pm;
        pm.addVertices(4);
        const std::vector<int> polyBuf = {0, 1, 2, -1, 0, 1, 2, 3};
        vcl::faceIndicesFromBuffer(pm, polyBuf.data(), 2, 4);
        REQUIRE(pm.face(0).vertexCount() == 3);
        REQUIRE(pm.face(1).vertexCount() == 4);
    }

    SECTION("edgeIndicesFromBuffer - memcpy, cast, padded col, non-compact")
    {
        const std::vector<IndexType> eSame = {0, 1, 1, 2, 2, 3};
        const std::vector<int>       eInt  = {0, 1, 1, 2, 2, 3};

        EdgeMesh em;
        em.addVertices(4);

        vcl::edgeIndicesFromBuffer(em, eSame.data(), 3);
        REQUIRE(em.edgeCount() == 3);
        for (vcl::uint i = 0; i < 3; ++i) {
            REQUIRE(em.edge(i).vertexIndex(0) == eSame[i * 2 + 0]);
            REQUIRE(em.edge(i).vertexIndex(1) == eSame[i * 2 + 1]);
        }

        // Cross type + padded COLUMN_MAJOR
        const IndexType  paddedRows = 5;
        std::vector<int> eCol(paddedRows * 2, -1);
        for (vcl::uint i = 0; i < 3; ++i) {
            eCol[0 * paddedRows + i] = eInt[i * 2 + 0];
            eCol[1 * paddedRows + i] = eInt[i * 2 + 1];
        }
        EdgeMesh emCol;
        emCol.addVertices(4);
        vcl::edgeIndicesFromBuffer(
            emCol,
            eCol.data(),
            3,
            true,
            vcl::MatrixStorageType::COLUMN_MAJOR,
            paddedRows);
        for (vcl::uint i = 0; i < 3; ++i) {
            REQUIRE(emCol.edge(i).vertexIndex(0) == eSame[i * 2 + 0]);
            REQUIRE(emCol.edge(i).vertexIndex(1) == eSame[i * 2 + 1]);
        }

        // Non-compact clearBeforeSet == false preserves edge color
        em.enableEdgeColor();
        em.edge(2).color() = vcl::Color::Blue;
        em.deleteEdge(1);
        REQUIRE_FALSE(em.edges().isCompact());
        const std::vector<IndexType> eNc = {3, 2, 1, 0};
        vcl::edgeIndicesFromBuffer(em, eNc.data(), 2, false);
        REQUIRE(em.edge(0).vertexIndex(0) == 3);
        REQUIRE(em.edge(0).vertexIndex(1) == 2);
        REQUIRE(em.edge(2).vertexIndex(0) == 1);
        REQUIRE(em.edge(2).vertexIndex(1) == 0);
        REQUIRE(em.edge(2).color() == vcl::Color::Blue);

        // Empty import with nullptr buffer is safe
        const IndexType* nullIdx = nullptr;
        vcl::edgeIndicesFromBuffer(em, nullIdx, 0, true);
        REQUIRE(em.edgeCount() == 0);
    }
}

TEMPLATE_TEST_CASE(
    "Import Buffer Fast Paths - Normals, Colors, Quality, TexCoords, "
    "Materials",
    "[import][buffer][fast_path]",
    ImportMeshes,
    ImportMeshesf,
    ImportMeshes64,
    ImportMeshes64f)
{
    using TriMesh    = std::tuple_element_t<0, TestType>;
    using EdgeMesh   = std::tuple_element_t<2, TestType>;
    using ScalarType = vcl::ScalarType<TriMesh>;
    using IndexType  = vcl::IndexType<TriMesh>;
    using AltScalar =
        std::conditional_t<std::is_same_v<ScalarType, double>, float, double>;

    TriMesh tm;
    tm.addVertices(4);
    tm.addFace(0, 1, 2);
    tm.addFace(1, 2, 3);
    tm.addFace(0, 2, 3);

    EdgeMesh em;
    em.addVertices(4);
    em.addEdge(0, 1);
    em.addEdge(1, 2);
    em.addEdge(2, 3);

    SECTION("elementNormalsFromBuffer - memcpy, cast, padded col, non-compact")
    {
        const std::vector<ScalarType> nSame = {
            ScalarType(1),
            ScalarType(0),
            ScalarType(0),
            ScalarType(0),
            ScalarType(1),
            ScalarType(0),
            ScalarType(0),
            ScalarType(0),
            ScalarType(1),
            ScalarType(-1),
            ScalarType(2),
            ScalarType(-3),
        };
        const std::vector<AltScalar> nAlt(nSame.begin(), nSame.end());

        vcl::vertexNormalsFromBuffer(tm, nSame.data());
        for (vcl::uint i = 0; i < 4; ++i) {
            REQUIRE(tm.vertex(i).normal().x() == nSame[i * 3 + 0]);
            REQUIRE(tm.vertex(i).normal().y() == nSame[i * 3 + 1]);
            REQUIRE(tm.vertex(i).normal().z() == nSame[i * 3 + 2]);
        }

        // Cross scalar + padded COLUMN_MAJOR on face normals
        const IndexType        paddedRows = 5;
        std::vector<AltScalar> fnCol(paddedRows * 3, AltScalar(-9));
        for (vcl::uint i = 0; i < 3; ++i) {
            fnCol[0 * paddedRows + i] = nAlt[i * 3 + 0];
            fnCol[1 * paddedRows + i] = nAlt[i * 3 + 1];
            fnCol[2 * paddedRows + i] = nAlt[i * 3 + 2];
        }
        vcl::faceNormalsFromBuffer(
            tm, fnCol.data(), vcl::MatrixStorageType::COLUMN_MAJOR, paddedRows);
        for (vcl::uint i = 0; i < 3; ++i) {
            REQUIRE(
                tm.face(i).normal().x() ==
                static_cast<ScalarType>(nAlt[i * 3 + 0]));
            REQUIRE(
                tm.face(i).normal().y() ==
                static_cast<ScalarType>(nAlt[i * 3 + 1]));
            REQUIRE(
                tm.face(i).normal().z() ==
                static_cast<ScalarType>(nAlt[i * 3 + 2]));
        }

        // Edge normals (optional component enabled automatically)
        vcl::edgeNormalsFromBuffer(em, nSame.data());
        for (vcl::uint i = 0; i < 3; ++i) {
            REQUIRE(em.edge(i).normal().x() == nSame[i * 3 + 0]);
            REQUIRE(em.edge(i).normal().y() == nSame[i * 3 + 1]);
            REQUIRE(em.edge(i).normal().z() == nSame[i * 3 + 2]);
        }

        // Non-compact fallback
        TriMesh nc = tm;
        nc.deleteFace(1);
        const std::vector<ScalarType> ncNorm = {
            ScalarType(4),
            ScalarType(5),
            ScalarType(6),
            ScalarType(7),
            ScalarType(8),
            ScalarType(9),
        };
        vcl::faceNormalsFromBuffer(nc, ncNorm.data());
        REQUIRE(nc.face(0).normal() == vcl::Point3<ScalarType>(4, 5, 6));
        REQUIRE(nc.face(2).normal() == vcl::Point3<ScalarType>(7, 8, 9));
    }

    SECTION("elementColorsFromBuffer - 3/4 ch INT & FLOAT, packed formats")
    {
        // 4-channel INT_0_255 uint8_t (memcpy)
        const std::vector<uint8_t> rgbaU8 = {
            10,
            20,
            30,
            40,
            50,
            60,
            70,
            80,
            90,
            100,
            110,
            120,
            130,
            140,
            150,
            255,
        };
        vcl::vertexColorsFromBuffer(tm, rgbaU8.data(), 4);
        for (vcl::uint i = 0; i < 4; ++i) {
            REQUIRE(tm.vertex(i).color().red() == rgbaU8[i * 4 + 0]);
            REQUIRE(tm.vertex(i).color().green() == rgbaU8[i * 4 + 1]);
            REQUIRE(tm.vertex(i).color().blue() == rgbaU8[i * 4 + 2]);
            REQUIRE(tm.vertex(i).color().alpha() == rgbaU8[i * 4 + 3]);
        }

        // 3-channel INT_0_255 ROW_MAJOR & padded COLUMN_MAJOR (alpha == 255)
        const std::vector<int> rgbInt = {11, 22, 33, 44, 55, 66, 77, 88, 99};
        vcl::faceColorsFromBuffer(tm, rgbInt.data(), 3);
        for (vcl::uint i = 0; i < 3; ++i) {
            REQUIRE(tm.face(i).color().red() == rgbInt[i * 3 + 0]);
            REQUIRE(tm.face(i).color().green() == rgbInt[i * 3 + 1]);
            REQUIRE(tm.face(i).color().blue() == rgbInt[i * 3 + 2]);
            REQUIRE(tm.face(i).color().alpha() == 255);
        }

        const IndexType      paddedRows = 5;
        std::vector<uint8_t> rgbCol(paddedRows * 3, 0);
        for (vcl::uint i = 0; i < 3; ++i) {
            rgbCol[0 * paddedRows + i] =
                static_cast<uint8_t>(rgbInt[i * 3 + 0]);
            rgbCol[1 * paddedRows + i] =
                static_cast<uint8_t>(rgbInt[i * 3 + 1]);
            rgbCol[2 * paddedRows + i] =
                static_cast<uint8_t>(rgbInt[i * 3 + 2]);
        }
        vcl::edgeColorsFromBuffer(
            em,
            rgbCol.data(),
            3,
            vcl::MatrixStorageType::COLUMN_MAJOR,
            vcl::Color::Representation::INT_0_255,
            paddedRows);
        for (vcl::uint i = 0; i < 3; ++i) {
            REQUIRE(em.edge(i).color() == tm.face(i).color());
        }

        // 4-channel & 3-channel FLOAT_0_1 (ROW_MAJOR & padded COLUMN_MAJOR)
        const std::vector<float> rgbaF = {
            0.0f,
            0.5f,
            1.0f,
            0.25f,
            0.2f,
            0.4f,
            0.6f,
            0.8f,
            1.0f,
            0.0f,
            0.5f,
            1.0f,
            0.1f,
            0.3f,
            0.7f,
            0.9f,
        };
        vcl::vertexColorsFromBuffer(
            tm,
            rgbaF.data(),
            4,
            vcl::MatrixStorageType::ROW_MAJOR,
            vcl::Color::Representation::FLOAT_0_1);
        for (vcl::uint i = 0; i < 4; ++i) {
            REQUIRE(
                tm.vertex(i).color().red() ==
                static_cast<uint8_t>(rgbaF[i * 4 + 0] * 255));
            REQUIRE(
                tm.vertex(i).color().green() ==
                static_cast<uint8_t>(rgbaF[i * 4 + 1] * 255));
            REQUIRE(
                tm.vertex(i).color().blue() ==
                static_cast<uint8_t>(rgbaF[i * 4 + 2] * 255));
            REQUIRE(
                tm.vertex(i).color().alpha() ==
                static_cast<uint8_t>(rgbaF[i * 4 + 3] * 255));
        }

        std::vector<double> rgbFCol(paddedRows * 3, 0.0);
        for (vcl::uint i = 0; i < 3; ++i) {
            rgbFCol[0 * paddedRows + i] = rgbaF[i * 4 + 0];
            rgbFCol[1 * paddedRows + i] = rgbaF[i * 4 + 1];
            rgbFCol[2 * paddedRows + i] = rgbaF[i * 4 + 2];
        }
        vcl::faceColorsFromBuffer(
            tm,
            rgbFCol.data(),
            3,
            vcl::MatrixStorageType::COLUMN_MAJOR,
            vcl::Color::Representation::FLOAT_0_1,
            paddedRows);
        for (vcl::uint i = 0; i < 3; ++i) {
            REQUIRE(tm.face(i).color().red() == tm.vertex(i).color().red());
            REQUIRE(tm.face(i).color().green() == tm.vertex(i).color().green());
            REQUIRE(tm.face(i).color().blue() == tm.vertex(i).color().blue());
            REQUIRE(tm.face(i).color().alpha() == 255);
        }

        // Packed 32-bit formats: ABGR (uint32_t memcpy + uint64_t cast),
        // ARGB, RGBA, BGRA
        const std::vector<vcl::Color> refColors = {
            vcl::Color(12, 34, 56, 78),
            vcl::Color(90, 123, 200, 255),
            vcl::Color(255, 0, 128, 64),
            vcl::Color(1, 2, 3, 4),
        };
        std::vector<uint32_t> abgr32(4), argb32(4), rgba32(4), bgra32(4);
        std::vector<uint64_t> abgr64(4);
        for (vcl::uint i = 0; i < 4; ++i) {
            abgr32[i] = refColors[i].abgr();
            abgr64[i] = refColors[i].abgr();
            argb32[i] = refColors[i].argb();
            rgba32[i] = refColors[i].rgba();
            bgra32[i] = refColors[i].bgra();
        }

        vcl::vertexColorsFromBuffer(
            tm, abgr32.data(), vcl::Color::Format::ABGR);
        for (vcl::uint i = 0; i < 4; ++i)
            REQUIRE(tm.vertex(i).color() == refColors[i]);

        vcl::vertexColorsFromBuffer(
            tm, abgr64.data(), vcl::Color::Format::ABGR);
        for (vcl::uint i = 0; i < 4; ++i)
            REQUIRE(tm.vertex(i).color() == refColors[i]);

        vcl::vertexColorsFromBuffer(
            tm, argb32.data(), vcl::Color::Format::ARGB);
        for (vcl::uint i = 0; i < 4; ++i)
            REQUIRE(tm.vertex(i).color() == refColors[i]);

        vcl::vertexColorsFromBuffer(
            tm, rgba32.data(), vcl::Color::Format::RGBA);
        for (vcl::uint i = 0; i < 4; ++i)
            REQUIRE(tm.vertex(i).color() == refColors[i]);

        vcl::vertexColorsFromBuffer(
            tm, bgra32.data(), vcl::Color::Format::BGRA);
        for (vcl::uint i = 0; i < 4; ++i)
            REQUIRE(tm.vertex(i).color() == refColors[i]);

        // Non-compact fallback for both overloads
        TriMesh nc = tm;
        nc.deleteVertex(1);
        const std::vector<uint32_t> ncAbgr = {
            refColors[3].abgr(), refColors[2].abgr(), refColors[0].abgr()};
        vcl::vertexColorsFromBuffer(
            nc, ncAbgr.data(), vcl::Color::Format::ABGR);
        REQUIRE(nc.vertex(0).color() == refColors[3]);
        REQUIRE(nc.vertex(2).color() == refColors[2]);
        REQUIRE(nc.vertex(3).color() == refColors[0]);
    }

    SECTION("elementQualityFromBuffer, vertexTexCoordsFromBuffer, materials")
    {
        // Quality: same scalar (memcpy), cross scalar, edge, non-compact
        const std::vector<ScalarType> qSame = {
            ScalarType(-1.5),
            ScalarType(0.25),
            ScalarType(3.75),
            ScalarType(9.0)};
        const std::vector<AltScalar> qAlt(qSame.begin(), qSame.end());

        vcl::vertexQualityFromBuffer(tm, qSame.data());
        for (vcl::uint i = 0; i < 4; ++i)
            REQUIRE(tm.vertex(i).quality() == qSame[i]);

        vcl::faceQualityFromBuffer(tm, qAlt.data());
        for (vcl::uint i = 0; i < 3; ++i)
            REQUIRE(tm.face(i).quality() == static_cast<ScalarType>(qAlt[i]));

        vcl::edgeQualityFromBuffer(em, qSame.data());
        for (vcl::uint i = 0; i < 3; ++i)
            REQUIRE(em.edge(i).quality() == qSame[i]);

        // TexCoords: ROW_MAJOR same & cross scalar, padded COLUMN_MAJOR
        const std::vector<ScalarType> uvSame = {
            ScalarType(0.1),
            ScalarType(0.9),
            ScalarType(0.2),
            ScalarType(0.8),
            ScalarType(0.3),
            ScalarType(0.7),
            ScalarType(0.4),
            ScalarType(0.6),
        };
        vcl::vertexTexCoordsFromBuffer(tm, uvSame.data());
        for (vcl::uint i = 0; i < 4; ++i) {
            REQUIRE(tm.vertex(i).texCoord().u() == uvSame[i * 2 + 0]);
            REQUIRE(tm.vertex(i).texCoord().v() == uvSame[i * 2 + 1]);
        }

        const IndexType        paddedRows = 6;
        std::vector<AltScalar> uvCol(paddedRows * 2, AltScalar(-1));
        for (vcl::uint i = 0; i < 4; ++i) {
            uvCol[0 * paddedRows + i] = static_cast<AltScalar>(uvSame[i * 2]);
            uvCol[1 * paddedRows + i] =
                static_cast<AltScalar>(uvSame[i * 2 + 1]);
        }
        TriMesh tmCol;
        tmCol.addVertices(4);
        vcl::vertexTexCoordsFromBuffer(
            tmCol,
            uvCol.data(),
            vcl::MatrixStorageType::COLUMN_MAJOR,
            paddedRows);
        for (vcl::uint i = 0; i < 4; ++i) {
            REQUIRE(
                tmCol.vertex(i).texCoord().u() ==
                static_cast<ScalarType>(uvCol[0 * paddedRows + i]));
            REQUIRE(
                tmCol.vertex(i).texCoord().v() ==
                static_cast<ScalarType>(uvCol[1 * paddedRows + i]));
        }

        // Material indices: ushort (memcpy), int (-1 sentinel), float (NaN/-1)
        const std::vector<vcl::ushort> matU16 = {0, vcl::USHORT_NULL, 5, 12};
        vcl::vertexMaterialIndicesFromBuffer(tm, matU16.data());
        for (vcl::uint i = 0; i < 4; ++i)
            REQUIRE(tm.vertex(i).materialIndex() == matU16[i]);

        const std::vector<int> matInt = {4, -1, 9};
        vcl::faceMaterialIndicesFromBuffer(tm, matInt.data());
        REQUIRE(tm.face(0).materialIndex() == 4);
        REQUIRE(tm.face(1).materialIndex() == vcl::USHORT_NULL);
        REQUIRE(tm.face(2).materialIndex() == 9);

        const std::vector<float> matFloat = {
            2.0f, std::numeric_limits<float>::quiet_NaN(), -3.0f};
        vcl::faceMaterialIndicesFromBuffer(tm, matFloat.data());
        REQUIRE(tm.face(0).materialIndex() == 2);
        REQUIRE(tm.face(1).materialIndex() == vcl::USHORT_NULL);
        REQUIRE(tm.face(2).materialIndex() == vcl::USHORT_NULL);

        // Non-compact fallback for vertex material indices
        TriMesh nc = tm;
        nc.deleteVertex(1);
        const std::vector<vcl::ushort> ncMat = {7, vcl::USHORT_NULL, 3};
        vcl::vertexMaterialIndicesFromBuffer(nc, ncMat.data());
        REQUIRE(nc.vertex(0).materialIndex() == 7);
        REQUIRE(nc.vertex(2).materialIndex() == vcl::USHORT_NULL);
        REQUIRE(nc.vertex(3).materialIndex() == 3);
    }

    SECTION("Full export -> import round-trip through fast paths")
    {
        // Populate source mesh with all fast-path attributes
        tm.enableVertexColor();
        tm.enableFaceColor();
        tm.enableVertexQuality();
        tm.enableVertexTexCoord();
        tm.enableVertexMaterialIndex();
        tm.enableFaceMaterialIndex();

        for (vcl::uint i = 0; i < tm.vertexCount(); ++i) {
            ScalarType s            = static_cast<ScalarType>(i + 1);
            tm.vertex(i).position() = vcl::Point3<ScalarType>(s, s * 2, s * 3);
            tm.vertex(i).normal()   = vcl::Point3<ScalarType>(0, s, -s);
            tm.vertex(i).color()    = vcl::Color(20 * i, 40 * i, 60 * i, 255);
            tm.vertex(i).quality()  = s * ScalarType(0.5);
            tm.vertex(i).texCoord() =
                vcl::TexCoord<ScalarType>(s * 0.1, s * 0.2);
            tm.vertex(i).materialIndex() =
                (i == 1) ? vcl::USHORT_NULL : static_cast<vcl::ushort>(i);
        }
        for (vcl::uint i = 0; i < tm.faceCount(); ++i) {
            tm.face(i).normal() = vcl::Point3<ScalarType>(1, 0, i);
            tm.face(i).color()  = vcl::Color(10 + i, 20 + i, 30 + i, 200);
            tm.face(i).materialIndex() =
                (i == 0) ? vcl::USHORT_NULL : static_cast<vcl::ushort>(i);
        }

        std::vector<ScalarType>  posBuf(tm.vertexCount() * 3);
        std::vector<IndexType>   faceBuf(tm.faceCount() * 3);
        std::vector<ScalarType>  vnBuf(tm.vertexCount() * 3);
        std::vector<ScalarType>  fnBuf(tm.faceCount() * 3);
        std::vector<uint8_t>     vcRgbaBuf(tm.vertexCount() * 4);
        std::vector<uint32_t>    fcAbgrBuf(tm.faceCount());
        std::vector<ScalarType>  vqBuf(tm.vertexCount());
        std::vector<ScalarType>  uvBuf(tm.vertexCount() * 2);
        std::vector<vcl::ushort> vMatBuf(tm.vertexCount());
        std::vector<vcl::ushort> fMatBuf(tm.faceCount());

        vcl::vertexPositionsToBuffer(tm, posBuf.data());
        vcl::faceVertexIndicesToBuffer(tm, faceBuf.data(), 3u);
        vcl::vertexNormalsToBuffer(tm, vnBuf.data());
        vcl::faceNormalsToBuffer(tm, fnBuf.data());
        vcl::vertexColorsToBuffer(tm, vcRgbaBuf.data());
        vcl::faceColorsToBuffer(tm, fcAbgrBuf.data(), vcl::Color::Format::ABGR);
        vcl::vertexQualityToBuffer(tm, vqBuf.data());
        vcl::vertexTexCoordsToBuffer(tm, uvBuf.data());
        vcl::vertexMaterialIndicesToBuffer(tm, vMatBuf.data());
        vcl::faceMaterialIndicesToBuffer(tm, fMatBuf.data());

        TriMesh dst;
        vcl::vertexPositionsFromBuffer(dst, posBuf.data(), tm.vertexCount());
        vcl::faceIndicesFromBuffer(dst, faceBuf.data(), tm.faceCount(), 3);
        vcl::vertexNormalsFromBuffer(dst, vnBuf.data());
        vcl::faceNormalsFromBuffer(dst, fnBuf.data());
        vcl::vertexColorsFromBuffer(dst, vcRgbaBuf.data(), 4);
        vcl::faceColorsFromBuffer(
            dst, fcAbgrBuf.data(), vcl::Color::Format::ABGR);
        vcl::vertexQualityFromBuffer(dst, vqBuf.data());
        vcl::vertexTexCoordsFromBuffer(dst, uvBuf.data());
        vcl::vertexMaterialIndicesFromBuffer(dst, vMatBuf.data());
        vcl::faceMaterialIndicesFromBuffer(dst, fMatBuf.data());

        for (vcl::uint i = 0; i < tm.vertexCount(); ++i) {
            REQUIRE(dst.vertex(i).position() == tm.vertex(i).position());
            REQUIRE(dst.vertex(i).normal() == tm.vertex(i).normal());
            REQUIRE(dst.vertex(i).color() == tm.vertex(i).color());
            REQUIRE(dst.vertex(i).quality() == tm.vertex(i).quality());
            REQUIRE(dst.vertex(i).texCoord() == tm.vertex(i).texCoord());
            REQUIRE(
                dst.vertex(i).materialIndex() == tm.vertex(i).materialIndex());
        }
        for (vcl::uint i = 0; i < tm.faceCount(); ++i) {
            for (vcl::uint j = 0; j < 3; ++j) {
                REQUIRE(
                    dst.face(i).vertexIndex(j) == tm.face(i).vertexIndex(j));
            }
            REQUIRE(dst.face(i).normal() == tm.face(i).normal());
            REQUIRE(dst.face(i).color() == tm.face(i).color());
            REQUIRE(dst.face(i).materialIndex() == tm.face(i).materialIndex());
        }
    }
}
