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
#include <cstddef>
#include <cstdint>
#include <limits>
#include <utility>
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
// face and its local wedge indices (for >4-gons triangulated via earCut).
// wedgeValidMask has bit c set iff wedge c is eligible to receive a valid
// tangent from MikkTSpace (filtering out untouched dummy (1,0,0) outputs).
template<typename IdxType>
struct MikkFaceRecord
{
    IdxType faceIdx        = 0;
    uint    numVerts       = 0;
    uint    wedges[4]      = {0, 0, 0, 0};
    uint8_t wedgeValidMask = 0;
};

struct WeldedWedgeKey
{
    float nx, ny, nz;
    float u, v;

    bool operator==(const WeldedWedgeKey&) const = default;
};

struct WedgeTangent
{
    Point3f tangent     = Point3f(0.f, 0.f, 0.f);
    bool    rightHanded = true;
    bool    valid       = false;
};

// Flat per-wedge MikkTSpace outputs indexed by faceWedgeOffs[fi] + wedgeIdx.
// Wedges of >4-gons hit by multiple earCut sub-triangles accumulate into
// tangents/signSum and are finalized using validCount.
struct WedgeTangentsResult
{
    bool                 ok = false;
    std::vector<Point3f> tangents;
    std::vector<int>     signSum;
    std::vector<uint>    validCount;
    size_t               degenerateWedges = 0;
};

template<typename MeshType, typename UVGetter>
struct MikkTSpaceUserData
{
    using IdxType = IndexType<MeshType>;

    const MeshType*                             mesh            = nullptr;
    const UVGetter*                             uvGetter        = nullptr;
    bool                                        useWedgeNormals = false;
    const std::vector<MikkFaceRecord<IdxType>>* mikkFaces       = nullptr;
    const std::vector<size_t>*                  faceWedgeOffs   = nullptr;
    WedgeTangentsResult*                        result          = nullptr;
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

// Resolves whether to use face wedge texcoords or vertex texcoords
// for the mesh. If both are available, face wedge texcoords are preferred.
template<FaceMeshConcept MeshType>
bool resolveTexCoordsSource(const MeshType& mesh)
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

    return useWedgeTexCoords;
}

// Builds a compact list of 3/4-vertex faces for MikkTSpace (triangulating
// polygons with >4 vertices via earCut) and flat per-wedge offsets.
template<FaceMeshConcept MeshType>
std::vector<MikkFaceRecord<IndexType<MeshType>>> buildMikkFaces(
    const MeshType&      mesh,
    std::vector<size_t>& faceWedgeOffs,
    size_t&              totalWedges)
{
    using IdxType = IndexType<MeshType>;

    faceWedgeOffs.assign(
        mesh.faceContainerSize(), std::numeric_limits<size_t>::max());
    std::vector<MikkFaceRecord<IdxType>> mikkFaces;
    mikkFaces.reserve(mesh.faceCount());

    totalWedges = 0;
    for (const auto f : mesh.faces()) {
        const IdxType fi  = f.index();
        const uint    nv  = f.vertexCount();
        faceWedgeOffs[fi] = totalWedges;
        totalWedges += nv;

        if (nv == 3 || nv == 4) {
            MikkFaceRecord<IdxType> rec;
            rec.faceIdx  = fi;
            rec.numVerts = nv;
            for (uint c = 0; c < nv; ++c) {
                rec.wedges[c] = c;
            }
            mikkFaces.push_back(rec);
        }
        else if (nv > 4) {
            std::vector<uint> tris = earCut(f);
            for (size_t t = 0; t + 2 < tris.size(); t += 3) {
                MikkFaceRecord<IdxType> rec;
                rec.faceIdx   = fi;
                rec.numVerts  = 3;
                rec.wedges[0] = tris[t];
                rec.wedges[1] = tris[t + 1];
                rec.wedges[2] = tris[t + 2];
                mikkFaces.push_back(rec);
            }
        }
    }

    return mikkFaces;
}

