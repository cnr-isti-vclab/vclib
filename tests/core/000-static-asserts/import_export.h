// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef IMPORT_EXPORT_H
#define IMPORT_EXPORT_H

#include <vclib/algorithms/mesh/import_export.h>
#include <vclib/meshes.h>

#include <string>
#include <type_traits>
#include <utility>

namespace import_export_static_asserts_detail {

template<typename M>
concept CanMapVertexPositions =
    requires (M&& m) { vcl::vertexPositionsMatrixMap(std::forward<M>(m)); };

template<typename M>
concept CanMapFaceVertexIndices =
    requires (M&& m) { vcl::faceVertexIndicesMatrixMap(std::forward<M>(m)); };

template<typename M>
concept CanMapEdgeVertexIndices =
    requires (M&& m) { vcl::edgeVertexIndicesMatrixMap(std::forward<M>(m)); };

template<typename M, typename T>
concept CanMapVertexCustomVector = requires (M&& m, const std::string& s) {
    vcl::vertexCustomComponentVectorMap<T>(std::forward<M>(m), s);
};

template<typename M, typename T>
concept CanMapVertexCustomMatrix = requires (M&& m, const std::string& s) {
    vcl::vertexCustomComponentMatrixMap<T>(std::forward<M>(m), s);
};

} // namespace import_export_static_asserts_detail

