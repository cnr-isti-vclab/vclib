// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef COMP_VERTEX_RENFERENCES_H
#define COMP_VERTEX_RENFERENCES_H

#include <vclib/meshes.h>

void vertexReferencesComponentStaticAsserts()
{
    using namespace vcl;

    using TriMeshFace = FaceType<TriMesh>;

    using EdgeMeshEdge = EdgeType<EdgeMesh>;

    using VRComponent = face::TriangleVertexReferences<>;

    // test only the vertex indices/pointers component
    static_assert(
        comp::HasVertexReferences<VRComponent>,
        "face::VertexReferences does not satisfy the HasVertexReferences "
        "concept");
    static_assert(
        comp::HasVertexReferences<const VRComponent>,
        "const face::VertexReferences does not satisfy the HasVertexReferences "
        "concept");
    static_assert(
        comp::HasVertexReferences<VRComponent&>,
        "face::VertexReferences& does not satisfy the HasVertexReferences "
        "concept");
    static_assert(
        comp::HasVertexReferences<const VRComponent&>,
        "const face::VertexReferences& does not satisfy the "
        "HasVertexReferences concept");
    static_assert(
        comp::HasVertexReferences<VRComponent&&>,
        "face::VertexReferences&& does not satisfy the HasVertexReferences "
        "concept");

    static_assert(
        comp::HasVertexReferences<TriMeshFace>,
        "TriMesh Face does not satisfy the HasVertexReferences concept");
    static_assert(
        comp::HasVertexReferences<const TriMeshFace>,
        "const TriMesh Face does not satisfy the HasVertexReferences "
        "concept");
    static_assert(
        comp::HasVertexReferences<TriMeshFace&>,
        "TriMesh Face& does not satisfy the HasVertexReferences "
        "concept");
    static_assert(
        comp::HasVertexReferences<const TriMeshFace&>,
        "const TriMesh Face& does not satisfy the HasVertexReferences "
        "concept");
    static_assert(
        comp::HasVertexReferences<TriMeshFace&&>,
        "TriMesh Face&& does not satisfy the HasVertexReferences "
        "concept");

    static_assert(
        comp::HasVertexReferences<EdgeMeshEdge>,
        "EdgeMesh Edge does not satisfy the HasVertexReferences concept");
    static_assert(
        comp::HasVertexReferences<const EdgeMeshEdge>,
        "const EdgeMesh Edge does not satisfy the HasVertexReferences "
        "concept");
    static_assert(
        comp::HasVertexReferences<EdgeMeshEdge&>,
        "EdgeMesh Edge& does not satisfy the HasVertexReferences "
        "concept");
    static_assert(
        comp::HasVertexReferences<const EdgeMeshEdge&>,
        "const EdgeMesh Edge& does not satisfy the HasVertexReferences "
        "concept");
    static_assert(
        comp::HasVertexReferences<EdgeMeshEdge&&>,
        "EdgeMesh Edge&& does not satisfy the HasVertexReferences "
        "concept");

    // memory layout guarantees for static VertexReferences storage
    using TriVRData    = face::TriangleVertexReferences<uint>::DataType;
    using TriVR64Data  = face::TriangleVertexReferences<uint64_t>::DataType;
    using QuadVRData   = face::VertexReferences<4, uint>::DataType;
    using QuadVR64Data = face::VertexReferences<4, uint64_t>::DataType;
    using EdgeVRData   = edge::VertexReferences<uint>::DataType;
    using EdgeVR64Data = edge::VertexReferences<uint64_t>::DataType;

    static_assert(
        std::is_standard_layout_v<TriVRData> &&
            std::is_trivially_copyable_v<TriVRData> &&
            sizeof(TriVRData) == 3 * sizeof(uint),
        "TriangleVertexReferences<uint>::DataType must be tightly packed");
    static_assert(
        std::is_standard_layout_v<TriVR64Data> &&
            std::is_trivially_copyable_v<TriVR64Data> &&
            sizeof(TriVR64Data) == 3 * sizeof(uint64_t),
        "TriangleVertexReferences<uint64_t>::DataType must be tightly packed");
    static_assert(
        std::is_standard_layout_v<QuadVRData> &&
            std::is_trivially_copyable_v<QuadVRData> &&
            sizeof(QuadVRData) == 4 * sizeof(uint),
        "QuadVertexReferences<uint>::DataType must be tightly packed");
    static_assert(
        std::is_standard_layout_v<QuadVR64Data> &&
            std::is_trivially_copyable_v<QuadVR64Data> &&
            sizeof(QuadVR64Data) == 4 * sizeof(uint64_t),
        "QuadVertexReferences<uint64_t>::DataType must be tightly packed");
    static_assert(
        std::is_standard_layout_v<EdgeVRData> &&
            std::is_trivially_copyable_v<EdgeVRData> &&
            sizeof(EdgeVRData) == 2 * sizeof(uint),
        "edge::VertexReferences<uint>::DataType must be tightly packed");
    static_assert(
        std::is_standard_layout_v<EdgeVR64Data> &&
            std::is_trivially_copyable_v<EdgeVR64Data> &&
            sizeof(EdgeVR64Data) == 2 * sizeof(uint64_t),
        "edge::VertexReferences<uint64_t>::DataType must be tightly packed");

    // memory layout & SBO guarantees for dynamic PolygonVertexReferences
    using PolyVRData   = face::PolygonVertexReferences<uint>::DataType;
    using PolyVR64Data = face::PolygonVertexReferences<uint64_t>::DataType;

    static_assert(
        sizeof(PolyVRData) == sizeof(SmallVector<uint, 4>),
        "PolygonVertexReferences<uint>::DataType must use SmallVector<uint, "
        "4>");
    static_assert(
        sizeof(PolyVR64Data) == sizeof(SmallVector<uint64_t, 4>),
        "PolygonVertexReferences<uint64_t>::DataType must use "
        "SmallVector<uint64_t, 4>");
    static_assert(
        std::is_nothrow_move_constructible_v<PolyVRData> &&
            std::is_nothrow_move_assignable_v<PolyVRData> &&
            std::is_nothrow_swappable_v<PolyVRData>,
        "PolygonVertexReferences::DataType must be nothrow movable/swappable");
}

#endif // COMP_VERTEX_RENFERENCES_H