// Reads and normalizes the normal of a face wedge (the Face Wedge Normal if
// available, else the Vertex Normal). Returns false and writes (0, 0, 0) if
// zero or non-finite.
template<FaceMeshConcept MeshType>
bool readNormalizedWedgeNormal(
    const MeshType&     mesh,
    IndexType<MeshType> faceIdx,
    uint                wedgeIdx,
    bool                useWedgeNormals,
    float               out[3])
{
    const auto f         = mesh.face(faceIdx);
    auto       normalize = [&](const auto& n) -> bool {
        const float nx      = static_cast<float>(n.x());
        const float ny      = static_cast<float>(n.y());
        const float nz      = static_cast<float>(n.z());
        const float sqrNorm = nx * nx + ny * ny + nz * nz;
        if (!std::isfinite(sqrNorm) || !(sqrNorm > 0.0f)) {
            out[0] = 0.0f;
            out[1] = 0.0f;
            out[2] = 0.0f;
            return false;
        }
        const float invNorm = 1.0f / std::sqrt(sqrNorm);
        out[0]              = nx * invNorm;
        out[1]              = ny * invNorm;
        out[2]              = nz * invNorm;
        return true;
    };

    if constexpr (HasFaceWedgeNormals<MeshType>) {
        if (useWedgeNormals) {
            return normalize(f.wedge(wedgeIdx).normal());
        }
    }
    if constexpr (HasVertexNormal<MeshType>) {
        return normalize(f.vertex(wedgeIdx).normal());
    }
    out[0] = 0.0f;
    out[1] = 0.0f;
    out[2] = 0.0f;
    return false;
}

template<typename IdxType>
struct WeldedEdgeEntry
{
    IdxType        toVert;
    WeldedWedgeKey fromKey;
    WeldedWedgeKey toKey;
};

// Returns true iff triangle (c0, c1, c2) has two coinciding float positions
// (matching MikkTSpace's MARK_DEGENERATE check).
template<FaceMeshConcept MeshType>
bool isCollapsedTriPos(
    const MeshType&     mesh,
    IndexType<MeshType> faceIdx,
    uint                c0,
    uint                c1,
    uint                c2)
{
    const auto  f   = mesh.face(faceIdx);
    const auto& vp0 = f.vertex(c0).position();
    const auto& vp1 = f.vertex(c1).position();
    const auto& vp2 = f.vertex(c2).position();

    const Point3f p0(
        static_cast<float>(vp0.x()),
        static_cast<float>(vp0.y()),
        static_cast<float>(vp0.z()));
    const Point3f p1(
        static_cast<float>(vp1.x()),
        static_cast<float>(vp1.y()),
        static_cast<float>(vp1.z()));
    const Point3f p2(
        static_cast<float>(vp2.x()),
        static_cast<float>(vp2.y()),
        static_cast<float>(vp2.z()));

    return (p0 == p1) || (p0 == p2) || (p1 == p2);
}

// Checks that all wedges of a MikkFaceRecord have finite positions and UVs.
template<FaceMeshConcept MeshType, typename UVGetter>
bool hasFiniteFacePosAndUV(
    const MeshType&                            mesh,
    const UVGetter&                            uvGetter,
    const MikkFaceRecord<IndexType<MeshType>>& rec)
{
    const auto f = mesh.face(rec.faceIdx);
    for (uint c = 0; c < rec.numVerts; ++c) {
        const uint  lc = rec.wedges[c];
        const auto& p  = f.vertex(lc).position();
        if (!std::isfinite(static_cast<float>(p.x())) ||
            !std::isfinite(static_cast<float>(p.y())) ||
            !std::isfinite(static_cast<float>(p.z()))) {
            return false;
        }
        float uv[2];
        extractUVFloat(uvGetter(rec.faceIdx, lc), uv);
        if (!std::isfinite(uv[0]) || !std::isfinite(uv[1])) {
            return false;
        }
    }
    return true;
}

