// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include "helpers.h"

#include <vclib/algorithms/mesh/import_export/export_matrix.h>
#include <vclib/algorithms/mesh/stat/gaussian_splat.h>
#include <vclib/io/mesh/load_mesh.h>

#include <catch2/catch_template_test_macros.hpp>
#include <catch2/catch_test_macros.hpp>

#include <vector>

template<typename MatrixType>
void testVertGaussianSplatShapeMatrix(const auto& tm)
{
    auto gsShape = vcl::vertexGaussianSplatShapeMatrix<MatrixType>(tm);

    REQUIRE(gsShape.rows() == tm.vertexCount());
    REQUIRE(gsShape.cols() == 8);

    for (vcl::uint   i = 0;
         const auto& gs : tm.vertices() | vcl::views::gaussianSplats) {
        // rotation quaternion
        REQUIRE(gsShape(i, 0) == gs.rotation().x());
        REQUIRE(gsShape(i, 1) == gs.rotation().y());
        REQUIRE(gsShape(i, 2) == gs.rotation().z());
        REQUIRE(gsShape(i, 3) == gs.rotation().w());
        // scale
        REQUIRE(gsShape(i, 4) == gs.scale().x());
        REQUIRE(gsShape(i, 5) == gs.scale().y());
        REQUIRE(gsShape(i, 6) == gs.scale().z());
        // opacity
        REQUIRE(gsShape(i, 7) == gs.opacity());
        ++i;
    }
}

template<typename MatrixType>
void testVertGaussianSplatSHCoeffsMatrix(
    const auto& tm,
    vcl::uint   expectedCols)
{
    auto gsSHCoeffs = vcl::vertexGaussianSplatSHCoeffsMatrix<MatrixType>(tm);

    REQUIRE(gsSHCoeffs.rows() == tm.vertexCount());
    REQUIRE(gsSHCoeffs.cols() == expectedCols);

    for (vcl::uint   i = 0;
         const auto& gs : tm.vertices() | vcl::views::gaussianSplats) {
        for (vcl::uint j = 0; j < expectedCols; ++j) {
            REQUIRE(gsSHCoeffs(i, j) == gs.shCoeffAt(j));
        }
        ++i;
    }
}

template<typename ScalarType>
void testAllShapeMatrices(const auto& tm)
{
    using Eigen8RowMatrix =
        Eigen::Matrix<ScalarType, Eigen::Dynamic, 8, Eigen::RowMajor>;
    using Eigen8ColMatrix =
        Eigen::Matrix<ScalarType, Eigen::Dynamic, 8, Eigen::ColMajor>;

    testVertGaussianSplatShapeMatrix<EigenRowMatrix<ScalarType>>(tm);
    testVertGaussianSplatShapeMatrix<Eigen8RowMatrix>(tm);
    testVertGaussianSplatShapeMatrix<EigenColMatrix<ScalarType>>(tm);
    testVertGaussianSplatShapeMatrix<Eigen8ColMatrix>(tm);
    testVertGaussianSplatShapeMatrix<vcl::Array2<ScalarType>>(tm);
}

template<typename ScalarType>
void testAllSHCoeffsMatrices(const auto& tm, vcl::uint expectedCols)
{
    testVertGaussianSplatSHCoeffsMatrix<EigenRowMatrix<ScalarType>>(
        tm, expectedCols);
    testVertGaussianSplatSHCoeffsMatrix<EigenColMatrix<ScalarType>>(
        tm, expectedCols);
    testVertGaussianSplatSHCoeffsMatrix<vcl::Array2<ScalarType>>(
        tm, expectedCols);
}

