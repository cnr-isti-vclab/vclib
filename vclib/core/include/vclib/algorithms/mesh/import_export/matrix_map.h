// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_ALGORITHMS_MESH_IMPORT_EXPORT_MATRIX_MAP_H
#define VCL_ALGORITHMS_MESH_IMPORT_EXPORT_MATRIX_MAP_H

#include <vclib/mesh.h>
#include <vclib/space/core.h>

#include <Eigen/Core>

#include <string>
#include <type_traits>

/**
 * @defgroup matrix_map Zero-Copy Eigen Matrix Map Algorithms
 *
 * @ingroup import_export
 *
 * @brief Zero-copy `Eigen::Map` views over contiguous mesh component columns.
 *
 * These functions expose the internal Structure-of-Arrays (SoA) buffers of a
 * compact mesh directly as `Eigen::Map` objects without allocating or copying
 * memory. Multi-column maps use `Eigen::RowMajor` storage matching the
 * contiguous per-element layout of VCLib's components; 1D vector maps use
 * standard column-vector layout (`Eigen::Matrix<Scalar, Eigen::Dynamic, 1>`).
 *
 * Passing a mutable mesh lvalue yields a mutable `Eigen::Map` (allowing
 * in-place edits), whereas passing a `const` mesh yields a read-only
 * `Eigen::Map<const ...>`. Temporary rvalue meshes are rejected at compile time
 * to prevent dangling views.
 *
 * @warning Any operation that reallocates or invalidates the underlying mesh
 * container (e.g. adding elements, resizing, compacting, or disabling/deleting
 * the mapped component) invalidates the returned `Eigen::Map`.
 */