// Checks MikkTSpace's non-degeneracy conditions for a triangle in float
// precision: distinct vertex positions, non-zero UV area, and non-zero
// first-order surface derivatives (matching InitTriInfo's FLT_MIN threshold).
template<FaceMeshConcept MeshType, typename UVGetter>
bool hasValidTriPosAndUV(
    const MeshType&     mesh,
    const UVGetter&     uvGetter,
    IndexType<MeshType> faceIdx,
    uint                c0,
    uint                c1,
    uint                c2)
{
    const auto  f   = mesh.face(faceIdx);
    const auto& vp0 = f.vertex(c0).position();
    const auto& vp1 = f.vertex(c1).position();
    const auto& vp2 = f.vertex(c2).position();

    const Point3f p0(
        static_cast<float>(vp0.x()),
        static_cast<float>(vp0.y()),
        static_cast<float>(vp0.z()));
    const Point3f p1(
        static_cast<float>(vp1.x()),
        static_cast<float>(vp1.y()),
        static_cast<float>(vp1.z()));
    const Point3f p2(
        static_cast<float>(vp2.x()),
        static_cast<float>(vp2.y()),
        static_cast<float>(vp2.z()));

    if (p0 == p1 || p0 == p2 || p1 == p2) {
        return false;
    }

    float uv0[2], uv1[2], uv2[2];
    extractUVFloat(uvGetter(faceIdx, c0), uv0);
    extractUVFloat(uvGetter(faceIdx, c1), uv1);
    extractUVFloat(uvGetter(faceIdx, c2), uv2);

    const float du1     = uv1[0] - uv0[0];
    const float dv1     = uv1[1] - uv0[1];
    const float du2     = uv2[0] - uv0[0];
    const float dv2     = uv2[1] - uv0[1];
    const float absArea = std::fabs(du1 * dv2 - dv1 * du2);
    if (!(absArea > FLT_MIN)) {
        return false;
    }

    const Point3f d1   = p1 - p0;
    const Point3f d2   = p2 - p0;
    const Point3f vOs  = d1 * dv2 - d2 * dv1;
    const Point3f vOt  = d2 * du1 - d1 * du2;
    const float   magS = vOs.norm() / absArea;
    const float   magT = vOt.norm() / absArea;
    return (magS > FLT_MIN) && (magT > FLT_MIN);
}

