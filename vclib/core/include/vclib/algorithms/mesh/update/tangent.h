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
#include <vclib/algorithms/mesh/face_topology.h>
#include <vclib/mesh.h>
#include <vclib/space/core.h>

#include <cfloat>
#include <cmath>
#include <concepts>
#include <cstdint>
#include <limits>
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

// Maps a 3- or 4-vertex face passed to MikkTSpace back to the original mesh
// face and its local corner indices (for >4-gons triangulated via earCut).
template<typename IdxType>
struct MikkFaceRecord
{
    IdxType faceIdx    = 0;
    uint    numVerts   = 0;
    uint    corners[4] = {0, 0, 0, 0};
};

struct CornerTangent
{
    Point3f tangent     = Point3f(0.f, 0.f, 0.f);
    bool    rightHanded = true;
    bool    valid       = false;
};

// Flat per-corner MikkTSpace outputs indexed by faceCornerOffs[fi] + cornerIdx.
// Corners of >4-gons hit by multiple earCut sub-triangles accumulate into
// tangents/signSum and are finalized using validCount.
struct CornerTangentsResult
{
    bool                 ok = false;
    std::vector<Point3f> tangents;
    std::vector<int>     signSum;
    std::vector<uint>    validCount;
    size_t               degenerateCorners = 0;
};

template<typename MeshType, typename UVGetter>
struct MikkTSpaceUserData
{
    using IdxType = IndexType<MeshType>;

    const MeshType*                             mesh            = nullptr;
    const UVGetter*                             uvGetter        = nullptr;
    bool                                        useWedgeNormals = false;
    const std::vector<MikkFaceRecord<IdxType>>* mikkFaces       = nullptr;
    const std::vector<size_t>*                  faceCornerOffs  = nullptr;
    CornerTangentsResult*                       result          = nullptr;
};

// Resolves which normal component to read: prefers per-face wedge normals if
// available, otherwise falls back to per-vertex normals.
template<FaceMeshConcept MeshType>
bool resolveTangentNormalSource(const MeshType& mesh)
{
    if constexpr (HasFaceWedgeNormals<MeshType>) {
        if (mesh.template isElementComponentAvailable<
                ElemId::FACE,
                CompId::WEDGE_NORMALS>()) {
            return true;
        }
    }

    if constexpr (HasVertexNormal<MeshType>) {
        if (mesh.template isElementComponentAvailable<
                ElemId::VERTEX,
                CompId::NORMAL>()) {
            return false;
        }
    }

    throw MissingComponentException(
        "Mesh does not have Vertex Normal or Face Wedge Normals available.");
}

// Builds a compact list of 3/4-vertex faces for MikkTSpace (triangulating
// polygons with >4 vertices via earCut) and flat per-corner offsets.
template<FaceMeshConcept MeshType>
std::vector<MikkFaceRecord<IndexType<MeshType>>> buildMikkFaces(
    const MeshType&      mesh,
    std::vector<size_t>& faceCornerOffs,
    size_t&              totalCorners)
{
    using IdxType = IndexType<MeshType>;

    faceCornerOffs.assign(
        mesh.faceContainerSize(), std::numeric_limits<size_t>::max());
    std::vector<MikkFaceRecord<IdxType>> mikkFaces;
    mikkFaces.reserve(mesh.faceCount());

    totalCorners = 0;
    for (const auto f : mesh.faces()) {
        const IdxType fi   = f.index();
        const uint    nv   = f.vertexCount();
        faceCornerOffs[fi] = totalCorners;
        totalCorners += nv;

        if (nv == 3 || nv == 4) {
            MikkFaceRecord<IdxType> rec;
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
                MikkFaceRecord<IdxType> rec;
                rec.faceIdx    = fi;
                rec.numVerts   = 3;
                rec.corners[0] = tris[t];
                rec.corners[1] = tris[t + 1];
                rec.corners[2] = tris[t + 2];
                mikkFaces.push_back(rec);
            }
        }
    }

    return mikkFaces;
}

// Checks that the UV triangle is finite and has non-zero 2D area using the
// same FLT_MIN threshold as MikkTSpace's NotZero().
template<typename UVGetter, typename IdxType>
bool hasValidTriUV(
    const UVGetter& uvGetter,
    IdxType         faceIdx,
    uint            c0,
    uint            c1,
    uint            c2)
{
    float uv0[2], uv1[2], uv2[2];
    extractUVFloat(uvGetter(faceIdx, c0), uv0);
    extractUVFloat(uvGetter(faceIdx, c1), uv1);
    extractUVFloat(uvGetter(faceIdx, c2), uv2);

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
}