template<typename PointCloudMesh>
PointCloudMesh makeSyntheticGaussianSplatMesh(vcl::uint degree)
{
    using GSType     = typename vcl::VertexType<PointCloudMesh>::GaussianSplatType;
    using ScalarType = typename GSType::ScalarType;

    PointCloudMesh mesh;
    mesh.enableVertexGaussianSplat();
    mesh.addVertices(3);

    const vcl::uint nCoeffs = GSType::shCoeffsCount(degree);

    for (vcl::uint i = 0; auto&& v : mesh.vertices()) {
        auto& gs     = v.gaussianSplat();
        gs.opacity() = static_cast<ScalarType>(0.25 * (i + 1));
        gs.scale()   = typename GSType::PointType(
            static_cast<ScalarType>(1.0 + i),
            static_cast<ScalarType>(2.0 + i),
            static_cast<ScalarType>(3.0 + i));
        gs.rotation() = typename GSType::QuatType(
            static_cast<ScalarType>(1.0),
            static_cast<ScalarType>(0.1 * i),
            static_cast<ScalarType>(0.2 * i),
            static_cast<ScalarType>(0.3 * i));
        gs.resizeSHCoeffs(nCoeffs);
        for (vcl::uint j = 0; j < nCoeffs; ++j) {
            gs.shCoeffAt(j) =
                static_cast<ScalarType>(i * 100.0 + j * 0.5 - 1.0);
        }
        ++i;
    }

    return mesh;
}

