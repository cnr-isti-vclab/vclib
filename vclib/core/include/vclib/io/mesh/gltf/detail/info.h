// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IO_MESH_GLTF_DETAIL_INFO_H
#define VCL_IO_MESH_GLTF_DETAIL_INFO_H

#include <vclib/space/core.h>

#include <fastgltf/core.hpp>
#include <fastgltf/tools.hpp>
#include <fastgltf/types.hpp>

#include <cstddef>

namespace vcl::detail {

/**
 * @brief Recursive function that returns the number of meshes contained
 * in the current node (0 or 1) plus the number of meshes contained in the
 * children of the node.
 *
 * Call this function from a root node to know how many meshes are referred
 * in the scene.
 *
 * @param asset
 * @param node
 * @return
 */
inline uint gltfNodeMeshCount(const fastgltf::Asset& asset, std::size_t node)
{
    uint nMeshes = 0;
    if (asset.nodes[node].meshIndex.has_value()) {
        nMeshes = 1;
    }
    for (std::size_t c : asset.nodes[node].children) {
        nMeshes += gltfNodeMeshCount(asset, c);
    }
    return nMeshes;
}

/**
 * @brief returns the number of meshes referred by the nodes contained in the
 * gltf file.
 *
 * Note: this number may differ from asset.meshes.size().
 * This is because some gltf file may duplicate a mesh in the scene, and place
 * it in different positions using the node hierarchy.
 *
 * This function actually returns how many (referenced) nodes contain a mesh.
 *
 * @param asset
 * @return
 */
inline uint gltfMeshCount(const fastgltf::Asset& asset)
{
    uint nMeshes = 0;
    for (const fastgltf::Scene& scene : asset.scenes) {
        for (std::size_t n : scene.nodeIndices) {
            nMeshes += gltfNodeMeshCount(asset, n);
        }
    }
    return nMeshes;
}

/**
 * @brief Gets the 4x4 transformation matrix contained in the node itself,
 * without taking into account parent transformations of the node.
 *
 * @param asset
 * @param currentNode
 * @return
 */
template<Matrix44Concept MatrixType>
MatrixType gltfCurrentNodeMatrix(
    const fastgltf::Asset& asset,
    std::size_t            currentNode)
{
    const fastgltf::math::nmat4x4 fmat =
        fastgltf::getTransformMatrix(asset.nodes[currentNode]);

    MatrixType currentMatrix;
    for (uint c = 0; c < 4; ++c) {
        for (uint r = 0; r < 4; ++r) {
            currentMatrix(r, c) =
                static_cast<typename MatrixType::Scalar>(fmat.col(c)[r]);
        }
    }
    return currentMatrix;
}

} // namespace vcl::detail

#endif // VCL_IO_MESH_GLTF_DETAIL_INFO_H