// Filters out degenerate-UV faces not connected to any valid-UV face
// (MikkTSpace leaves untouched degenerate components with a dummy (1,0,0)).
template<FaceMeshConcept MeshType, typename UVGetter>
std::vector<MikkFaceRecord<IndexType<MeshType>>> filterDegenerateUVFaces(
    const MeshType&                                         mesh,
    const std::vector<MikkFaceRecord<IndexType<MeshType>>>& mikkFaces,
    const UVGetter&                                         uvGetter)
{
    using IdxType = IndexType<MeshType>;

    // Pass 1: mark faces with non-degenerate UV area and their vertices.
    std::vector<uint8_t> faceHasValidUV(mikkFaces.size(), 0);
    std::vector<uint8_t> vertHasValidUV(mesh.vertexContainerSize(), 0);

    for (size_t i = 0; i < mikkFaces.size(); ++i) {
        const auto& rec  = mikkFaces[i];
        bool        okUV = hasValidTriUV(
            uvGetter,
            rec.faceIdx,
            rec.corners[0],
            rec.corners[1],
            rec.corners[2]);
        if (!okUV && rec.numVerts == 4) {
            okUV = hasValidTriUV(
                uvGetter,
                rec.faceIdx,
                rec.corners[0],
                rec.corners[2],
                rec.corners[3]);
        }
        if (okUV) {
            faceHasValidUV[i] = 1;
            const auto f      = mesh.face(rec.faceIdx);
            for (uint c = 0; c < rec.numVerts; ++c) {
                vertHasValidUV[f.vertexIndex(rec.corners[c])] = 1;
            }
        }
    }

    // Pass 2: keep valid-UV faces and degenerate faces touching a valid vertex
    // (so MikkTSpace can inherit tangents from neighboring valid faces).
    std::vector<MikkFaceRecord<IdxType>> filteredFaces;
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

    return filteredFaces;
}

