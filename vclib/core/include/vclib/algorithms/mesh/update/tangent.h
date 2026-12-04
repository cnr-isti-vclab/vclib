// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_ALGORITHMS_MESH_UPDATE_TANGENT_H
#define VCL_ALGORITHMS_MESH_UPDATE_TANGENT_H

#include "mikktspace/mikktspace.h"

#include <vclib/algorithms/core.h>
#include <vclib/mesh.h>
#include <vclib/space/core.h>

#include <cfloat>
#include <cmath>
#include <concepts>
#include <cstdint>
#include <vector>

namespace vcl {

namespace detail {

template<typename UVType>
void extractUVFloat(const UVType& uv, float out[2])
{
    if constexpr (requires {
                      uv.u();
                      uv.v();
                  }) {
        out[0] = static_cast<float>(uv.u());
        out[1] = static_cast<float>(uv.v());
    }
    else {
        out[0] = static_cast<float>(uv.x());
        out[1] = static_cast<float>(uv.y());
    }
}

struct MikkFaceRecord
{
    uint faceIdx    = 0;
    uint numVerts   = 0;
    uint corners[4] = {0, 0, 0, 0};
};

template<typename MeshType, typename UVGetter>
struct MikkTSpaceUserData
{
    const MeshType*                 mesh            = nullptr;
    const UVGetter*                 uvGetter        = nullptr;
    bool                            useWedgeNormals = false;
    const std::vector<MikkFaceRecord>* mikkFaces    = nullptr;
    const std::vector<uint>*        faceCornerOffs  = nullptr;