inline void importExportStaticAsserts()
{
    using namespace vcl;

    using RowMatX3d = Eigen::Matrix<double, Eigen::Dynamic, 3, Eigen::RowMajor>;
    using RowMatX3f = Eigen::Matrix<float, Eigen::Dynamic, 3, Eigen::RowMajor>;
    using RowMatX2d = Eigen::Matrix<double, Eigen::Dynamic, 2, Eigen::RowMajor>;
    using RowMatX3u = Eigen::Matrix<uint, Eigen::Dynamic, 3, Eigen::RowMajor>;
    using RowMatX3u64 =
        Eigen::Matrix<uint64_t, Eigen::Dynamic, 3, Eigen::RowMajor>;
    using RowMatX2u = Eigen::Matrix<uint, Eigen::Dynamic, 2, Eigen::RowMajor>;
    using RowMatX4u8 =
        Eigen::Matrix<uint8_t, Eigen::Dynamic, 4, Eigen::RowMajor>;

    // Positions
    static_assert(std::same_as<
                  decltype(vertexPositionsMatrixMap(std::declval<TriMesh&>())),
                  Eigen::Map<RowMatX3d>>);
    static_assert(
        std::same_as<
            decltype(vertexPositionsMatrixMap(std::declval<const TriMesh&>())),
            Eigen::Map<const RowMatX3d>>);
    static_assert(std::same_as<
                  decltype(vertexPositionsMatrixMap(std::declval<TriMeshf&>())),
                  Eigen::Map<RowMatX3f>>);
    static_assert(std::same_as<
                  decltype(vertexPositionsMatrixMap(std::declval<PolyMesh&>())),
                  Eigen::Map<RowMatX3d>>);

    // Face & Edge vertex indices
    static_assert(
        std::same_as<
            decltype(faceVertexIndicesMatrixMap(std::declval<TriMesh&>())),
            Eigen::Map<RowMatX3u>>);
    static_assert(std::same_as<
                  decltype(faceVertexIndicesMatrixMap(
                      std::declval<const TriMesh64&>())),
                  Eigen::Map<const RowMatX3u64>>);
    static_assert(
        std::same_as<
            decltype(edgeVertexIndicesMatrixMap(std::declval<EdgeMesh&>())),
            Eigen::Map<RowMatX2u>>);
    static_assert(std::same_as<
                  decltype(edgeVertexIndicesMatrixMap(
                      std::declval<const EdgeMesh&>())),
                  Eigen::Map<const RowMatX2u>>);

    // Normals
    static_assert(std::same_as<
                  decltype(vertexNormalsMatrixMap(std::declval<TriMesh&>())),
                  Eigen::Map<RowMatX3d>>);
    static_assert(
        std::same_as<
            decltype(faceNormalsMatrixMap(std::declval<const TriMesh&>())),
            Eigen::Map<const RowMatX3d>>);
    static_assert(std::same_as<
                  decltype(edgeNormalsMatrixMap(std::declval<EdgeMeshf&>())),
                  Eigen::Map<RowMatX3f>>);

    // Colors
    static_assert(std::same_as<
                  decltype(vertexColorsMatrixMap(std::declval<TriMesh&>())),
                  Eigen::Map<RowMatX4u8>>);
    static_assert(std::same_as<
                  decltype(faceColorsMatrixMap(std::declval<const TriMesh&>())),
                  Eigen::Map<const RowMatX4u8>>);
    static_assert(std::same_as<
                  decltype(edgeColorsMatrixMap(std::declval<EdgeMesh&>())),
                  Eigen::Map<RowMatX4u8>>);

    // Quality
    static_assert(std::same_as<
                  decltype(vertexQualityVectorMap(std::declval<TriMesh&>())),
                  Eigen::Map<Eigen::Matrix<double, Eigen::Dynamic, 1>>>);
    static_assert(
        std::same_as<
            decltype(faceQualityVectorMap(std::declval<const TriMeshf&>())),
            Eigen::Map<const Eigen::Matrix<float, Eigen::Dynamic, 1>>>);
    static_assert(std::same_as<
                  decltype(edgeQualityVectorMap(std::declval<EdgeMesh&>())),
                  Eigen::Map<Eigen::Matrix<double, Eigen::Dynamic, 1>>>);

    // TexCoords & Material indices
    static_assert(std::same_as<
                  decltype(vertexTexCoordsMatrixMap(std::declval<TriMesh&>())),
                  Eigen::Map<RowMatX2d>>);
    static_assert(
        std::same_as<
            decltype(vertexTexCoordsMatrixMap(std::declval<const TriMesh&>())),
            Eigen::Map<const RowMatX2d>>);
    static_assert(
        std::same_as<
            decltype(vertexMaterialIndicesVectorMap(std::declval<TriMesh&>())),
            Eigen::Map<Eigen::Matrix<ushort, Eigen::Dynamic, 1>>>);
    static_assert(std::same_as<
                  decltype(faceMaterialIndicesVectorMap(
                      std::declval<const TriMesh&>())),
                  Eigen::Map<const Eigen::Matrix<ushort, Eigen::Dynamic, 1>>>);

    // Custom components
    static_assert(
        std::same_as<
            decltype(vertexCustomComponentVectorMap<double>(
                std::declval<TriMesh&>(), std::declval<const std::string&>())),
            Eigen::Map<Eigen::Matrix<double, Eigen::Dynamic, 1>>>);
    static_assert(
        std::same_as<
            decltype(vertexCustomComponentVectorMap<const double>(
                std::declval<TriMesh&>(), std::declval<const std::string&>())),
            Eigen::Map<const Eigen::Matrix<double, Eigen::Dynamic, 1>>>);
    static_assert(std::same_as<
                  decltype(vertexCustomComponentVectorMap<bool>(
                      std::declval<const TriMesh&>(),
                      std::declval<const std::string&>())),
                  Eigen::Map<const Eigen::Matrix<bool, Eigen::Dynamic, 1>>>);
    static_assert(
        std::same_as<
            decltype(faceCustomComponentMatrixMap<Point3f>(
                std::declval<TriMesh&>(), std::declval<const std::string&>())),
            Eigen::Map<RowMatX3f>>);
    static_assert(std::same_as<
                  decltype(vertexCustomComponentMatrixMap<Color>(
                      std::declval<const TriMesh&>(),
                      std::declval<const std::string&>())),
                  Eigen::Map<const RowMatX4u8>>);
    static_assert(
        std::same_as<
            decltype(edgeCustomComponentMatrixMap<TexCoordd>(
                std::declval<EdgeMesh&>(), std::declval<const std::string&>())),
            Eigen::Map<RowMatX2d>>);

    // Negative concept checks: rvalues rejected, dynamic polygons rejected,
    // invalid custom component types rejected
    using namespace import_export_static_asserts_detail;
    static_assert(CanMapVertexPositions<TriMesh&>);
    static_assert(CanMapVertexPositions<const TriMesh&>);
    static_assert(!CanMapVertexPositions<TriMesh>);
    static_assert(CanMapFaceVertexIndices<TriMesh&>);
    static_assert(!CanMapFaceVertexIndices<TriMesh>);
    static_assert(
        !CanMapFaceVertexIndices<PolyMesh&>,
        "PolyMesh has dynamic face sizes and must not allow "
        "faceVertexIndicesMatrixMap");
    static_assert(CanMapEdgeVertexIndices<EdgeMesh&>);
    static_assert(!CanMapEdgeVertexIndices<EdgeMesh>);
    static_assert(!CanMapVertexCustomVector<TriMesh&, std::string>);
    static_assert(!CanMapVertexCustomMatrix<TriMesh&, int>);
}

#endif // IMPORT_EXPORT_H