// Wires up MikkTSpace C callbacks, executes genTangSpaceDefault, and normalizes
// multi-hit corners coming from triangulated >4-gon faces.
template<FaceMeshConcept MeshType, typename UVGetter>
CornerTangentsResult runMikkTSpace(
    const MeshType&                                         mesh,
    const UVGetter&                                         uvGetter,
    bool                                                    useWedgeNormals,
    const std::vector<MikkFaceRecord<IndexType<MeshType>>>& mikkFaces,
    const std::vector<size_t>&                              faceCornerOffs,
    size_t                                                  totalCorners)
{
    CornerTangentsResult res;
    res.tangents.assign(totalCorners, Point3f(0.f, 0.f, 0.f));
    res.signSum.assign(totalCorners, 0);
    res.validCount.assign(totalCorners, 0);

    using UserData = MikkTSpaceUserData<MeshType, UVGetter>;
    UserData userData;
    userData.mesh            = &mesh;
    userData.uvGetter        = &uvGetter;
    userData.useWedgeNormals = useWedgeNormals;
    userData.mikkFaces       = &mikkFaces;
    userData.faceCornerOffs  = &faceCornerOffs;
    userData.result          = &res;

    mikktspace::SMikkTSpaceInterface iface {};

    iface.m_getNumFaces = [](const mikktspace::SMikkTSpaceContext* ctx) -> int {
        const auto* d = static_cast<const UserData*>(ctx->m_pUserData);
        return static_cast<int>(d->mikkFaces->size());
    };

    iface.m_getNumVerticesOfFace = [](const mikktspace::SMikkTSpaceContext* ctx,
                                      const int iFace) -> int {
        const auto* d = static_cast<const UserData*>(ctx->m_pUserData);
        return static_cast<int>((*d->mikkFaces)[iFace].numVerts);
    };

    iface.m_getPosition = [](const mikktspace::SMikkTSpaceContext* ctx,
                             float                                 fvPosOut[],
                             const int                             iFace,
                             const int                             iVert) {
        const auto* d   = static_cast<const UserData*>(ctx->m_pUserData);
        const auto& rec = (*d->mikkFaces)[iFace];
        const auto  f   = d->mesh->face(rec.faceIdx);
        const auto& p   = f.vertex(rec.corners[iVert]).position();
        fvPosOut[0]     = static_cast<float>(p.x());
        fvPosOut[1]     = static_cast<float>(p.y());
        fvPosOut[2]     = static_cast<float>(p.z());
    };

    iface.m_getNormal = [](const mikktspace::SMikkTSpaceContext* ctx,
                           float                                 fvNormOut[],
                           const int                             iFace,
                           const int                             iVert) {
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

    iface.m_getTexCoord = [](const mikktspace::SMikkTSpaceContext* ctx,
                             float                                 fvTexcOut[],
                             const int                             iFace,
                             const int                             iVert) {
        const auto* d   = static_cast<const UserData*>(ctx->m_pUserData);
        const auto& rec = (*d->mikkFaces)[iFace];
        const auto  uv  = (*d->uvGetter)(rec.faceIdx, rec.corners[iVert]);
        extractUVFloat(uv, fvTexcOut);
    };

    iface.m_setTSpaceBasic = [](const mikktspace::SMikkTSpaceContext* ctx,
                                const float fvTangent[],
                                const float fSign,
                                const int   iFace,
                                const int   iVert) {
        auto*        d   = static_cast<UserData*>(ctx->m_pUserData);
        const auto&  rec = (*d->mikkFaces)[iFace];
        const uint   lc  = rec.corners[iVert];
        const size_t cid = (*d->faceCornerOffs)[rec.faceIdx] + lc;

        const bool finite = std::isfinite(fvTangent[0]) &&
                            std::isfinite(fvTangent[1]) &&
                            std::isfinite(fvTangent[2]) && std::isfinite(fSign);
        const float sqrNorm = fvTangent[0] * fvTangent[0] +
                              fvTangent[1] * fvTangent[1] +
                              fvTangent[2] * fvTangent[2];

        // Accumulate across sub-triangles (tri/quad corners are hit once;
        // >4-gon corners shared by multiple earCut sub-triangles are averaged
        // and majority-voted for handedness below).
        if (finite && sqrNorm > 0.0f) {
            d->result->tangents[cid] +=
                Point3f(fvTangent[0], fvTangent[1], fvTangent[2]);
            d->result->signSum[cid] += (fSign >= 0.0f ? 1 : -1);
            d->result->validCount[cid] += 1;
        }
    };

    mikktspace::SMikkTSpaceContext ctx {&iface, &userData};
    res.ok = (mikktspace::genTangSpaceDefault(&ctx) != 0);
    if (!res.ok) {
        return res;
    }

    // Finalize per-corner tangents: count missing corners and normalize corners
    // hit by multiple earCut sub-triangles (single-hit corners are already unit
    // length from MikkTSpace).
    for (size_t cid = 0; cid < totalCorners; ++cid) {
        if (res.validCount[cid] == 0) {
            ++res.degenerateCorners;
        }
        else if (res.validCount[cid] > 1) {
            const float sqrNorm = res.tangents[cid].squaredNorm();
            if (sqrNorm > 0.0f && std::isfinite(sqrNorm)) {
                res.tangents[cid] /= std::sqrt(sqrNorm);
            }
            else {
                res.tangents[cid]   = Point3f(0.f, 0.f, 0.f);
                res.validCount[cid] = 0;
                ++res.degenerateCorners;
            }
        }
    }

    return res;
}

// Applies per-corner tangents to mesh vertices, splitting vertices whenever
// incident corners disagree on handedness or tangent direction.
template<FaceMeshConcept MeshType>
IndexType<MeshType> applyCornerTangentsWithSplit(
    MeshType&                   mesh,
    const std::vector<size_t>&  faceCornerOffs,
    const CornerTangentsResult& res)
{
    using IdxType     = IndexType<MeshType>;
    using VertType    = vcl::VertexType<MeshType>;
    using TangentType = typename VertType::TangentType;
    using TScalar     = typename TangentType::ScalarType;

    // Cosine threshold (~0.81 deg) for merging compatible corner tangents
    // without triggering unnecessary splits from floating-point rounding.
    constexpr float COS_TOL = 0.9999f;

    auto cornerAttrGetter = [&](IdxType faceIdx,
                                uint    cornerIdx) -> CornerTangent {
        const size_t cid   = faceCornerOffs[faceIdx] + cornerIdx;
        const bool   valid = res.validCount[cid] > 0;
        return {
            res.tangents[cid], valid ? (res.signSum[cid] >= 0) : true, valid};
    };

    // Valid corners share a vertex only if handedness and direction agree;
    // invalid (zero) corners share only with other invalid corners.
    auto isCompatible = [](const CornerTangent& a, const CornerTangent& b) {
        return (a.valid == b.valid) &&
               (!a.valid || (a.rightHanded == b.rightHanded &&
                             a.tangent.dot(b.tangent) >= COS_TOL));
    };

    auto assignToVertex = [](auto v, const CornerTangent& ct) {
        v.tangent() = ct.valid ? ct.tangent.template cast<TScalar>() :
                                 TangentType(0, 0, 0);
        v.tangentRightHanded() = ct.rightHanded;
    };

    return splitVerticesByCornerAttribute(
        mesh, cornerAttrGetter, isCompatible, assignToVertex);
}

// Applies per-corner tangents without modifying topology by averaging valid
// incident corner tangents and majority handedness per vertex.
template<FaceMeshConcept MeshType>
void applyCornerTangentsAveraged(
    MeshType&                   mesh,
    const std::vector<size_t>&  faceCornerOffs,
    const CornerTangentsResult& res,
    size_t&                     degenerateCorners)
{
    using IdxType     = IndexType<MeshType>;
    using VertType    = vcl::VertexType<MeshType>;
    using TangentType = typename VertType::TangentType;
    using TScalar     = typename TangentType::ScalarType;

    const IdxType        origVertSize = mesh.vertexContainerSize();
    std::vector<Point3f> accTangent(origVertSize, Point3f(0.f, 0.f, 0.f));
    std::vector<int>     accSign(origVertSize, 0);
    std::vector<uint>    accCount(origVertSize, 0);

    for (const auto f : mesh.faces()) {
        const IdxType fi   = f.index();
        const size_t  base = faceCornerOffs[fi];
        const uint    nv   = f.vertexCount();

        for (uint c = 0; c < nv; ++c) {
            const size_t cid = base + c;
            if (res.validCount[cid] > 0) {
                const IdxType vid = f.vertexIndex(c);
                accTangent[vid] += res.tangents[cid];
                accSign[vid] += (res.signSum[cid] >= 0 ? 1 : -1);
                accCount[vid] += 1;
            }
        }
    }

    for (auto v : mesh.vertices()) {
        const IdxType vi = v.index();
        if (accCount[vi] > 0) {
            const float sqrNorm = accTangent[vi].squaredNorm();
            if (sqrNorm > 0.0f && std::isfinite(sqrNorm)) {
                const Point3f T        = accTangent[vi] / std::sqrt(sqrNorm);
                v.tangent()            = T.template cast<TScalar>();
                v.tangentRightHanded() = (accSign[vi] >= 0);
            }
            else {
                // Opposite incident corner tangents cancelled out; vertex keeps
                // its cleared zero tangent.
                ++degenerateCorners;
            }
        }
    }
}

} // namespace detail