// Filters out non-finite faces and degenerate (UV or geometry) faces that
// cannot inherit tangents from any valid neighbor, and sets wedgeValidMask on
// each kept face so untouched degenerate wedges do not receive MikkTSpace's
// dummy (1, 0, 0) / fSign = -1 default.
template<FaceMeshConcept MeshType, typename UVGetter>
std::vector<MikkFaceRecord<IndexType<MeshType>>> filterDegenerateFaces(
    const MeshType&                                         mesh,
    const std::vector<MikkFaceRecord<IndexType<MeshType>>>& mikkFaces,
    const UVGetter&                                         uvGetter,
    bool                                                    useWedgeNormals)
{
    using IdxType = IndexType<MeshType>;

    std::vector<uint8_t> faceFinite(mikkFaces.size(), 0);
    std::vector<uint8_t> faceValidMask(mikkFaces.size(), 0);
    bool                 hasAnyDegenerate = false;
    bool                 hasAnyNonFinite  = false;

    // Pass 1: validate finiteness and non-degenerate geometry/UV per face.
    for (size_t i = 0; i < mikkFaces.size(); ++i) {
        const auto& rec = mikkFaces[i];
        if (!hasFiniteFacePosAndUV(mesh, uvGetter, rec)) {
            hasAnyNonFinite = true;
            continue;
        }
        faceFinite[i] = 1;

        uint8_t mask = 0;
        if (rec.numVerts == 3) {
            if (hasValidTriPosAndUV(
                    mesh,
                    uvGetter,
                    rec.faceIdx,
                    rec.wedges[0],
                    rec.wedges[1],
                    rec.wedges[2])) {
                mask = 0b0111;
            }
        }
        else if (rec.numVerts == 4) {
            // Check both quad diagonals since MikkTSpace splits along the
            // shorter diagonal.
            if (hasValidTriPosAndUV(
                    mesh,
                    uvGetter,
                    rec.faceIdx,
                    rec.wedges[0],
                    rec.wedges[1],
                    rec.wedges[2])) {
                mask |= 0b0111;
            }
            if (hasValidTriPosAndUV(
                    mesh,
                    uvGetter,
                    rec.faceIdx,
                    rec.wedges[0],
                    rec.wedges[2],
                    rec.wedges[3])) {
                mask |= 0b1101;
            }
            if (hasValidTriPosAndUV(
                    mesh,
                    uvGetter,
                    rec.faceIdx,
                    rec.wedges[0],
                    rec.wedges[1],
                    rec.wedges[3])) {
                mask |= 0b1011;
            }
            if (hasValidTriPosAndUV(
                    mesh,
                    uvGetter,
                    rec.faceIdx,
                    rec.wedges[1],
                    rec.wedges[2],
                    rec.wedges[3])) {
                mask |= 0b1110;
            }

            // For a quad with one valid triangle and one coinciding wedge
            // (QUAD_ONE_DEGEN_TRI), MikkTSpace's DegenEpilogue copies the
            // tangent from the coinciding valid wedge.
            if (mask != 0 && mask != 0b1111) {
                const auto f = mesh.face(rec.faceIdx);
                for (uint c = 0; c < 4; ++c) {
                    if ((mask & (1u << c)) != 0)
                        continue;
                    const auto&   pm = f.vertex(rec.wedges[c]).position();
                    const Point3f pmf(
                        static_cast<float>(pm.x()),
                        static_cast<float>(pm.y()),
                        static_cast<float>(pm.z()));
                    for (uint v = 0; v < 4; ++v) {
                        if ((mask & (1u << v)) == 0)
                            continue;
                        const auto&   pv = f.vertex(rec.wedges[v]).position();
                        const Point3f pvf(
                            static_cast<float>(pv.x()),
                            static_cast<float>(pv.y()),
                            static_cast<float>(pv.z()));
                        if (pmf == pvf) {
                            mask |= static_cast<uint8_t>(1u << c);
                            break;
                        }
                    }
                }
            }
        }

        faceValidMask[i] = mask;
        const uint8_t fullMask =
            static_cast<uint8_t>((1u << rec.numVerts) - 1u);
        if (mask != fullMask) {
            hasAnyDegenerate = true;
        }
    }

    // Fast path: all finite faces are completely valid.
    if (!hasAnyDegenerate) {
        std::vector<MikkFaceRecord<IdxType>> filteredFaces;
        filteredFaces.reserve(mikkFaces.size());
        for (size_t i = 0; i < mikkFaces.size(); ++i) {
            if (!hasAnyNonFinite || faceFinite[i]) {
                auto rec           = mikkFaces[i];
                rec.wedgeValidMask = faceValidMask[i];
                filteredFaces.push_back(rec);
            }
        }
        return filteredFaces;
    }

    // Pass 2: for faces with degenerate wedges, determine which wedges can
    // actually inherit a tangent in MikkTSpace:
    // - Collapsed-position faces (MARK_DEGENERATE) inherit per welded vertex in
    //   DegenEpilogue().
    // - Non-collapsed degenerate-UV faces (GROUP_WITH_ANY) inherit only across
    //   shared opposite-oriented welded edges in Build4RuleGroups().
    auto makeWedgeKey = [&](IdxType faceIdx, uint wedgeIdx) {
        float norm[3];
        float uv[2];
        readNormalizedWedgeNormal(
            mesh, faceIdx, wedgeIdx, useWedgeNormals, norm);
        extractUVFloat(uvGetter(faceIdx, wedgeIdx), uv);
        return WeldedWedgeKey {norm[0], norm[1], norm[2], uv[0], uv[1]};
    };

    std::vector<std::vector<WeldedWedgeKey>> validVertKeys(
        mesh.vertexContainerSize());
    std::vector<std::vector<WeldedEdgeEntry<IdxType>>> validEdgesFrom(
        mesh.vertexContainerSize());

    for (size_t i = 0; i < mikkFaces.size(); ++i) {
        const uint8_t mask = faceValidMask[i];
        if (mask == 0)
            continue;
        const auto&    rec = mikkFaces[i];
        const auto     f   = mesh.face(rec.faceIdx);
        WeldedWedgeKey keys[4];
        IdxType        vids[4];
        for (uint c = 0; c < rec.numVerts; ++c) {
            vids[c] = f.vertexIndex(rec.wedges[c]);
            if ((mask & (1u << c)) != 0) {
                keys[c]      = makeWedgeKey(rec.faceIdx, rec.wedges[c]);
                auto& vec    = validVertKeys[vids[c]];
                bool  exists = false;
                for (const auto& k : vec) {
                    if (k == keys[c]) {
                        exists = true;
                        break;
                    }
                }
                if (!exists) {
                    vec.push_back(keys[c]);
                }
            }
        }
        for (uint c = 0; c < rec.numVerts; ++c) {
            const uint cNext = (c + 1) % rec.numVerts;
            if ((mask & (1u << c)) != 0 && (mask & (1u << cNext)) != 0) {
                validEdgesFrom[vids[c]].push_back(
                    {vids[cNext], keys[c], keys[cNext]});
            }
        }
    }

    std::vector<MikkFaceRecord<IdxType>> filteredFaces;
    filteredFaces.reserve(mikkFaces.size());
    for (size_t i = 0; i < mikkFaces.size(); ++i) {
        if (!faceFinite[i])
            continue;
        auto          rec  = mikkFaces[i];
        uint8_t       mask = faceValidMask[i];
        const uint8_t fullMask =
            static_cast<uint8_t>((1u << rec.numVerts) - 1u);
        if (mask != fullMask) {
            const auto f             = mesh.face(rec.faceIdx);
            const bool collapsedGeom = (rec.numVerts == 3) ?
                                           isCollapsedTriPos(
                                               mesh,
                                               rec.faceIdx,
                                               rec.wedges[0],
                                               rec.wedges[1],
                                               rec.wedges[2]) :
                                           (isCollapsedTriPos(
                                                mesh,
                                                rec.faceIdx,
                                                rec.wedges[0],
                                                rec.wedges[1],
                                                rec.wedges[2]) ||
                                            isCollapsedTriPos(
                                                mesh,
                                                rec.faceIdx,
                                                rec.wedges[0],
                                                rec.wedges[2],
                                                rec.wedges[3]) ||
                                            isCollapsedTriPos(
                                                mesh,
                                                rec.faceIdx,
                                                rec.wedges[1],
                                                rec.wedges[2],
                                                rec.wedges[3]));

            WeldedWedgeKey keys[4];
            IdxType        vids[4];
            for (uint c = 0; c < rec.numVerts; ++c) {
                vids[c] = f.vertexIndex(rec.wedges[c]);
                keys[c] = makeWedgeKey(rec.faceIdx, rec.wedges[c]);
            }

            if (collapsedGeom) {
                // DegenEpilogue() copies from any good triangle sharing a
                // welded vertex.
                for (uint c = 0; c < rec.numVerts; ++c) {
                    if ((mask & (1u << c)) != 0)
                        continue;
                    for (const auto& k : validVertKeys[vids[c]]) {
                        if (k == keys[c]) {
                            mask |= static_cast<uint8_t>(1u << c);
                            break;
                        }
                    }
                }
            }
            else {
                // GROUP_WITH_ANY faces only join a valid group across a shared
                // opposite-oriented welded edge.
                for (uint c = 0; c < rec.numVerts; ++c) {
                    const uint cNext = (c + 1) % rec.numVerts;
                    for (const auto& e : validEdgesFrom[vids[cNext]]) {
                        if (e.toVert == vids[c] && e.fromKey == keys[cNext] &&
                            e.toKey == keys[c]) {
                            mask |= static_cast<uint8_t>(1u << c);
                            mask |= static_cast<uint8_t>(1u << cNext);
                            break;
                        }
                    }
                }
            }
        }
        if (mask != 0) {
            rec.wedgeValidMask = mask;
            filteredFaces.push_back(rec);
        }
    }

    return filteredFaces;
}

