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

    std::vector<std::string> files = {
        VCLIB_EXAMPLE_MESHES_PATH "/splat/12019_sh0.ply",
        VCLIB_EXAMPLE_MESHES_PATH "/splat/cactus_142k_sh1.ply",
        VCLIB_EXAMPLE_MESHES_PATH "/splat/cactus_142k_sh2.ply",
        VCLIB_EXAMPLE_MESHES_PATH "/splat/cactus_142k.ply"
    };

    // Degree 0
    {
        PointCloudMesh tm0 =
            vcl::loadMesh<PointCloudMesh>(VCLIB_EXAMPLE_MESHES_PATH "/splat/12019_sh0.ply", ls);

        SECTION("Gaussian Splat Shapes...")
        {
            using Eigen8RowMatrix =
                Eigen::Matrix<ScalarType, Eigen::Dynamic, 8, Eigen::RowMajor>;
            using Eigen8ColMatrix =
                Eigen::Matrix<ScalarType, Eigen::Dynamic, 8, Eigen::ColMajor>;

            SECTION("Eigen Row Major")
            {
                testVertGaussianSplatShapeMatrix<EigenRowMatrix<ScalarType>>(tm0);
            }
            SECTION("Eigen 8 Row Major")
            {
                testVertGaussianSplatShapeMatrix<Eigen8RowMatrix>(tm0);
            }
            SECTION("Eigen Col Major")
            {
                testVertGaussianSplatShapeMatrix<EigenColMatrix<ScalarType>>(tm0);
            }
            SECTION("Eigen 8 Col Major")
            {
                testVertGaussianSplatShapeMatrix<Eigen8ColMatrix>(tm0);
            }
            //TODO implement?
            // SECTION("vcl::Array2")
            // {
            //     testVertGaussianSplatShapeVector<vcl::Array2<ScalarType>>(tm0);
            // }
            // SECTION("Eigen::Vector<ScalarType>")
            // {
            //     testVertGaussianSplatShapeVector<Eigen::VectorX<ScalarType>>(tm0);
            // }
            // SECTION("std::vector<ScalarType>")
            // {
            //     testVertGaussianSplatShapeVector<std::vector<ScalarType>>(tm0);
            // }
            // SECTION("vcl::Vector<ScalarType>")
            // {
            //     testVertGaussianSplatShapeVector<vcl::Vector<ScalarType, -1>>(tm0);
            // }
        }

        SECTION("Gaussian Splat Spherical Harmonics Coeffs...")
        {
            SECTION("Eigen Row Major")
            {
                testVertGaussianSplatSHCoeffsMatrix<EigenRowMatrix<ScalarType>>(tm0);
            }
            SECTION("Eigen Col Major")
            {
                testVertGaussianSplatSHCoeffsMatrix<EigenColMatrix<ScalarType>>(tm0);
            }
            //TODO implement?
            // SECTION("vcl::Array2")
            // {
            //     testVertGaussianSplatSHCoeffsVector<vcl::Array2<ScalarType>>(tm0);
            // }
            // SECTION("Eigen::Vector<ScalarType>")
            // {
            //     testVertGaussianSplatSHCoeffsVector<Eigen::VectorX<ScalarType>>(tm0);
            // }
            // SECTION("std::vector<ScalarType>")
            // {
            //     testVertGaussianSplatSHCoeffsVector<std::vector<ScalarType>>(tm0);
            // }
            // SECTION("vcl::Vector<ScalarType>")
            // {
            //     testVertGaussianSplatSHCoeffsVector<vcl::Vector<ScalarType, -1>>(tm0);
            // }
        }
    }

    // Degree 1
    {
        PointCloudMesh tm1 =
            vcl::loadMesh<PointCloudMesh>(VCLIB_EXAMPLE_MESHES_PATH "/splat/cactus_142k_sh1.ply", ls);

        SECTION("Gaussian Splat Shapes...")
        {
            using Eigen8RowMatrix =
                Eigen::Matrix<ScalarType, Eigen::Dynamic, 8, Eigen::RowMajor>;
            using Eigen8ColMatrix =
                Eigen::Matrix<ScalarType, Eigen::Dynamic, 8, Eigen::ColMajor>;

            SECTION("Eigen Row Major")
            {
                testVertGaussianSplatShapeMatrix<EigenRowMatrix<ScalarType>>(tm1);
            }
            SECTION("Eigen 8 Row Major")
            {
                testVertGaussianSplatShapeMatrix<Eigen8RowMatrix>(tm1);
            }
            SECTION("Eigen Col Major")
            {
                testVertGaussianSplatShapeMatrix<EigenColMatrix<ScalarType>>(tm1);
            }
            SECTION("Eigen 8 Col Major")
            {
                testVertGaussianSplatShapeMatrix<Eigen8ColMatrix>(tm1);
            }
            //TODO implement?
            // SECTION("vcl::Array2")
            // {
            //     testVertGaussianSplatShapeVector<vcl::Array2<ScalarType>>(tm1);
            // }
            // SECTION("Eigen::Vector<ScalarType>")
            // {
            //     testVertGaussianSplatShapeVector<Eigen::VectorX<ScalarType>>(tm1);
            // }
            // SECTION("std::vector<ScalarType>")
            // {
            //     testVertGaussianSplatShapeVector<std::vector<ScalarType>>(tm1);
            // }
            // SECTION("vcl::Vector<ScalarType>")
            // {
            //     testVertGaussianSplatShapeVector<vcl::Vector<ScalarType, -1>>(tm1);
            // }
        }

        SECTION("Gaussian Splat Spherical Harmonics Coeffs...")
        {
            SECTION("Eigen Row Major")
            {
                testVertGaussianSplatSHCoeffsMatrix<EigenRowMatrix<ScalarType>>(tm1);
            }
            SECTION("Eigen Col Major")
            {
                testVertGaussianSplatSHCoeffsMatrix<EigenColMatrix<ScalarType>>(tm1);
            }
            //TODO implement?
            // SECTION("vcl::Array2")
            // {
            //     testVertGaussianSplatSHCoeffsVector<vcl::Array2<ScalarType>>(tm1);
            // }
            // SECTION("Eigen::Vector<ScalarType>")
            // {
            //     testVertGaussianSplatSHCoeffsVector<Eigen::VectorX<ScalarType>>(tm1);
            // }
            // SECTION("std::vector<ScalarType>")
            // {
            //     testVertGaussianSplatSHCoeffsVector<std::vector<ScalarType>>(tm1);
            // }
            // SECTION("vcl::Vector<ScalarType>")
            // {
            //     testVertGaussianSplatSHCoeffsVector<vcl::Vector<ScalarType, -1>>(tm1);
            // }
        }
    }

    // Degree 2
    {
        PointCloudMesh tm2 =
            vcl::loadMesh<PointCloudMesh>(VCLIB_EXAMPLE_MESHES_PATH "/splat/cactus_142k_sh2.ply", ls);

        SECTION("Gaussian Splat Shapes...")
        {
            using Eigen8RowMatrix =
                Eigen::Matrix<ScalarType, Eigen::Dynamic, 8, Eigen::RowMajor>;
            using Eigen8ColMatrix =
                Eigen::Matrix<ScalarType, Eigen::Dynamic, 8, Eigen::ColMajor>;

            SECTION("Eigen Row Major")
            {
                testVertGaussianSplatShapeMatrix<EigenRowMatrix<ScalarType>>(tm2);
            }
            SECTION("Eigen 8 Row Major")
            {
                testVertGaussianSplatShapeMatrix<Eigen8RowMatrix>(tm2);
            }
            SECTION("Eigen Col Major")
            {
                testVertGaussianSplatShapeMatrix<EigenColMatrix<ScalarType>>(tm2);
            }
            SECTION("Eigen 8 Col Major")
            {
                testVertGaussianSplatShapeMatrix<Eigen8ColMatrix>(tm2);
            }
            //TODO implement?
            // SECTION("vcl::Array2")
            // {
            //     testVertGaussianSplatShapeVector<vcl::Array2<ScalarType>>(tm2);
            // }
            // SECTION("Eigen::Vector<ScalarType>")
            // {
            //     testVertGaussianSplatShapeVector<Eigen::VectorX<ScalarType>>(tm2);
            // }
            // SECTION("std::vector<ScalarType>")
            // {
            //     testVertGaussianSplatShapeVector<std::vector<ScalarType>>(tm2);
            // }
            // SECTION("vcl::Vector<ScalarType>")
            // {
            //     testVertGaussianSplatShapeVector<vcl::Vector<ScalarType, -1>>(tm2);
            // }
        }

        SECTION("Gaussian Splat Spherical Harmonics Coeffs...")
        {
            SECTION("Eigen Row Major")
            {
                testVertGaussianSplatSHCoeffsMatrix<EigenRowMatrix<ScalarType>>(tm2);
            }
            SECTION("Eigen Col Major")
            {
                testVertGaussianSplatSHCoeffsMatrix<EigenColMatrix<ScalarType>>(tm2);
            }
            //TODO implement?
            // SECTION("vcl::Array2")
            // {
            //     testVertGaussianSplatSHCoeffsVector<vcl::Array2<ScalarType>>(tm2);
            // }
            // SECTION("Eigen::Vector<ScalarType>")
            // {
            //     testVertGaussianSplatSHCoeffsVector<Eigen::VectorX<ScalarType>>(tm2);
            // }
            // SECTION("std::vector<ScalarType>")
            // {
            //     testVertGaussianSplatSHCoeffsVector<std::vector<ScalarType>>(tm2);
            // }
            // SECTION("vcl::Vector<ScalarType>")
            // {
            //     testVertGaussianSplatSHCoeffsVector<vcl::Vector<ScalarType, -1>>(tm2);
            // }
        }
    }

    // Degree 3
    {
        PointCloudMesh tm3 =
            vcl::loadMesh<PointCloudMesh>(VCLIB_EXAMPLE_MESHES_PATH "/splat/cactus_142k.ply", ls);

        SECTION("Gaussian Splat Shapes...")
        {
            using Eigen8RowMatrix =
                Eigen::Matrix<ScalarType, Eigen::Dynamic, 8, Eigen::RowMajor>;
            using Eigen8ColMatrix =
                Eigen::Matrix<ScalarType, Eigen::Dynamic, 8, Eigen::ColMajor>;

            SECTION("Eigen Row Major")
            {
                testVertGaussianSplatShapeMatrix<EigenRowMatrix<ScalarType>>(tm3);
            }
            SECTION("Eigen 8 Row Major")
            {
                testVertGaussianSplatShapeMatrix<Eigen8RowMatrix>(tm3);
            }
            SECTION("Eigen Col Major")
            {
                testVertGaussianSplatShapeMatrix<EigenColMatrix<ScalarType>>(tm3);
            }
            SECTION("Eigen 8 Col Major")
            {
                testVertGaussianSplatShapeMatrix<Eigen8ColMatrix>(tm3);
            }
            //TODO implement?
            // SECTION("vcl::Array2")
            // {
            //     testVertGaussianSplatShapeVector<vcl::Array2<ScalarType>>(tm3);
            // }
            // SECTION("Eigen::Vector<ScalarType>")
            // {
            //     testVertGaussianSplatShapeVector<Eigen::VectorX<ScalarType>>(tm3);
            // }
            // SECTION("std::vector<ScalarType>")
            // {
            //     testVertGaussianSplatShapeVector<std::vector<ScalarType>>(tm3);
            // }
            // SECTION("vcl::Vector<ScalarType>")
            // {
            //     testVertGaussianSplatShapeVector<vcl::Vector<ScalarType, -1>>(tm3);
            // }
        }

        SECTION("Gaussian Splat Spherical Harmonics Coeffs...")
        {
            SECTION("Eigen Row Major")
            {
                testVertGaussianSplatSHCoeffsMatrix<EigenRowMatrix<ScalarType>>(tm3);
            }
            SECTION("Eigen Col Major")
            {
                testVertGaussianSplatSHCoeffsMatrix<EigenColMatrix<ScalarType>>(tm3);
            }
            //TODO implement?
            // SECTION("vcl::Array2")
            // {
            //     testVertGaussianSplatSHCoeffsVector<vcl::Array2<ScalarType>>(tm3);
            // }
            // SECTION("Eigen::Vector<ScalarType>")
            // {
            //     testVertGaussianSplatSHCoeffsVector<Eigen::VectorX<ScalarType>>(tm3);
            // }
            // SECTION("std::vector<ScalarType>")
            // {
            //     testVertGaussianSplatSHCoeffsVector<std::vector<ScalarType>>(tm3);
            // }
            // SECTION("vcl::Vector<ScalarType>")
            // {
            //     testVertGaussianSplatSHCoeffsVector<vcl::Vector<ScalarType, -1>>(tm3);
            // }
        }
    }
}