/**
 * @brief Sets to zero the tangents of all the vertices of the mesh (with
 * `tangentRightHanded = true`), including the unreferenced ones.
 *
 * Requirements:
 * - Mesh:
 *   - Vertices:
 *     - Tangent
 *
 * @tparam MeshType: The type of the mesh. Must satisfy MeshConcept.
 * @tparam LogType: The type of the logger. Must satisfy LoggerConcept.
 *
 * @param[in,out] mesh: The mesh on which to clear the vertex tangents.
 * @param[in,out] log: The logger used to log the performed operations.
 *
 * @throws vcl::MissingComponentException if the mesh does not have the
 * Vertex Tangent component available.
 *
 * @ingroup update
 */
template<MeshConcept MeshType, LoggerConcept LogType = NullLogger>
void clearVertexTangents(MeshType& mesh, LogType& log = nullLogger)
{
    requireVertexTangent(mesh);

    using VertType    = vcl::VertexType<MeshType>;
    using TangentType = typename VertType::TangentType;

    log.log(0, "Clearing per-Vertex tangents...");

    for (auto v : mesh.vertices()) {
        v.tangent()            = TangentType(0, 0, 0);
        v.tangentRightHanded() = true;
    }

    log.log(100, "Per-Vertex tangents cleared.");
}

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
 * @tparam UVGetter: Callable with signature `uv(IndexType<MeshType> faceIdx,
 * uint cornerIdx)` returning a 2D texture coordinate (supporting `.u()/.v()` or
 * `.x()/.y()`).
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
 *
 * @throws vcl::MissingComponentException if the mesh does not have the Vertex
 * Tangent component available, or has neither Vertex Normal nor Face Wedge
 * Normals available.
 *
 * @ingroup update
 */
template<
    FaceMeshConcept MeshType,
    typename UVGetter,
    LoggerConcept LogType = NullLogger>
