// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_ALGORITHMS_MESH_STAT_GAUSSIAN_SPLAT_H
#define VCL_ALGORITHMS_MESH_STAT_GAUSSIAN_SPLAT_H

#include <vclib/mesh.h>

namespace vcl {

/**
 * @brief Returns the spherical harmonics (SH) degree of the vertices'
 * GaussianSplat component in the mesh.
 *
 * All non-deleted vertices in the mesh must share the same SH degree. If the
 * mesh has no non-deleted vertices, or if all active vertices have
 * uninitialized SH coefficients (`UINT_NULL`), `UINT_NULL` is returned.
 *
 * @throws vcl::MissingComponentException if the mesh does not have the per
 * vertex GaussianSplat component available.
 * @throws vcl::InconsistentMeshException if the vertices in the mesh have
 * different SH degrees.
 *
 * @tparam MeshType: type of the input mesh. It must satisfy the MeshConcept.
 *
 * @param[in] m: the input mesh.
 * @return the uniform SH degree of the mesh vertices, or `UINT_NULL` if the
 * mesh has no vertices or no SH coefficients.
 *
 * @ingroup mesh_stat
 */
template<MeshConcept MeshType>
requires (HasVertexGaussianSplat<MeshType>)
uint vertexGaussianSplatSHDegree(const MeshType& m)
{
    requireVertexGaussianSplat(m);

    uint degree = UINT_NULL;
    bool first  = true;
    for (const auto& gs : m.vertices() | views::gaussianSplats) {
        if (first) {
            degree = gs.shDegree();
            first  = false;
        }
        else if (gs.shDegree() != degree) {
            throw InconsistentMeshException(
                "Vertex GaussianSplat SH degree is not uniform across the "
                "mesh.");
        }
    }

    return degree;
}

/**
 * @brief Returns the number of spherical harmonics (SH) coefficients per vertex
 * of the mesh's GaussianSplat component.
 *
 * All non-deleted vertices in the mesh must share the same SH degree. If the
 * mesh has no non-deleted vertices, or if all active vertices have
 * uninitialized SH coefficients (`UINT_NULL`), `0` is returned.
 *
 * @throws vcl::MissingComponentException if the mesh does not have the per
 * vertex GaussianSplat component available.
 * @throws vcl::InconsistentMeshException if the vertices in the mesh have
 * different SH degrees.
 *
 * @tparam MeshType: type of the input mesh. It must satisfy the MeshConcept.
 *
 * @param[in] m: the input mesh.
 * @return the number of SH coefficients per vertex, or `0` if the mesh has no
 * vertices or no SH coefficients.
 *
 * @ingroup mesh_stat
 */
template<MeshConcept MeshType>
requires (HasVertexGaussianSplat<MeshType>)
uint vertexGaussianSplatSHCoeffsCount(const MeshType& m)
{
    using GSType = typename VertexType<MeshType>::GaussianSplatType;

    return GSType::shCoeffsCount(vertexGaussianSplatSHDegree(m));
}

} // namespace vcl

#endif // VCL_ALGORITHMS_MESH_STAT_GAUSSIAN_SPLAT_H