TEMPLATE_TEST_CASE(
    "Export PointCloud Gaussian Splats to Matrix",
    "",
    Meshes,
    Meshesf,
    Meshes64,
    Meshes64f)
{
    using PointCloudMesh = std::tuple_element_t<3, TestType>;
    using ScalarType =
        typename vcl::VertexType<PointCloudMesh>::GaussianSplatType::ScalarType;

    vcl::LoadSettings ls;
    ls.enableOptionalComponents = true;

    SECTION("Degree 0")
    {
        PointCloudMesh tm0 = vcl::loadMesh<PointCloudMesh>(
            VCLIB_EXAMPLE_MESHES_PATH "/splat/12019_sh0.ply", ls);

        REQUIRE(vcl::isVertexGaussianSplatSHDegreeUniform(tm0));
        REQUIRE(vcl::vertexGaussianSplatSHDegree(tm0) == 0);
        REQUIRE(vcl::vertexGaussianSplatSHCoeffsCount(tm0) == 3);

        testAllShapeMatrices<ScalarType>(tm0);
        testAllSHCoeffsMatrices<ScalarType>(tm0, 3);
    }

    SECTION("Degree 1")
    {
        PointCloudMesh tm1 = vcl::loadMesh<PointCloudMesh>(
            VCLIB_EXAMPLE_MESHES_PATH "/splat/cactus_142k_sh1.ply", ls);

        REQUIRE(vcl::isVertexGaussianSplatSHDegreeUniform(tm1));
        REQUIRE(vcl::vertexGaussianSplatSHDegree(tm1) == 1);
        REQUIRE(vcl::vertexGaussianSplatSHCoeffsCount(tm1) == 12);

        testAllShapeMatrices<ScalarType>(tm1);
        testAllSHCoeffsMatrices<ScalarType>(tm1, 12);
    }

    SECTION("Degree 2")
    {
        PointCloudMesh tm2 = vcl::loadMesh<PointCloudMesh>(
            VCLIB_EXAMPLE_MESHES_PATH "/splat/cactus_142k_sh2.ply", ls);

        REQUIRE(vcl::isVertexGaussianSplatSHDegreeUniform(tm2));
        REQUIRE(vcl::vertexGaussianSplatSHDegree(tm2) == 2);
        REQUIRE(vcl::vertexGaussianSplatSHCoeffsCount(tm2) == 27);

        testAllShapeMatrices<ScalarType>(tm2);
        testAllSHCoeffsMatrices<ScalarType>(tm2, 27);
    }

    SECTION("Degree 3")
    {
        PointCloudMesh tm3 = vcl::loadMesh<PointCloudMesh>(
            VCLIB_EXAMPLE_MESHES_PATH "/splat/cactus_142k.ply", ls);

        REQUIRE(vcl::isVertexGaussianSplatSHDegreeUniform(tm3));
        REQUIRE(vcl::vertexGaussianSplatSHDegree(tm3) == 3);
        REQUIRE(vcl::vertexGaussianSplatSHCoeffsCount(tm3) == 48);

        testAllShapeMatrices<ScalarType>(tm3);
        testAllSHCoeffsMatrices<ScalarType>(tm3, 48);
    }

    SECTION("Direct ToBuffer Export (ROW_MAJOR, COLUMN_MAJOR, custom numRows)")
    {
        PointCloudMesh tm = makeSyntheticGaussianSplatMesh<PointCloudMesh>(1);
        const vcl::uint nVerts  = tm.vertexCount();
        const vcl::uint numRows = nVerts + 2;
        const vcl::uint nCoeffs = vcl::vertexGaussianSplatSHCoeffsCount(tm);
        REQUIRE(nCoeffs == 12);

        // Shape buffer (column-major with padded numRows and float target)
        std::vector<float> shapeBuf(numRows * 8, -999.0f);
        vcl::vertexGaussianSplatShapeToBuffer(
            tm,
            shapeBuf.data(),
            vcl::MatrixStorageType::COLUMN_MAJOR,
            numRows);

        for (vcl::uint i = 0;
             const auto& gs : tm.vertices() | vcl::views::gaussianSplats) {
            REQUIRE(shapeBuf[0 * numRows + i] == static_cast<float>(gs.rotation().x()));
            REQUIRE(shapeBuf[1 * numRows + i] == static_cast<float>(gs.rotation().y()));
            REQUIRE(shapeBuf[2 * numRows + i] == static_cast<float>(gs.rotation().z()));
            REQUIRE(shapeBuf[3 * numRows + i] == static_cast<float>(gs.rotation().w()));
            REQUIRE(shapeBuf[4 * numRows + i] == static_cast<float>(gs.scale().x()));
            REQUIRE(shapeBuf[5 * numRows + i] == static_cast<float>(gs.scale().y()));
            REQUIRE(shapeBuf[6 * numRows + i] == static_cast<float>(gs.scale().z()));
            REQUIRE(shapeBuf[7 * numRows + i] == static_cast<float>(gs.opacity()));
            ++i;
        }

        // SH coeffs buffer (column-major with padded numRows and float target)
        std::vector<float> shBuf(numRows * nCoeffs, -999.0f);
        vcl::vertexGaussianSplatSHCoeffsToBuffer(
            tm,
            shBuf.data(),
            vcl::MatrixStorageType::COLUMN_MAJOR,
            numRows);

        for (vcl::uint i = 0;
             const auto& gs : tm.vertices() | vcl::views::gaussianSplats) {
            for (vcl::uint j = 0; j < nCoeffs; ++j) {
                REQUIRE(
                    shBuf[j * numRows + i] ==
                    static_cast<float>(gs.shCoeffAt(j)));
            }
            ++i;
        }
    }

    SECTION("Edge Cases and Exceptions")
    {
        SECTION("Missing GaussianSplat component")
        {
            PointCloudMesh emptyDisabled;
            emptyDisabled.addVertices(2);

            REQUIRE_THROWS_AS(
                vcl::isVertexGaussianSplatSHDegreeUniform(emptyDisabled),
                vcl::MissingComponentException);
            REQUIRE_THROWS_AS(
                vcl::requireUniformVertexGaussianSplatSHDegree(emptyDisabled),
                vcl::MissingComponentException);
            REQUIRE_THROWS_AS(
                vcl::vertexGaussianSplatSHDegree(emptyDisabled),
                vcl::MissingComponentException);
            REQUIRE_THROWS_AS(
                vcl::vertexGaussianSplatSHCoeffsCount(emptyDisabled),
                vcl::MissingComponentException);
            REQUIRE_THROWS_AS(
                (vcl::vertexGaussianSplatShapeMatrix<
                    EigenRowMatrix<ScalarType>>(emptyDisabled)),
                vcl::MissingComponentException);
            REQUIRE_THROWS_AS(
                (vcl::vertexGaussianSplatSHCoeffsMatrix<
                    EigenRowMatrix<ScalarType>>(emptyDisabled)),
                vcl::MissingComponentException);
        }

        SECTION("Empty mesh")
        {
            PointCloudMesh emptyMesh;
            emptyMesh.enableVertexGaussianSplat();

            REQUIRE(vcl::isVertexGaussianSplatSHDegreeUniform(emptyMesh));
            REQUIRE_NOTHROW(
                vcl::requireUniformVertexGaussianSplatSHDegree(emptyMesh));
            REQUIRE(vcl::vertexGaussianSplatSHDegree(emptyMesh) == vcl::UINT_NULL);
            REQUIRE(vcl::vertexGaussianSplatSHCoeffsCount(emptyMesh) == 0);

            auto shape =
                vcl::vertexGaussianSplatShapeMatrix<EigenRowMatrix<ScalarType>>(
                    emptyMesh);
            REQUIRE(shape.rows() == 0);
            REQUIRE(shape.cols() == 8);

            auto sh = vcl::vertexGaussianSplatSHCoeffsMatrix<
                EigenRowMatrix<ScalarType>>(emptyMesh);
            REQUIRE(sh.rows() == 0);
            REQUIRE(sh.cols() == 0);
        }

        SECTION("Uninitialized SH (UINT_NULL)")
        {
            PointCloudMesh noSHMesh;
            noSHMesh.enableVertexGaussianSplat();
            noSHMesh.addVertices(3);

            REQUIRE(vcl::isVertexGaussianSplatSHDegreeUniform(noSHMesh));
            REQUIRE(vcl::vertexGaussianSplatSHDegree(noSHMesh) == vcl::UINT_NULL);
            REQUIRE(vcl::vertexGaussianSplatSHCoeffsCount(noSHMesh) == 0);

            testAllShapeMatrices<ScalarType>(noSHMesh);
            testAllSHCoeffsMatrices<ScalarType>(noSHMesh, 0);
        }

        SECTION("Non-compact mesh with deleted vertex 0")
        {
            PointCloudMesh nonCompact =
                makeSyntheticGaussianSplatMesh<PointCloudMesh>(1);
            // Give vertex 0 a different SH degree, then delete vertex 0
            nonCompact.vertex(0).gaussianSplat().resizeSHCoeffs(48);
            nonCompact.deleteVertex(0);

            REQUIRE(vcl::isVertexGaussianSplatSHDegreeUniform(nonCompact));
            REQUIRE_NOTHROW(
                vcl::requireUniformVertexGaussianSplatSHDegree(nonCompact));
            REQUIRE(vcl::vertexGaussianSplatSHDegree(nonCompact) == 1);
            REQUIRE(vcl::vertexGaussianSplatSHCoeffsCount(nonCompact) == 12);

            testAllShapeMatrices<ScalarType>(nonCompact);
            testAllSHCoeffsMatrices<ScalarType>(nonCompact, 12);
        }

        SECTION("Heterogeneous SH degrees throw InconsistentMeshException")
        {
            PointCloudMesh mixed =
                makeSyntheticGaussianSplatMesh<PointCloudMesh>(0);
            mixed.vertex(1).gaussianSplat().resizeSHCoeffs(27); // degree 2

            REQUIRE_FALSE(vcl::isVertexGaussianSplatSHDegreeUniform(mixed));
            REQUIRE_THROWS_AS(
                vcl::requireUniformVertexGaussianSplatSHDegree(mixed),
                vcl::InconsistentMeshException);
            REQUIRE_THROWS_AS(
                vcl::vertexGaussianSplatSHDegree(mixed),
                vcl::InconsistentMeshException);
            REQUIRE_THROWS_AS(
                vcl::vertexGaussianSplatSHCoeffsCount(mixed),
                vcl::InconsistentMeshException);
            REQUIRE_THROWS_AS(
                (vcl::vertexGaussianSplatSHCoeffsMatrix<
                    EigenRowMatrix<ScalarType>>(mixed)),
                vcl::InconsistentMeshException);

            std::vector<ScalarType> buf(mixed.vertexCount() * 27, ScalarType(-1));
            REQUIRE_THROWS_AS(
                vcl::vertexGaussianSplatSHCoeffsToBuffer(mixed, buf.data()),
                vcl::InconsistentMeshException);
        }
    }
}