requires std::invocable<UVGetter, IndexType<MeshType>, uint>
IndexType<MeshType> updateVertexTangentsMikkTSpace(
    MeshType&  mesh,
    UVGetter&& uvGetter,
    bool       splitVertices = true,
    LogType&   log           = nullLogger)
{
    requireVertexTangent(mesh);

    const bool useWedgeNormals = detail::resolveTangentNormalSource(mesh);

    log.log(0, "Updating per-Vertex tangents (MikkTSpace)...");

    clearVertexTangents(mesh);

    if (mesh.faceCount() == 0) {
        log.log(100, "Per-Vertex tangents updated (no faces).");
        return 0;
    }

    std::vector<size_t> faceCornerOffs;
    size_t              totalCorners = 0;
    auto mikkFaces = detail::buildMikkFaces(mesh, faceCornerOffs, totalCorners);

    if (mikkFaces.empty()) {
        log.log(100, "Per-Vertex tangents updated (no valid faces).");
        return 0;
    }

    mikkFaces = detail::filterDegenerateUVFaces(mesh, mikkFaces, uvGetter);
    if (mikkFaces.empty()) {
        log.log(
            log.WARNING_LOG,
            "All faces have degenerate or invalid UVs; vertex tangents set to "
            "zero.");
        log.log(100, "Per-Vertex tangents updated (degenerate UVs).");
        return 0;
    }

    detail::CornerTangentsResult result = detail::runMikkTSpace(
        mesh,
        uvGetter,
        useWedgeNormals,
        mikkFaces,
        faceCornerOffs,
        totalCorners);

    if (!result.ok) {
        log.log(
            log.WARNING_LOG,
            "MikkTSpace failed to generate tangent space; vertex tangents set "
            "to zero.");
        return 0;
    }

    log.log(60, "Applying computed tangents to mesh vertices...");

    size_t              degenerateCorners = result.degenerateCorners;
    IndexType<MeshType> splitCount        = 0;

    if (splitVertices) {
        splitCount =
            detail::applyCornerTangentsWithSplit(mesh, faceCornerOffs, result);
    }
    else {
        detail::applyCornerTangentsAveraged(
            mesh, faceCornerOffs, result, degenerateCorners);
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
 *
 * @throws vcl::MissingComponentException if the mesh does not have the Vertex
 * Tangent component available, has neither Vertex Normal nor Face Wedge Normals
 * available, or has neither Vertex TexCoord nor Face Wedge TexCoords available.
 *
 * @ingroup update
 */
template<FaceMeshConcept MeshType, LoggerConcept LogType = NullLogger>
IndexType<MeshType> updateVertexTangentsMikkTSpace(
    MeshType& mesh,
    bool      splitVertices = true,
    LogType&  log           = nullLogger)
{
    using IdxType = IndexType<MeshType>;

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
            auto uvGetter = [&mesh](IdxType faceIdx, uint cornerIdx) {
                return mesh.face(faceIdx).wedge(cornerIdx).texCoord();
            };
            return updateVertexTangentsMikkTSpace(
                mesh, uvGetter, splitVertices, log);
        }
    }

    if constexpr (HasVertexTexCoord<MeshType>) {
        auto uvGetter = [&mesh](IdxType faceIdx, uint cornerIdx) {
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
 *
 * @throws vcl::MissingComponentException if required mesh components are not
 * available.
 *
 * @ingroup update
 */
template<FaceMeshConcept MeshType, LoggerConcept LogType = NullLogger>
IndexType<MeshType> updateVertexTangents(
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
 * Requirements:
 * - Mesh:
 *   - Vertices:
 *     - Tangent
 *     - Normal (if Face Wedge Normals are not available)
 *   - Faces:
 *     - Wedge Normals (optional, used if available)
 *
 * @tparam MeshType: The type of the mesh. Must satisfy FaceMeshConcept.
 * @tparam UVGetter: Callable with signature `uv(IndexType<MeshType> faceIdx,
 * uint cornerIdx)` returning a 2D texture coordinate (supporting `.u()/.v()` or
 * `.x()/.y()`).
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
 *
 * @throws vcl::MissingComponentException if required mesh components are not
 * available.
 *
 * @ingroup update
 */
template<
    FaceMeshConcept MeshType,
    typename UVGetter,
    LoggerConcept LogType = NullLogger>
requires std::invocable<UVGetter, IndexType<MeshType>, uint>
IndexType<MeshType> updateVertexTangents(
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