// Wires up MikkTSpace C callbacks, executes genTangSpaceDefault, and normalizes
// multi-hit wedges coming from triangulated >4-gon faces.
template<FaceMeshConcept MeshType, typename UVGetter>
WedgeTangentsResult runMikkTSpace(
    const MeshType&                                         mesh,
    const UVGetter&                                         uvGetter,
    bool                                                    useWedgeNormals,
    const std::vector<MikkFaceRecord<IndexType<MeshType>>>& mikkFaces,
    const std::vector<size_t>&                              faceWedgeOffs,
    size_t                                                  totalWedges)
{
    WedgeTangentsResult res;
    res.tangents.assign(totalWedges, Point3f(0.f, 0.f, 0.f));
    res.signSum.assign(totalWedges, 0);
    res.validCount.assign(totalWedges, 0);

    using UserData = MikkTSpaceUserData<MeshType, UVGetter>;
    UserData userData;
    userData.mesh            = &mesh;
    userData.uvGetter        = &uvGetter;
    userData.useWedgeNormals = useWedgeNormals;
    userData.mikkFaces       = &mikkFaces;
    userData.faceWedgeOffs   = &faceWedgeOffs;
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
        const auto& p   = f.vertex(rec.wedges[iVert]).position();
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
        readNormalizedWedgeNormal(
            *d->mesh,
            rec.faceIdx,
            rec.wedges[iVert],
            d->useWedgeNormals,
            fvNormOut);
    };

    iface.m_getTexCoord = [](const mikktspace::SMikkTSpaceContext* ctx,
                             float                                 fvTexcOut[],
                             const int                             iFace,
                             const int                             iVert) {
        const auto* d   = static_cast<const UserData*>(ctx->m_pUserData);
        const auto& rec = (*d->mikkFaces)[iFace];
        const auto  uv  = (*d->uvGetter)(rec.faceIdx, rec.wedges[iVert]);
        extractUVFloat(uv, fvTexcOut);
    };

    iface.m_setTSpaceBasic = [](const mikktspace::SMikkTSpaceContext* ctx,
                                const float fvTangent[],
                                const float fSign,
                                const int   iFace,
                                const int   iVert) {
        auto*       d   = static_cast<UserData*>(ctx->m_pUserData);
        const auto& rec = (*d->mikkFaces)[iFace];
        // Ignore wedges that cannot receive a computed/inherited tangent in
        // MikkTSpace (avoids accepting its dummy (1,0,0), fSign=-1 default).
        if ((rec.wedgeValidMask & (1u << iVert)) == 0) {
            return;
        }
        const uint lc = rec.wedges[iVert];
        // Reject wedges with zero or non-finite normals.
        float norm[3];
        if (!readNormalizedWedgeNormal(
                *d->mesh, rec.faceIdx, lc, d->useWedgeNormals, norm)) {
            return;
        }
        const size_t cid = (*d->faceWedgeOffs)[rec.faceIdx] + lc;

        const bool finite = std::isfinite(fvTangent[0]) &&
                            std::isfinite(fvTangent[1]) &&
                            std::isfinite(fvTangent[2]) && std::isfinite(fSign);
        const float sqrNorm = fvTangent[0] * fvTangent[0] +
                              fvTangent[1] * fvTangent[1] +
                              fvTangent[2] * fvTangent[2];

        // Accumulate across sub-triangles (tri/quad wedges are hit once;
        // >4-gon wedges shared by multiple earCut sub-triangles are averaged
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

    // Finalize per-wedge tangents: count missing wedges and normalize wedges
    // hit by multiple earCut sub-triangles (single-hit wedges are already unit
    // length from MikkTSpace).
    for (size_t cid = 0; cid < totalWedges; ++cid) {
        if (res.validCount[cid] == 0) {
            ++res.degenerateWedges;
        }
        else if (res.validCount[cid] > 1) {
            const float sqrNorm = res.tangents[cid].squaredNorm();
            if (sqrNorm > 0.0f && std::isfinite(sqrNorm)) {
                res.tangents[cid] /= std::sqrt(sqrNorm);
            }
            else {
                res.tangents[cid]   = Point3f(0.f, 0.f, 0.f);
                res.validCount[cid] = 0;
                ++res.degenerateWedges;
            }
        }
    }

    return res;
}