namespace vcl {

namespace detail {

template<typename Scalar, int Cols, bool IsConst>
using EigenMatrixMapType = std::conditional_t<
    IsConst,
    Eigen::Map<const Eigen::Matrix<
        Scalar,
        Eigen::Dynamic,
        Cols,
        (Cols == 1 ? Eigen::ColMajor : Eigen::RowMajor)>>,
    Eigen::Map<Eigen::Matrix<
        Scalar,
        Eigen::Dynamic,
        Cols,
        (Cols == 1 ? Eigen::ColMajor : Eigen::RowMajor)>>>;

} // namespace detail

/**
 * @brief Returns a zero-copy `#V x DIM` row-major `Eigen::Map` over the vertex
 * positions of a compact mesh.
 *
 * If `mesh` is non-`const`, the returned map allows in-place modification of
 * the vertex positions. If `mesh` is `const`, a read-only map is returned.
 *
 * Usage example:
 *
 * @code{.cpp}
 * auto V = vcl::vertexPositionsMatrixMap(myMesh);
 * V.rowwise() += Eigen::RowVector3d(1.0, 0.0, 0.0);
 * @endcode
 *
 * @throws vcl::MissingCompactnessException if the vertex container is not
 * compact.
 *
 * @tparam MeshType: The type of the mesh, must satisfy `MeshConcept`.
 * @param[in,out] mesh: The input mesh (must be an lvalue).
 * @return A zero-copy `Eigen::Map` viewing the vertex positions buffer.
 *
 * @ingroup matrix_map
 */
template<MeshConcept MeshType>
auto vertexPositionsMatrixMap(MeshType& mesh)
{
    auto span = mesh.vertices().positions().span();

    using PositionType = typename decltype(span)::value_type;
    using Scalar       = typename PositionType::ScalarType;
    constexpr int DIM  = PositionType::DIM;
    using MapType =
        detail::EigenMatrixMapType<Scalar, DIM, std::is_const_v<MeshType>>;

    auto* ptr = span.empty() ? nullptr : span[0].data();
    return MapType(ptr, static_cast<Eigen::Index>(span.size()), DIM);
}

/**
 * @brief Returns a zero-copy `#F x N` row-major `Eigen::Map` over the vertex
 * indices of the faces of a compact mesh with fixed-size faces (e.g. triangle
 * or quad meshes).
 *
 * Both the vertex container and the face container must be compact so that the
 * exposed vertex indices match compact vertex row indices `[0, #V - 1]` and no
 * deleted faces appear in the map.
 *
 * @throws vcl::MissingCompactnessException if either the vertex container or
 * the face container is not compact.
 *
 * @tparam MeshType: A face mesh with static vertex references per face.
 * @param[in,out] mesh: The input mesh (must be an lvalue).
 * @return A zero-copy `Eigen::Map` viewing the face vertex indices buffer.
 *
 * @ingroup matrix_map
 */
template<FaceMeshConcept MeshType>
requires comp::HasStaticVertexReferences<FaceType<MeshType>>
auto faceVertexIndicesMatrixMap(MeshType& mesh)
{
    requireVertexCompactness(mesh);
    auto span = mesh.faces().vertexIndices().span();

    using Index      = IndexType<MeshType>;
    constexpr int VC = FaceType<MeshType>::VERTEX_COUNT;
    using MapType =
        detail::EigenMatrixMapType<Index, VC, std::is_const_v<MeshType>>;

    auto* ptr = span.empty() ? nullptr : span[0].data();
    return MapType(ptr, static_cast<Eigen::Index>(span.size()), VC);
}

/**
 * @brief Returns a zero-copy `#E x 2` row-major `Eigen::Map` over the vertex
 * indices of the edges of a compact edge mesh.
 *
 * Both the vertex container and the edge container must be compact so that the
 * exposed vertex indices match compact vertex row indices `[0, #V - 1]` and no
 * deleted edges appear in the map.
 *
 * @throws vcl::MissingCompactnessException if either the vertex container or
 * the edge container is not compact.
 *
 * @tparam MeshType: An edge mesh satisfying `EdgeMeshConcept`.
 * @param[in,out] mesh: The input mesh (must be an lvalue).
 * @return A zero-copy `Eigen::Map` viewing the edge vertex indices buffer.
 *
 * @ingroup matrix_map
 */
template<EdgeMeshConcept MeshType>
auto edgeVertexIndicesMatrixMap(MeshType& mesh)
{
    requireVertexCompactness(mesh);
    auto span = mesh.edges().vertexIndices().span();

    using Index      = IndexType<MeshType>;
    constexpr int VC = EdgeType<MeshType>::VERTEX_COUNT;
    using MapType =
        detail::EigenMatrixMapType<Index, VC, std::is_const_v<MeshType>>;

    auto* ptr = span.empty() ? nullptr : span[0].data();
    return MapType(ptr, static_cast<Eigen::Index>(span.size()), VC);
}

/**
 * @brief Returns a zero-copy `#E x DIM` row-major `Eigen::Map` over the normals
 * of the elements identified by `ELEM_ID` of a compact mesh.
 *
 * @throws vcl::MissingComponentException if the per-element normal component is
 * not enabled.
 * @throws vcl::MissingCompactnessException if the element container is not
 * compact.
 *
 * @tparam ELEM_ID: The ID of the element container.
 * @tparam MeshType: The type of the mesh.
 * @param[in,out] mesh: The input mesh (must be an lvalue).
 * @return A zero-copy `Eigen::Map` viewing the element normals buffer.
 *
 * @ingroup matrix_map
 */
template<ElemId ELEM_ID, MeshConcept MeshType>
requires HasElementComponent<MeshType, ELEM_ID, CompId::NORMAL>
auto elementNormalsMatrixMap(MeshType& mesh)
{
    requireElementComponent<ELEM_ID, CompId::NORMAL>(mesh);
    auto span = mesh.template elements<ELEM_ID>().normals().span();

    using NormalType  = typename decltype(span)::value_type;
    using Scalar      = typename NormalType::ScalarType;
    constexpr int DIM = NormalType::DIM;
    using MapType =
        detail::EigenMatrixMapType<Scalar, DIM, std::is_const_v<MeshType>>;

    auto* ptr = span.empty() ? nullptr : span[0].data();
    return MapType(ptr, static_cast<Eigen::Index>(span.size()), DIM);
}

/**
 * @brief Returns a zero-copy `#V x DIM` row-major `Eigen::Map` over the vertex
 * normals of a compact mesh.
 *
 * @throws vcl::MissingComponentException if vertex normals are not enabled.
 * @throws vcl::MissingCompactnessException if the vertex container is not
 * compact.
 *
 * @ingroup matrix_map
 */
template<MeshConcept MeshType>
requires HasVertexNormal<MeshType>
auto vertexNormalsMatrixMap(MeshType& mesh)
{
    return elementNormalsMatrixMap<ElemId::VERTEX>(mesh);
}

/**
 * @brief Returns a zero-copy `#F x DIM` row-major `Eigen::Map` over the face
 * normals of a compact mesh.
 *
 * @throws vcl::MissingComponentException if face normals are not enabled.
 * @throws vcl::MissingCompactnessException if the face container is not
 * compact.
 *
 * @ingroup matrix_map
 */
template<FaceMeshConcept MeshType>
requires HasFaceNormal<MeshType>
auto faceNormalsMatrixMap(MeshType& mesh)
{
    return elementNormalsMatrixMap<ElemId::FACE>(mesh);
}

/**
 * @brief Returns a zero-copy `#E x DIM` row-major `Eigen::Map` over the edge
 * normals of a compact mesh.
 *
 * @throws vcl::MissingComponentException if edge normals are not enabled.
 * @throws vcl::MissingCompactnessException if the edge container is not
 * compact.
 *
 * @ingroup matrix_map
 */
template<EdgeMeshConcept MeshType>
requires HasEdgeNormal<MeshType>
auto edgeNormalsMatrixMap(MeshType& mesh)
{
    return elementNormalsMatrixMap<ElemId::EDGE>(mesh);
}

/**
 * @brief Returns a zero-copy `#E x 4` row-major `Eigen::Map` of `uint8_t` RGBA
 * channels `[0, 255]` over the colors of the elements identified by `ELEM_ID`
 * of a compact mesh.
 *
 * @throws vcl::MissingComponentException if the per-element color component is
 * not enabled.
 * @throws vcl::MissingCompactnessException if the element container is not
 * compact.
 *
 * @tparam ELEM_ID: The ID of the element container.
 * @tparam MeshType: The type of the mesh.
 * @param[in,out] mesh: The input mesh (must be an lvalue).
 * @return A zero-copy `Eigen::Map` viewing the element RGBA colors buffer.
 *
 * @ingroup matrix_map
 */
template<ElemId ELEM_ID, MeshConcept MeshType>
requires HasElementComponent<MeshType, ELEM_ID, CompId::COLOR>
auto elementColorsMatrixMap(MeshType& mesh)
{
    requireElementComponent<ELEM_ID, CompId::COLOR>(mesh);
    auto span = mesh.template elements<ELEM_ID>().colors().span();

    using MapType =
        detail::EigenMatrixMapType<uint8_t, 4, std::is_const_v<MeshType>>;

    auto* ptr = span.empty() ? nullptr : span[0].data();
    return MapType(ptr, static_cast<Eigen::Index>(span.size()), 4);
}

/**
 * @brief Returns a zero-copy `#V x 4` row-major `Eigen::Map` of `uint8_t` RGBA
 * channels over the vertex colors of a compact mesh.
 *
 * @throws vcl::MissingComponentException if vertex colors are not enabled.
 * @throws vcl::MissingCompactnessException if the vertex container is not
 * compact.
 *
 * @ingroup matrix_map
 */
template<MeshConcept MeshType>
requires HasVertexColor<MeshType>
auto vertexColorsMatrixMap(MeshType& mesh)
{
    return elementColorsMatrixMap<ElemId::VERTEX>(mesh);
}

/**
 * @brief Returns a zero-copy `#F x 4` row-major `Eigen::Map` of `uint8_t` RGBA
 * channels over the face colors of a compact mesh.
 *
 * @throws vcl::MissingComponentException if face colors are not enabled.
 * @throws vcl::MissingCompactnessException if the face container is not
 * compact.
 *
 * @ingroup matrix_map
 */
template<FaceMeshConcept MeshType>
requires HasFaceColor<MeshType>
auto faceColorsMatrixMap(MeshType& mesh)
{
    return elementColorsMatrixMap<ElemId::FACE>(mesh);
}

/**
 * @brief Returns a zero-copy `#E x 4` row-major `Eigen::Map` of `uint8_t` RGBA
 * channels over the edge colors of a compact mesh.
 *
 * @throws vcl::MissingComponentException if edge colors are not enabled.
 * @throws vcl::MissingCompactnessException if the edge container is not
 * compact.
 *
 * @ingroup matrix_map
 */
template<EdgeMeshConcept MeshType>
requires HasEdgeColor<MeshType>
auto edgeColorsMatrixMap(MeshType& mesh)
{
    return elementColorsMatrixMap<ElemId::EDGE>(mesh);
}

/**
 * @brief Returns a zero-copy `#E x 1` `Eigen::Map` over the quality values of
 * the elements identified by `ELEM_ID` of a compact mesh.
 *
 * @throws vcl::MissingComponentException if the per-element quality component
 * is not enabled.
 * @throws vcl::MissingCompactnessException if the element container is not
 * compact.
 *
 * @tparam ELEM_ID: The ID of the element container.
 * @tparam MeshType: The type of the mesh.
 * @param[in,out] mesh: The input mesh (must be an lvalue).
 * @return A zero-copy `Eigen::Map` viewing the element quality vector.
 *
 * @ingroup matrix_map
 */
template<ElemId ELEM_ID, MeshConcept MeshType>
requires HasElementComponent<MeshType, ELEM_ID, CompId::QUALITY>
auto elementQualityVectorMap(MeshType& mesh)
{
    requireElementComponent<ELEM_ID, CompId::QUALITY>(mesh);
    auto span = mesh.template elements<ELEM_ID>().qualities().span();

    using Scalar = typename decltype(span)::value_type;
    using MapType =
        detail::EigenMatrixMapType<Scalar, 1, std::is_const_v<MeshType>>;

    auto* ptr = span.empty() ? nullptr : span.data();
    return MapType(ptr, static_cast<Eigen::Index>(span.size()));
}

/**
 * @brief Returns a zero-copy `#V x 1` `Eigen::Map` over the vertex quality
 * values of a compact mesh.
 *
 * @throws vcl::MissingComponentException if vertex quality is not enabled.
 * @throws vcl::MissingCompactnessException if the vertex container is not
 * compact.
 *
 * @ingroup matrix_map
 */
template<MeshConcept MeshType>
requires HasVertexQuality<MeshType>
auto vertexQualityVectorMap(MeshType& mesh)
{
    return elementQualityVectorMap<ElemId::VERTEX>(mesh);
}

/**
 * @brief Returns a zero-copy `#F x 1` `Eigen::Map` over the face quality
 * values of a compact mesh.
 *
 * @throws vcl::MissingComponentException if face quality is not enabled.
 * @throws vcl::MissingCompactnessException if the face container is not
 * compact.
 *
 * @ingroup matrix_map
 */
template<FaceMeshConcept MeshType>
requires HasFaceQuality<MeshType>
auto faceQualityVectorMap(MeshType& mesh)
{
    return elementQualityVectorMap<ElemId::FACE>(mesh);
}

/**
 * @brief Returns a zero-copy `#E x 1` `Eigen::Map` over the edge quality
 * values of a compact mesh.
 *
 * @throws vcl::MissingComponentException if edge quality is not enabled.
 * @throws vcl::MissingCompactnessException if the edge container is not
 * compact.
 *
 * @ingroup matrix_map
 */
template<EdgeMeshConcept MeshType>
requires HasEdgeQuality<MeshType>
auto edgeQualityVectorMap(MeshType& mesh)
{
    return elementQualityVectorMap<ElemId::EDGE>(mesh);
}

/**
 * @brief Returns a zero-copy `#V x 2` row-major `Eigen::Map` over the vertex
 * texture coordinates `[u, v]` of a compact mesh.
 *
 * @throws vcl::MissingComponentException if vertex texture coordinates are not
 * enabled.
 * @throws vcl::MissingCompactnessException if the vertex container is not
 * compact.
 *
 * @tparam MeshType: The type of the mesh.
 * @param[in,out] mesh: The input mesh (must be an lvalue).
 * @return A zero-copy `Eigen::Map` viewing the vertex texture coordinates.
 *
 * @ingroup matrix_map
 */
template<MeshConcept MeshType>
requires HasVertexTexCoord<MeshType>
auto vertexTexCoordsMatrixMap(MeshType& mesh)
{
    requireVertexTexCoord(mesh);
    auto span = mesh.vertices().texCoords().span();

    using TexCoordType = typename decltype(span)::value_type;
    using Scalar       = typename TexCoordType::ScalarType;
    using MapType =
        detail::EigenMatrixMapType<Scalar, 2, std::is_const_v<MeshType>>;

    auto* ptr = span.empty() ? nullptr : span[0].data();
    return MapType(ptr, static_cast<Eigen::Index>(span.size()), 2);
}

/**
 * @brief Returns a zero-copy `#E x 1` `Eigen::Map` of `ushort` over the
 * material indices of the elements identified by `ELEM_ID` of a compact mesh.
 *
 * @note Unassigned material entries store the raw sentinel `vcl::USHORT_NULL`.
 *
 * @throws vcl::MissingComponentException if the per-element material index
 * component is not enabled.
 * @throws vcl::MissingCompactnessException if the element container is not
 * compact.
 *
 * @tparam ELEM_ID: The ID of the element container.
 * @tparam MeshType: The type of the mesh.
 * @param[in,out] mesh: The input mesh (must be an lvalue).
 * @return A zero-copy `Eigen::Map` viewing the element material indices.
 *
 * @ingroup matrix_map
 */
template<ElemId ELEM_ID, MeshConcept MeshType>
requires HasElementComponent<MeshType, ELEM_ID, CompId::MATERIAL_INDEX>
auto elementMaterialIndicesVectorMap(MeshType& mesh)
{
    requireElementComponent<ELEM_ID, CompId::MATERIAL_INDEX>(mesh);
    auto span = mesh.template elements<ELEM_ID>().materialIndices().span();

    using Scalar = typename decltype(span)::value_type;
    using MapType =
        detail::EigenMatrixMapType<Scalar, 1, std::is_const_v<MeshType>>;

    auto* ptr = span.empty() ? nullptr : span.data();
    return MapType(ptr, static_cast<Eigen::Index>(span.size()));
}

/**
 * @brief Returns a zero-copy `#V x 1` `Eigen::Map` of `ushort` over the vertex
 * material indices of a compact mesh.
 *
 * @note Unassigned material entries store the raw sentinel `vcl::USHORT_NULL`.
 *
 * @throws vcl::MissingComponentException if vertex material indices are not
 * enabled.
 * @throws vcl::MissingCompactnessException if the vertex container is not
 * compact.
 *
 * @ingroup matrix_map
 */
template<MeshConcept MeshType>
requires HasVertexMaterialIndex<MeshType>
auto vertexMaterialIndicesVectorMap(MeshType& mesh)
{
    return elementMaterialIndicesVectorMap<ElemId::VERTEX>(mesh);
}

/**
 * @brief Returns a zero-copy `#F x 1` `Eigen::Map` of `ushort` over the face
 * material indices of a compact mesh.
 *
 * @note Unassigned material entries store the raw sentinel `vcl::USHORT_NULL`.
 *
 * @throws vcl::MissingComponentException if face material indices are not
 * enabled.
 * @throws vcl::MissingCompactnessException if the face container is not
 * compact.
 *
 * @ingroup matrix_map
 */
template<FaceMeshConcept MeshType>
requires HasFaceMaterialIndex<MeshType>
auto faceMaterialIndicesVectorMap(MeshType& mesh)
{
    return elementMaterialIndicesVectorMap<ElemId::FACE>(mesh);
}

/**
 * @brief Returns a zero-copy `#E x 1` `Eigen::Map` over an arithmetic
 * per-element custom component column of a compact mesh.
 *
 * @throws std::out_of_range if no custom component with `name` exists.
 * @throws vcl::BadCustomComponentTypeException if the stored custom component
 * type does not match `T`.
 * @throws vcl::MissingCompactnessException if the element container is not
 * compact.
 *
 * @tparam ELEM_ID: The ID of the element container.
 * @tparam T: The arithmetic scalar type of the custom component.
 * @tparam MeshType: The type of the mesh.
 * @param[in,out] mesh: The input mesh (must be an lvalue).
 * @param[in] name: The name of the custom component.
 * @return A zero-copy `Eigen::Map` viewing the custom component column.
 *
 * @ingroup matrix_map
 */
template<ElemId ELEM_ID, typename T, MeshConcept MeshType>
requires std::is_arithmetic_v<std::remove_cvref_t<T>> &&
         HasElementComponent<MeshType, ELEM_ID, CompId::CUSTOM_COMPONENTS>
auto elementCustomComponentVectorMap(MeshType& mesh, const std::string& name)
{
    using ValueType         = std::remove_cvref_t<T>;
    constexpr bool IS_CONST = std::is_const_v<MeshType> ||
                              std::is_const_v<std::remove_reference_t<T>>;

    auto handle =
        mesh.template elementCustomComponentVectorHandle<ELEM_ID, ValueType>(
            name);
    requireElementCompactness<ELEM_ID>(mesh);

    using MapType = detail::EigenMatrixMapType<ValueType, 1, IS_CONST>;

    auto* ptr = handle.empty() ? nullptr : handle.data();
    return MapType(ptr, static_cast<Eigen::Index>(handle.size()));
}

/**
 * @brief Returns a zero-copy `#V x 1` `Eigen::Map` over an arithmetic
 * per-vertex custom component column of a compact mesh.
 *
 * @ingroup matrix_map
 */
template<typename T, MeshConcept MeshType>
requires std::is_arithmetic_v<std::remove_cvref_t<T>> &&
         HasVertexCustomComponents<MeshType>
auto vertexCustomComponentVectorMap(MeshType& mesh, const std::string& name)
{
    return elementCustomComponentVectorMap<ElemId::VERTEX, T>(mesh, name);
}

/**
 * @brief Returns a zero-copy `#F x 1` `Eigen::Map` over an arithmetic
 * per-face custom component column of a compact mesh.
 *
 * @ingroup matrix_map
 */
template<typename T, FaceMeshConcept MeshType>
requires std::is_arithmetic_v<std::remove_cvref_t<T>> &&
         HasFaceCustomComponents<MeshType>
auto faceCustomComponentVectorMap(MeshType& mesh, const std::string& name)
{
    return elementCustomComponentVectorMap<ElemId::FACE, T>(mesh, name);
}

/**
 * @brief Returns a zero-copy `#E x 1` `Eigen::Map` over an arithmetic
 * per-edge custom component column of a compact mesh.
 *
 * @ingroup matrix_map
 */
template<typename T, EdgeMeshConcept MeshType>
requires std::is_arithmetic_v<std::remove_cvref_t<T>> &&
         HasEdgeCustomComponents<MeshType>
auto edgeCustomComponentVectorMap(MeshType& mesh, const std::string& name)
{
    return elementCustomComponentVectorMap<ElemId::EDGE, T>(mesh, name);
}

/**
 * @brief Returns a zero-copy `#E x COLS` row-major `Eigen::Map` over a
 * `PointConcept` (including `Color`) or `TexCoordConcept` per-element custom
 * component column of a compact mesh.
 *
 * @throws std::out_of_range if no custom component with `name` exists.
 * @throws vcl::BadCustomComponentTypeException if the stored custom component
 * type does not match `T`.
 * @throws vcl::MissingCompactnessException if the element container is not
 * compact.
 *
 * @tparam ELEM_ID: The ID of the element container.
 * @tparam T: The `PointConcept` or `TexCoordConcept` type of the custom
 * component.
 * @tparam MeshType: The type of the mesh.
 * @param[in,out] mesh: The input mesh (must be an lvalue).
 * @param[in] name: The name of the custom component.
 * @return A zero-copy `Eigen::Map` viewing the custom component column.
 *
 * @ingroup matrix_map
 */
template<ElemId ELEM_ID, typename T, MeshConcept MeshType>
requires (PointConcept<T> || TexCoordConcept<T>) &&
         HasElementComponent<MeshType, ELEM_ID, CompId::CUSTOM_COMPONENTS>
auto elementCustomComponentMatrixMap(MeshType& mesh, const std::string& name)
{
    using ValueType         = std::remove_cvref_t<T>;
    using Scalar            = typename ValueType::ScalarType;
    constexpr bool IS_CONST = std::is_const_v<MeshType> ||
                              std::is_const_v<std::remove_reference_t<T>>;

    auto handle =
        mesh.template elementCustomComponentVectorHandle<ELEM_ID, ValueType>(
            name);
    requireElementCompactness<ELEM_ID>(mesh);

    constexpr int COLS = []() consteval {
        if constexpr (PointConcept<ValueType>) {
            return static_cast<int>(ValueType::DIM);
        }
        else {
            return 2;
        }
    }();

    using MapType = detail::EigenMatrixMapType<Scalar, COLS, IS_CONST>;

    auto* ptr = handle.empty() ? nullptr : handle[0].data();
    return MapType(ptr, static_cast<Eigen::Index>(handle.size()), COLS);
}

/**
 * @brief Returns a zero-copy `#V x COLS` row-major `Eigen::Map` over a
 * `PointConcept` or `TexCoordConcept` per-vertex custom component column of a
 * compact mesh.
 *
 * @ingroup matrix_map
 */
template<typename T, MeshConcept MeshType>
requires (PointConcept<T> || TexCoordConcept<T>) &&
         HasVertexCustomComponents<MeshType>
auto vertexCustomComponentMatrixMap(MeshType& mesh, const std::string& name)
{
    return elementCustomComponentMatrixMap<ElemId::VERTEX, T>(mesh, name);
}

/**
 * @brief Returns a zero-copy `#F x COLS` row-major `Eigen::Map` over a
 * `PointConcept` or `TexCoordConcept` per-face custom component column of a
 * compact mesh.
 *
 * @ingroup matrix_map
 */
template<typename T, FaceMeshConcept MeshType>
requires (PointConcept<T> || TexCoordConcept<T>) &&
         HasFaceCustomComponents<MeshType>
auto faceCustomComponentMatrixMap(MeshType& mesh, const std::string& name)
{
    return elementCustomComponentMatrixMap<ElemId::FACE, T>(mesh, name);
}

/**
 * @brief Returns a zero-copy `#E x COLS` row-major `Eigen::Map` over a
 * `PointConcept` or `TexCoordConcept` per-edge custom component column of a
 * compact mesh.
 *
 * @ingroup matrix_map
 */
template<typename T, EdgeMeshConcept MeshType>
requires (PointConcept<T> || TexCoordConcept<T>) &&
         HasEdgeCustomComponents<MeshType>
auto edgeCustomComponentMatrixMap(MeshType& mesh, const std::string& name)
{
    return elementCustomComponentMatrixMap<ElemId::EDGE, T>(mesh, name);
}

} // namespace vcl

#endif // VCL_ALGORITHMS_MESH_IMPORT_EXPORT_MATRIX_MAP_H