    std::vector<Point3f> cornerTangents;
    std::vector<int>     cornerSignSum;
    std::vector<uint>    cornerValidCount;
};

struct TangentVariant
{
    uint    vertexIdx   = 0;
    Point3f tangent     = Point3f(0.f, 0.f, 0.f);
    bool    rightHanded = true;
    bool    valid       = false;
};

} // namespace detail

/**
 * @brief Computes per-vertex tangents using the MikkTSpace algorithm with a
 * custom UV accessor.
 *
 * This function computes per-face-corner tangents via MikkTSpace and stores
 * them in the Vertex Tangent component (`tangent()` and
 * `tangentRightHanded()`). The bitangent can be reconstructed as
 * `B = (tangentRightHanded ? 1 : -1) * cross(N, T)`, matching glTF and
 * MikkTSpace conventions.
 *
 * Normals are automatically read from Face Wedge Normals if available,
 * otherwise from Vertex Normals.
 *
 * Triangles and quads are passed directly to MikkTSpace; polygonal faces with
 * more than 4 vertices are triangulated on-the-fly using @ref vcl::earCut and
 * their results are mapped back to the original face corners.
 *
 * If @p splitVertices is `true` (default), vertices shared by incident face
 * corners with incompatible tangents or opposite handedness (e.g., at mirrored
 * UV seams) are duplicated and the corresponding face vertex indices are
 * updated. Note that vertex/face adjacencies, if present, are not updated when
 * vertices are split.
 *
 * Corners whose tangent cannot be computed (e.g., collapsed/degenerate UVs or
 * zero normals) are assigned a zero tangent `(0, 0, 0)` with
 * `tangentRightHanded = true`, and a warning is logged via @p log.
 *
 * Requirements:
 * - Mesh:
 *   - Vertices:
 *     - Tangent
 *     - Normal (if Face Wedge Normals are not available)
 *   - Faces:
 *     - Wedge Normals (optional, used if available)
 *
 * @tparam MeshType: The type of the mesh. Must satisfy FaceMeshConcept.
 * @tparam UVGetter: Callable with signature `uv(uint faceIdx, uint cornerIdx)`
 * returning a 2D texture coordinate (supporting `.u()/.v()` or `.x()/.y()`).
 * @tparam LogType: The type of the logger. Must satisfy LoggerConcept.
 *
 * @param[in,out] mesh: The mesh on which to compute vertex tangents.
 * @param[in] uvGetter: Callable returning the UV coordinate for `(faceIdx,
 * cornerIdx)`.
 * @param[in] splitVertices: If `true` (default), split vertices at
 * incompatible tangent discontinuities. If `false`, average incident corner
 * tangents per vertex without modifying topology.
 * @param[in,out] log: The logger used to report progress and warnings.
 * @return The number of newly created (split) vertices (`0` if none or if
 * `splitVertices` is `false`).
 */
template<
    FaceMeshConcept MeshType,
    typename UVGetter,
    LoggerConcept LogType = NullLogger>
requires std::invocable<UVGetter, uint, uint>
uint updateVertexTangentsMikkTSpace(
    MeshType&  mesh,
    UVGetter&& uvGetter,
    bool       splitVertices = true,
    LogType&   log           = nullLogger)
{
    requireVertexTangent(mesh);

    bool useWedgeNormals = false;
    if constexpr (HasFaceWedgeNormals<MeshType>) {
        useWedgeNormals = mesh.template isElementComponentAvailable<
            ElemId::FACE,
            CompId::WEDGE_NORMALS>();
    }

    bool useVertexNormals = false;
    if (!useWedgeNormals) {
        if constexpr (HasVertexNormal<MeshType>) {
            useVertexNormals = mesh.template isElementComponentAvailable<
                ElemId::VERTEX,
                CompId::NORMAL>();
        }
    }

    if (!useWedgeNormals && !useVertexNormals) {
        throw MissingComponentException(
            "Mesh does not have Vertex Normal or Face Wedge Normals "
            "available.");
    }

    using VertType    = vcl::VertexType<MeshType>;
    using TangentType = typename VertType::TangentType;
    using TScalar     = typename TangentType::ScalarType;

    log.log(0, "Updating per-Vertex tangents (MikkTSpace)...");

    // Initialize all vertex tangents to zero (handles unreferenced vertices too)
    for (auto v : mesh.vertices()) {
        v.tangent()            = TangentType(0, 0, 0);
        v.tangentRightHanded() = true;
    }

    if (mesh.faceCount() == 0) {
        log.log(100, "Per-Vertex tangents updated (no faces).");
        return 0;
    }

    // Build compact face mapping for MikkTSpace (triangulating >4-gons via
    // earCut) and per-corner flat offsets for all active faces.
    std::vector<uint> faceCornerOffs(mesh.faceContainerSize(), UINT_NULL);
    std::vector<detail::MikkFaceRecord> mikkFaces;
    mikkFaces.reserve(mesh.faceCount());

    uint totalCorners = 0;
    for (const auto f : mesh.faces()) {
        const uint fi = f.index();
        const uint nv = f.vertexCount();
        faceCornerOffs[fi] = totalCorners;
        totalCorners += nv;

        if (nv == 3 || nv == 4) {
            detail::MikkFaceRecord rec;
            rec.faceIdx  = fi;
            rec.numVerts = nv;
            for (uint c = 0; c < nv; ++c) {
                rec.corners[c] = c;
            }
            mikkFaces.push_back(rec);
        }
        else if (nv > 4) {
            std::vector<uint> tris = earCut(f);
            for (size_t t = 0; t + 2 < tris.size(); t += 3) {
                detail::MikkFaceRecord rec;
                rec.faceIdx    = fi;
                rec.numVerts   = 3;
                rec.corners[0] = tris[t];
                rec.corners[1] = tris[t + 1];
                rec.corners[2] = tris[t + 2];
                mikkFaces.push_back(rec);
            }
        }
    }

    if (mikkFaces.empty()) {
        log.log(100, "Per-Vertex tangents updated (no valid faces).");
        return 0;
    }

    // Filter out degenerate-UV faces that are not connected to any face with
    // valid UV area (MikkTSpace leaves untouched degenerate components with a
    // hardcoded dummy (1, 0, 0) tangent).
    auto hasValidTriUV = [&](uint faceIdx, uint c0, uint c1, uint c2) -> bool {
        float uv0[2], uv1[2], uv2[2];
        detail::extractUVFloat(uvGetter(faceIdx, c0), uv0);
        detail::extractUVFloat(uvGetter(faceIdx, c1), uv1);
        detail::extractUVFloat(uvGetter(faceIdx, c2), uv2);

        if (!std::isfinite(uv0[0]) || !std::isfinite(uv0[1]) ||
            !std::isfinite(uv1[0]) || !std::isfinite(uv1[1]) ||
            !std::isfinite(uv2[0]) || !std::isfinite(uv2[1])) {
            return false;
        }

        const float du1 = uv1[0] - uv0[0];
        const float dv1 = uv1[1] - uv0[1];
        const float du2 = uv2[0] - uv0[0];
        const float dv2 = uv2[1] - uv0[1];
        return std::fabs(du1 * dv2 - dv1 * du2) > FLT_MIN;
    };

    std::vector<uint8_t> faceHasValidUV(mikkFaces.size(), 0);
    std::vector<uint8_t> vertHasValidUV(mesh.vertexContainerSize(), 0);

    for (size_t i = 0; i < mikkFaces.size(); ++i) {
        const auto& rec = mikkFaces[i];
        bool        okUV =
            hasValidTriUV(rec.faceIdx, rec.corners[0], rec.corners[1], rec.corners[2]);
        if (!okUV && rec.numVerts == 4) {
            okUV = hasValidTriUV(
                rec.faceIdx, rec.corners[0], rec.corners[2], rec.corners[3]);
        }
        if (okUV) {
            faceHasValidUV[i] = 1;
            const auto f      = mesh.face(rec.faceIdx);
            for (uint c = 0; c < rec.numVerts; ++c) {
                vertHasValidUV[f.vertexIndex(rec.corners[c])] = 1;
            }
        }
    }

    std::vector<detail::MikkFaceRecord> filteredFaces;
    filteredFaces.reserve(mikkFaces.size());
    for (size_t i = 0; i < mikkFaces.size(); ++i) {
        if (faceHasValidUV[i]) {
            filteredFaces.push_back(mikkFaces[i]);
        }
        else {
            const auto& rec       = mikkFaces[i];
            const auto  f         = mesh.face(rec.faceIdx);
            bool        connected = false;
            for (uint c = 0; c < rec.numVerts; ++c) {
                if (vertHasValidUV[f.vertexIndex(rec.corners[c])]) {
                    connected = true;
                    break;
                }
            }
            if (connected) {
                filteredFaces.push_back(rec);
            }
        }
    }

    if (filteredFaces.empty()) {
        log.log(
            log.WARNING_LOG,
            "All faces have degenerate or invalid UVs; vertex tangents set to "
            "zero.");
        log.log(100, "Per-Vertex tangents updated (degenerate UVs).");
        return 0;
    }

    mikkFaces.swap(filteredFaces);

    using UserData = detail::MikkTSpaceUserData<MeshType, std::decay_t<UVGetter>>;
    UserData userData;
    userData.mesh            = &mesh;
    userData.uvGetter        = &uvGetter;
    userData.useWedgeNormals = useWedgeNormals;
    userData.mikkFaces       = &mikkFaces;
    userData.faceCornerOffs  = &faceCornerOffs;
    userData.cornerTangents.assign(totalCorners, Point3f(0.f, 0.f, 0.f));
    userData.cornerSignSum.assign(totalCorners, 0);
    userData.cornerValidCount.assign(totalCorners, 0);

    detail::mikktspace::SMikkTSpaceInterface iface {};

    iface.m_getNumFaces =
        [](const detail::mikktspace::SMikkTSpaceContext* ctx) -> int {
        const auto* d = static_cast<const UserData*>(ctx->m_pUserData);
        return static_cast<int>(d->mikkFaces->size());
    };

    iface.m_getNumVerticesOfFace =
        [](const detail::mikktspace::SMikkTSpaceContext* ctx,
           const int                                     iFace) -> int {
        const auto* d = static_cast<const UserData*>(ctx->m_pUserData);
        return static_cast<int>((*d->mikkFaces)[iFace].numVerts);
    };

    iface.m_getPosition =
        [](const detail::mikktspace::SMikkTSpaceContext* ctx,
           float                                         fvPosOut[],
           const int                                     iFace,
           const int                                     iVert) {
            const auto* d   = static_cast<const UserData*>(ctx->m_pUserData);
            const auto& rec = (*d->mikkFaces)[iFace];
            const auto  f   = d->mesh->face(rec.faceIdx);
            const auto& p   = f.vertex(rec.corners[iVert]).position();
            fvPosOut[0]     = static_cast<float>(p.x());
            fvPosOut[1]     = static_cast<float>(p.y());
            fvPosOut[2]     = static_cast<float>(p.z());
        };

    iface.m_getNormal =
        [](const detail::mikktspace::SMikkTSpaceContext* ctx,
           float                                         fvNormOut[],
           const int                                     iFace,
           const int                                     iVert) {
            const auto* d   = static_cast<const UserData*>(ctx->m_pUserData);
            const auto& rec = (*d->mikkFaces)[iFace];
            const auto  f   = d->mesh->face(rec.faceIdx);
            const uint  lc  = rec.corners[iVert];

            if constexpr (HasFaceWedgeNormals<MeshType>) {
                if (d->useWedgeNormals) {
                    const auto& n = f.wedge(lc).normal();
                    fvNormOut[0]  = static_cast<float>(n.x());
                    fvNormOut[1]  = static_cast<float>(n.y());
                    fvNormOut[2]  = static_cast<float>(n.z());
                    return;
                }
            }
            if constexpr (HasVertexNormal<MeshType>) {
                const auto& n = f.vertex(lc).normal();
                fvNormOut[0]  = static_cast<float>(n.x());
                fvNormOut[1]  = static_cast<float>(n.y());
                fvNormOut[2]  = static_cast<float>(n.z());
            }
        };

    iface.m_getTexCoord =
        [](const detail::mikktspace::SMikkTSpaceContext* ctx,
           float                                         fvTexcOut[],
           const int                                     iFace,
           const int                                     iVert) {
            const auto* d   = static_cast<const UserData*>(ctx->m_pUserData);
            const auto& rec = (*d->mikkFaces)[iFace];
            const auto  uv  = (*d->uvGetter)(rec.faceIdx, rec.corners[iVert]);
            detail::extractUVFloat(uv, fvTexcOut);
        };

    iface.m_setTSpaceBasic =
        [](const detail::mikktspace::SMikkTSpaceContext* ctx,
           const float                                   fvTangent[],
           const float                                   fSign,
           const int                                     iFace,
           const int                                     iVert) {
            auto*       d   = static_cast<UserData*>(ctx->m_pUserData);
            const auto& rec = (*d->mikkFaces)[iFace];
            const uint  lc  = rec.corners[iVert];
            const uint  cid = (*d->faceCornerOffs)[rec.faceIdx] + lc;

            const bool finite = std::isfinite(fvTangent[0]) &&
                                std::isfinite(fvTangent[1]) &&
                                std::isfinite(fvTangent[2]) &&
                                std::isfinite(fSign);
            const float sqrNorm = fvTangent[0] * fvTangent[0] +
                                  fvTangent[1] * fvTangent[1] +
                                  fvTangent[2] * fvTangent[2];

            if (finite && sqrNorm > 0.0f) {
                d->cornerTangents[cid] +=
                    Point3f(fvTangent[0], fvTangent[1], fvTangent[2]);
                d->cornerSignSum[cid] += (fSign >= 0.0f ? 1 : -1);
                d->cornerValidCount[cid] += 1;
            }
        };

    detail::mikktspace::SMikkTSpaceContext ctx {&iface, &userData};
    const detail::mikktspace::tbool        ok =
        detail::mikktspace::genTangSpaceDefault(&ctx);

    if (!ok) {
        log.log(
            log.WARNING_LOG,
            "MikkTSpace failed to generate tangent space; vertex tangents set "
            "to zero.");
        return 0;
    }

    log.log(60, "Applying computed tangents to mesh vertices...");

    // Finalize per-corner tangents (normalize multi-hit corners from >4-gons)
    uint degenerateCorners = 0;
    for (uint cid = 0; cid < totalCorners; ++cid) {
        if (userData.cornerValidCount[cid] == 0) {
            ++degenerateCorners;
        }
        else if (userData.cornerValidCount[cid] > 1) {
            const float sqrNorm = userData.cornerTangents[cid].squaredNorm();
            if (sqrNorm > 0.0f && std::isfinite(sqrNorm)) {
                userData.cornerTangents[cid] /= std::sqrt(sqrNorm);
            }
            else {
                userData.cornerTangents[cid]  = Point3f(0.f, 0.f, 0.f);
                userData.cornerValidCount[cid] = 0;
                ++degenerateCorners;
            }
        }
    }

    const uint origVertSize = mesh.vertexContainerSize();
    uint       splitCount   = 0;

    if (splitVertices) {
        constexpr float COS_TOL = 0.9999f;

        std::vector<std::vector<detail::TangentVariant>> vertVariants(
            origVertSize);

        for (auto f : mesh.faces()) {
            const uint fi   = f.index();
            const uint base = faceCornerOffs[fi];
            const uint nv   = f.vertexCount();

            for (uint c = 0; c < nv; ++c) {
                const uint    cid   = base + c;
                const uint    vid   = f.vertexIndex(c);
                const bool    valid = userData.cornerValidCount[cid] > 0;
                const Point3f T     = userData.cornerTangents[cid];
                const bool    rh    =
                    valid ? (userData.cornerSignSum[cid] >= 0) : true;

                auto& variants = vertVariants[vid];
                if (variants.empty()) {
                    mesh.vertex(vid).tangent() =
                        valid ? T.template cast<TScalar>() :
                                TangentType(0, 0, 0);
                    mesh.vertex(vid).tangentRightHanded() = rh;
                    variants.push_back({vid, T, rh, valid});
                }
                else {
                    uint matchedVid = UINT_NULL;
                    for (const auto& var : variants) {
                        const bool compatible =
                            (var.valid == valid) &&
                            (!valid || (var.rightHanded == rh &&
                                        var.tangent.dot(T) >= COS_TOL));
                        if (compatible) {
                            matchedVid = var.vertexIdx;
                            break;
                        }
                    }

                    if (matchedVid != UINT_NULL) {
                        if (matchedVid != vid) {
                            f.setVertex(c, matchedVid);
                        }
                    }
                    else {
                        const uint newVid = mesh.addVertex();
                        mesh.vertex(newVid).importFrom(
                            mesh.vertex(vid), false);
                        mesh.vertex(newVid).tangent() =
                            valid ? T.template cast<TScalar>() :
                                    TangentType(0, 0, 0);
                        mesh.vertex(newVid).tangentRightHanded() = rh;
                        f.setVertex(c, newVid);
                        variants.push_back({newVid, T, rh, valid});
                        ++splitCount;
                    }
                }
            }
        }
    }
    else {
        std::vector<Point3f> accTangent(origVertSize, Point3f(0.f, 0.f, 0.f));
        std::vector<int>     accSign(origVertSize, 0);
        std::vector<uint>    accCount(origVertSize, 0);

        for (const auto f : mesh.faces()) {
            const uint fi   = f.index();
            const uint base = faceCornerOffs[fi];
            const uint nv   = f.vertexCount();

            for (uint c = 0; c < nv; ++c) {
                const uint cid = base + c;
                if (userData.cornerValidCount[cid] > 0) {
                    const uint vid = f.vertexIndex(c);
                    accTangent[vid] += userData.cornerTangents[cid];
                    accSign[vid] += (userData.cornerSignSum[cid] >= 0 ? 1 : -1);
                    accCount[vid] += 1;
                }
            }
        }

        for (auto v : mesh.vertices()) {
            const uint vi = v.index();
            if (accCount[vi] > 0) {
                const float sqrNorm = accTangent[vi].squaredNorm();
                if (sqrNorm > 0.0f && std::isfinite(sqrNorm)) {
                    const Point3f T = accTangent[vi] / std::sqrt(sqrNorm);
                    v.tangent()     = T.template cast<TScalar>();
                    v.tangentRightHanded() = (accSign[vi] >= 0);
                }
                else {
                    ++degenerateCorners;
                }
            }
        }
    }

    if (degenerateCorners > 0) {
        log.log(
            log.WARNING_LOG,
            "{} corner(s) produced degenerate or invalid tangents and were "
            "set to zero.",
            degenerateCorners);
    }

    log.log(100, "Per-Vertex tangents updated.");
    return splitCount;
}

/**
 * @brief Computes per-vertex tangents using the MikkTSpace algorithm.
 *
 * Texture coordinates are automatically read from Face Wedge TexCoords if
 * available, otherwise from Vertex TexCoords. Normals are automatically read
 * from Face Wedge Normals if available, otherwise from Vertex Normals.
 *
 * Requirements:
 * - Mesh:
 *   - Vertices:
 *     - Tangent
 *     - Normal (if Face Wedge Normals are not available)
 *     - TexCoord (if Face Wedge TexCoords are not available)
 *   - Faces:
 *     - Wedge Normals (optional, used if available)
 *     - Wedge TexCoords (optional, used if available)
 *
 * @tparam MeshType: The type of the mesh. Must satisfy FaceMeshConcept.
 * @tparam LogType: The type of the logger. Must satisfy LoggerConcept.
 *
 * @param[in,out] mesh: The mesh on which to compute vertex tangents.
 * @param[in] splitVertices: If `true` (default), split vertices at
 * incompatible tangent discontinuities. If `false`, average incident corner
 * tangents per vertex without modifying topology.
 * @param[in,out] log: The logger used to report progress and warnings.
 * @return The number of newly created (split) vertices (`0` if none or if
 * `splitVertices` is `false`).
 */
template<FaceMeshConcept MeshType, LoggerConcept LogType = NullLogger>
uint updateVertexTangentsMikkTSpace(
    MeshType& mesh,
    bool      splitVertices = true,
    LogType&  log           = nullLogger)
{
    bool useWedgeTexCoords = false;
    if constexpr (HasFaceWedgeTexCoords<MeshType>) {
        useWedgeTexCoords = mesh.template isElementComponentAvailable<
            ElemId::FACE,
            CompId::WEDGE_TEX_COORDS>();
    }

    bool useVertexTexCoords = false;
    if (!useWedgeTexCoords) {
        if constexpr (HasVertexTexCoord<MeshType>) {
            useVertexTexCoords = mesh.template isElementComponentAvailable<
                ElemId::VERTEX,
                CompId::TEX_COORD>();
        }
    }

    if (!useWedgeTexCoords && !useVertexTexCoords) {
        throw MissingComponentException(
            "Mesh does not have Vertex TexCoord or Face Wedge TexCoords "
            "available.");
    }

    if constexpr (HasFaceWedgeTexCoords<MeshType>) {
        if (useWedgeTexCoords) {
            auto uvGetter = [&mesh](uint faceIdx, uint cornerIdx) {
                return mesh.face(faceIdx).wedge(cornerIdx).texCoord();
            };
            return updateVertexTangentsMikkTSpace(
                mesh, uvGetter, splitVertices, log);
        }
    }

    if constexpr (HasVertexTexCoord<MeshType>) {
        auto uvGetter = [&mesh](uint faceIdx, uint cornerIdx) {
            return mesh.face(faceIdx).vertex(cornerIdx).texCoord();
        };
        return updateVertexTangentsMikkTSpace(
            mesh, uvGetter, splitVertices, log);
    }

    return 0;
}

/**
 * @brief Computes per-vertex tangents using the default algorithm (MikkTSpace).
 *
 * Alias for @ref updateVertexTangentsMikkTSpace.
 *
 * @tparam MeshType: The type of the mesh. Must satisfy FaceMeshConcept.
 * @tparam LogType: The type of the logger. Must satisfy LoggerConcept.
 *
 * @param[in,out] mesh: The mesh on which to compute vertex tangents.
 * @param[in] splitVertices: If `true` (default), split vertices at
 * incompatible tangent discontinuities. If `false`, average incident corner
 * tangents per vertex without modifying topology.
 * @param[in,out] log: The logger used to report progress and warnings.
 * @return The number of newly created (split) vertices (`0` if none or if
 * `splitVertices` is `false`).
 */
template<FaceMeshConcept MeshType, LoggerConcept LogType = NullLogger>
uint updateVertexTangents(
    MeshType& mesh,
    bool      splitVertices = true,
    LogType&  log           = nullLogger)
{
    return updateVertexTangentsMikkTSpace(mesh, splitVertices, log);
}

/**
 * @brief Computes per-vertex tangents using the default algorithm (MikkTSpace)
 * with a custom UV accessor.
 *
 * Alias for @ref updateVertexTangentsMikkTSpace.
 *
 * @tparam MeshType: The type of the mesh. Must satisfy FaceMeshConcept.
 * @tparam UVGetter: Callable with signature `uv(uint faceIdx, uint cornerIdx)`
 * returning a 2D texture coordinate (supporting `.u()/.v()` or `.x()/.y()`).
 * @tparam LogType: The type of the logger. Must satisfy LoggerConcept.
 *
 * @param[in,out] mesh: The mesh on which to compute vertex tangents.
 * @param[in] uvGetter: Callable returning the UV coordinate for `(faceIdx,
 * cornerIdx)`.
 * @param[in] splitVertices: If `true` (default), split vertices at
 * incompatible tangent discontinuities. If `false`, average incident corner
 * tangents per vertex without modifying topology.
 * @param[in,out] log: The logger used to report progress and warnings.
 * @return The number of newly created (split) vertices (`0` if none or if
 * `splitVertices` is `false`).
 */
template<
    FaceMeshConcept MeshType,
    typename UVGetter,
    LoggerConcept LogType = NullLogger>
requires std::invocable<UVGetter, uint, uint>
uint updateVertexTangents(
    MeshType&  mesh,
    UVGetter&& uvGetter,
    bool       splitVertices = true,
    LogType&   log           = nullLogger)
{
    return updateVertexTangentsMikkTSpace(
        mesh, std::forward<UVGetter>(uvGetter), splitVertices, log);
}

} // namespace vcl

#endif // VCL_ALGORITHMS_MESH_UPDATE_TANGENT_H