// Applies per-wedge tangents to mesh vertices, splitting vertices whenever
// incident wedges disagree on handedness or tangent direction.
template<FaceMeshConcept MeshType>
IndexType<MeshType> applyWedgeTangentsWithSplit(
    MeshType&                  mesh,
    const std::vector<size_t>& faceWedgeOffs,
    const WedgeTangentsResult& res)
{
    using IdxType     = IndexType<MeshType>;
    using VertType    = vcl::VertexType<MeshType>;
    using TangentType = typename VertType::TangentType;
    using TScalar     = typename TangentType::ScalarType;

    // Cosine threshold (~0.81 deg) for merging compatible wedge tangents
    // without triggering unnecessary splits from floating-point rounding.
    constexpr float COS_TOL = 0.9999f;

    auto wedgeAttrGetter = [&](IdxType faceIdx, uint wedgeIdx) -> WedgeTangent {
        const size_t cid   = faceWedgeOffs[faceIdx] + wedgeIdx;
        const bool   valid = res.validCount[cid] > 0;
        return {
            res.tangents[cid], valid ? (res.signSum[cid] >= 0) : true, valid};
    };

    // Valid wedges share a vertex only if handedness and direction agree;
    // invalid (zero) wedges share only with other invalid wedges.
    auto isCompatible = [](const WedgeTangent& a, const WedgeTangent& b) {
        return (a.valid == b.valid) &&
               (!a.valid || (a.rightHanded == b.rightHanded &&
                             a.tangent.dot(b.tangent) >= COS_TOL));
    };

    auto assignToVertex = [](auto v, const WedgeTangent& ct) {
        v.tangent() = ct.valid ? ct.tangent.template cast<TScalar>() :
                                 TangentType(0, 0, 0);
        v.tangentRightHanded() = ct.rightHanded;
    };

    return splitVerticesByWedgeAttribute(
        mesh, wedgeAttrGetter, isCompatible, assignToVertex);
}

