// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include "helpers.h"

#include <vclib/algorithms/mesh/import_export/export_matrix.h>
#include <vclib/io/mesh/load_mesh.h>

#include <catch2/catch_template_test_macros.hpp>
#include <catch2/catch_test_macros.hpp>

template<typename MatrixType>
void testVertGaussianSplatShapeMatrix(const auto& tm)
{
    auto gsShape = vcl::vertexGaussianSplatShapeMatrix<MatrixType>(tm);

    REQUIRE(gsShape.rows() == tm.vertexCount());
    REQUIRE(gsShape.cols() == 8);

    for (vcl::uint i = 0; const auto& gs : tm.vertices() | vcl::views::gaussianSplats) {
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

//TODO implement?
// template<typename VectorType>
// void testVertGaussianSplatShapeVector(const auto& tm)
// {
//     auto gsShape = vcl::vertexGaussianSplatShapeVector<VectorType>(tm);

//     REQUIRE(gsShape.rows() == tm.vertexCount());

//     for (vcl::uint i = 0; const auto& gs : tm.vertices() | vcl::views::gaussianSplats) {
//         REQUIRE(gsShape[i] == gs. ???);
//         ++i;
//     }
// }

template<typename MatrixType>
void testVertGaussianSplatSHCoeffsMatrix(const auto& tm)
{
    auto gsSHCoeffs = vcl::vertexGaussianSplatSHCoeffsMatrix<MatrixType>(tm);

    REQUIRE(gsSHCoeffs.rows() == tm.vertexCount());

    for (vcl::uint i = 0; const auto& gs : tm.vertices() | vcl::views::gaussianSplats) {
        for (vcl::uint j = 0; j < gs.shCoeffs().size(); ++j) {
            REQUIRE(gsSHCoeffs(i, j) == gs.shCoeffAt(j));
        }
        ++i;
    }
}

//TODO implement?
// template<typename VectorType>
// void testVertGaussianSplatSHCoeffsVector(const auto& tm)
// {
//     auto gsSHCoeffs = vcl::vertexGaussianSplatSHCoeffsVector<VectorType>(tm);

//     REQUIRE(gsSHCoeffs.rows() == tm.vertexCount());

//     for (vcl::uint i = 0; const auto& gs : tm.vertices() | vcl::views::gaussianSplats) {
//         REQUIRE(gsSHCoeffs[i] == gs. ???);
//         ++i;
//     }
// }

TEMPLATE_TEST_CASE(
    "Export PointCloud Gaussian Splats to Matrix",
    "",
    Meshes,
    Meshesf,
    Meshes64,
    Meshes64f)
{
    using PointCloudMesh = std::tuple_element_t<3, TestType>;
    using ScalarType = double;

    vcl::LoadSettings ls;
    ls.enableOptionalComponents = true;

    PointCloudMesh tm =
        vcl::loadMesh<PointCloudMesh>(VCLIB_EXAMPLE_MESHES_PATH "/splat/cactus_142k.ply", ls);

    SECTION("Gaussian Splat Shapes...")
    {
        using Eigen8RowMatrix =
            Eigen::Matrix<ScalarType, Eigen::Dynamic, 8, Eigen::RowMajor>;
        using Eigen8ColMatrix =
            Eigen::Matrix<ScalarType, Eigen::Dynamic, 8, Eigen::ColMajor>;

        SECTION("Eigen Row Major")
        {
            testVertGaussianSplatShapeMatrix<EigenRowMatrix<ScalarType>>(tm);
        }
        SECTION("Eigen 8 Row Major")
        {
            testVertGaussianSplatShapeMatrix<Eigen8RowMatrix>(tm);
        }
        SECTION("Eigen Col Major")
        {
            testVertGaussianSplatShapeMatrix<EigenColMatrix<ScalarType>>(tm);
        }
        SECTION("Eigen 8 Col Major")
        {
            testVertGaussianSplatShapeMatrix<Eigen8ColMatrix>(tm);
        }
        //TODO implement?
        // SECTION("vcl::Array2")
        // {
        //     testVertGaussianSplatShapeVector<vcl::Array2<ScalarType>>(tm);
        // }
        // SECTION("Eigen::Vector<ScalarType>")
        // {
        //     testVertGaussianSplatShapeVector<Eigen::VectorX<ScalarType>>(tm);
        // }
        // SECTION("std::vector<ScalarType>")
        // {
        //     testVertGaussianSplatShapeVector<std::vector<ScalarType>>(tm);
        // }
        // SECTION("vcl::Vector<ScalarType>")
        // {
        //     testVertGaussianSplatShapeVector<vcl::Vector<ScalarType, -1>>(tm);
        // }
    }

    SECTION("Gaussian Splat Spherical Harmonics Coeffs...")
    {
        SECTION("Eigen Row Major")
        {
            testVertGaussianSplatSHCoeffsMatrix<EigenRowMatrix<ScalarType>>(tm);
        }
        SECTION("Eigen Col Major")
        {
            testVertGaussianSplatSHCoeffsMatrix<EigenColMatrix<ScalarType>>(tm);
        }
        //TODO implement?
        // SECTION("vcl::Array2")
        // {
        //     testVertGaussianSplatSHCoeffsVector<vcl::Array2<ScalarType>>(tm);
        // }
        // SECTION("Eigen::Vector<ScalarType>")
        // {
        //     testVertGaussianSplatSHCoeffsVector<Eigen::VectorX<ScalarType>>(tm);
        // }
        // SECTION("std::vector<ScalarType>")
        // {
        //     testVertGaussianSplatSHCoeffsVector<std::vector<ScalarType>>(tm);
        // }
        // SECTION("vcl::Vector<ScalarType>")
        // {
        //     testVertGaussianSplatSHCoeffsVector<vcl::Vector<ScalarType, -1>>(tm);
        // }
    }
}