// Applies per-wedge tangents without modifying topology by averaging valid
// incident wedge tangents and majority handedness per vertex. Returns the
// number of vertices whose opposing incident tangents cancelled out.
template<FaceMeshConcept MeshType>
size_t applyWedgeTangentsAveraged(
    MeshType&                  mesh,
    const std::vector<size_t>& faceWedgeOffs,
    const WedgeTangentsResult& res)
{
    using IdxType     = IndexType<MeshType>;
    using VertType    = vcl::VertexType<MeshType>;
    using TangentType = typename VertType::TangentType;
    using TScalar     = typename TangentType::ScalarType;

    const size_t         origVertSize = mesh.vertexContainerSize();
    std::vector<Point3f> accTangent(origVertSize, Point3f(0.f, 0.f, 0.f));
    std::vector<int>     accSign(origVertSize, 0);
    std::vector<uint>    accCount(origVertSize, 0);

    for (const auto f : mesh.faces()) {
        const IdxType fi   = f.index();
        const size_t  base = faceWedgeOffs[fi];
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

    size_t cancelledVertices = 0;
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
                // Opposite incident wedge tangents cancelled out; vertex keeps
                // its cleared zero tangent.
                ++cancelledVertices;
            }
        }
    }

    return cancelledVertices;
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
 * This function computes per-wedge tangents via MikkTSpace and stores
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
 * their results are mapped back to the original face wedges.
 *
 * If @p splitVertices is `true` (default), vertices shared by incident face
 * wedges with incompatible tangents or opposite handedness (e.g., at mirrored
 * UV seams) are duplicated and the corresponding face vertex indices are
 * updated.
 *
 * Wedges whose tangent cannot be computed (e.g., collapsed/degenerate UVs or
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
 * uint wedgeIdx)` returning a 2D texture coordinate (supporting `.u()/.v()` or
 * `.x()/.y()`).
 * @tparam LogType: The type of the logger. Must satisfy LoggerConcept.
 *
 * @param[in,out] mesh: The mesh on which to compute vertex tangents.
 * @param[in] uvGetter: Callable returning the UV coordinate for `(faceIdx,
 * wedgeIdx)`.
 * @param[in] splitVertices: If `true` (default), split vertices at
 * incompatible tangent discontinuities (vertex and face adjacencies, if
 * present, are not updated). If `false`, average incident wedge tangents per
 * vertex without modifying topology.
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

    std::vector<size_t> faceWedgeOffs;
    size_t              totalWedges = 0;
    auto mikkFaces = detail::buildMikkFaces(mesh, faceWedgeOffs, totalWedges);

    if (mikkFaces.empty()) {
        log.log(100, "Per-Vertex tangents updated (no valid faces).");
        return 0;
    }

    mikkFaces = detail::filterDegenerateFaces(
        mesh, mikkFaces, uvGetter, useWedgeNormals);
    if (mikkFaces.empty()) {
        log.log(
            log.WARNING_LOG,
            "All faces have degenerate or invalid geometry/UVs; vertex "
            "tangents set to zero.");
        log.log(100, "Per-Vertex tangents updated (degenerate faces).");
        return 0;
    }

    detail::WedgeTangentsResult result = detail::runMikkTSpace(
        mesh, uvGetter, useWedgeNormals, mikkFaces, faceWedgeOffs, totalWedges);

    if (!result.ok) {
        log.log(
            log.WARNING_LOG,
            "MikkTSpace failed to generate tangent space; vertex tangents set "
            "to zero.");
        log.log(100, "Per-Vertex tangents updated (MikkTSpace failed).");
        return 0;
    }

    log.log(60, "Applying computed tangents to mesh vertices...");

    const size_t        degenerateWedges  = result.degenerateWedges;
    size_t              cancelledVertices = 0;
    IndexType<MeshType> splitCount        = 0;

    if (splitVertices) {
        splitCount =
            detail::applyWedgeTangentsWithSplit(mesh, faceWedgeOffs, result);
    }
    else {
        cancelledVertices =
            detail::applyWedgeTangentsAveraged(mesh, faceWedgeOffs, result);
    }

    if (degenerateWedges > 0) {
        log.log(
            log.WARNING_LOG,
            "{} wedge(s) produced degenerate or invalid tangents and were "
            "set to zero.",
            degenerateWedges);
    }
    if (cancelledVertices > 0) {
        log.log(
            log.WARNING_LOG,
            "{} vertex/vertices had cancelling incident tangents and were set "
            "to zero.",
            cancelledVertices);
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
 * incompatible tangent discontinuities (vertex and face adjacencies, if
 * present, are not updated). If `false`, average incident wedge tangents per
 * vertex without modifying topology.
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

    bool useWedgeTexCoords = detail::resolveTexCoordsSource(mesh);

    if constexpr (HasFaceWedgeTexCoords<MeshType>) {
        if (useWedgeTexCoords) {
            auto uvGetter = [&mesh](IdxType faceIdx, uint wedgeIdx) {
                return mesh.face(faceIdx).wedge(wedgeIdx).texCoord();
            };
            return updateVertexTangentsMikkTSpace(
                mesh, uvGetter, splitVertices, log);
        }
    }

    if constexpr (HasVertexTexCoord<MeshType>) {
        auto uvGetter = [&mesh](IdxType faceIdx, uint wedgeIdx) {
            return mesh.face(faceIdx).vertex(wedgeIdx).texCoord();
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
 * incompatible tangent discontinuities (vertex and face adjacencies, if
 * present, are not updated). If `false`, average incident wedge tangents per
 * vertex without modifying topology.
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
 * uint wedgeIdx)` returning a 2D texture coordinate (supporting `.u()/.v()` or
 * `.x()/.y()`).
 * @tparam LogType: The type of the logger. Must satisfy LoggerConcept.
 *
 * @param[in,out] mesh: The mesh on which to compute vertex tangents.
 * @param[in] uvGetter: Callable returning the UV coordinate for `(faceIdx,
 * wedgeIdx)`.
 * @param[in] splitVertices: If `true` (default), split vertices at
 * incompatible tangent discontinuities (vertex and face adjacencies, if
 * present, are not updated). If `false`, average incident wedge tangents per
 * vertex without modifying topology.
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
