// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef COMP_BIT_FLAGS_H
#define COMP_BIT_FLAGS_H

#include <vclib/meshes.h>

void bitFlagsComponentStaticAsserts()
{
    using namespace vcl;

    using TriMeshVertex = VertexType<TriMesh>;
    using TriMeshFace   = FaceType<TriMesh>;
    using PolyMeshFace  = FaceType<PolyMesh>;

    // test only the bit flag component
    static_assert(
        comp::HasBitFlags<vert::BitFlags>,
        "vert::BitFlags does not satisfy the HasBitFlags concept");
    static_assert(
        comp::HasBitFlags<const vert::BitFlags>,
        "const vert::BitFlags does not satisfy the HasBitFlags concept");
    static_assert(
        comp::HasBitFlags<vert::BitFlags&>,
        "vert::BitFlags& does not satisfy the HasBitFlags concept");
    static_assert(
        comp::HasBitFlags<const vert::BitFlags&>,
        "const vert::BitFlags& does not satisfy the HasBitFlags concept");
    static_assert(
        comp::HasBitFlags<vert::BitFlags&&>,
        "vert::BitFlags&& does not satisfy the HasBitFlags concept");

    static_assert(
        comp::HasBitFlags<TriMeshVertex>,
        "TriMesh Vertex does not satisfy the HasBitFlags concept");
    static_assert(
        comp::HasBitFlags<const TriMeshVertex>,
        "const TriMesh Vertex does not satisfy the HasBitFlags concept");
    static_assert(
        comp::HasBitFlags<TriMeshVertex&>,
        "TriMesh Vertex& does not satisfy the HasBitFlags concept");
    static_assert(
        comp::HasBitFlags<const TriMeshVertex&>,
        "const TriMesh Vertex& does not satisfy the HasBitFlags concept");
    static_assert(
        comp::HasBitFlags<TriMeshVertex&&>,
        "TriMesh Vertex&& does not satisfy the HasBitFlags concept");

    static_assert(
        comp::HasTriangleBitFlags<TriMeshFace>,
        "TriMesh Face does not satisfy the HasTriangleBitFlags concept");
    static_assert(
        comp::HasTriangleBitFlags<const TriMeshFace>,
        "const TriMesh Face does not satisfy the HasTriangleBitFlags concept");
    static_assert(
        comp::HasTriangleBitFlags<TriMeshFace&>,
        "TriMesh Face& does not satisfy the HasTriangleBitFlags concept");
    static_assert(
        comp::HasTriangleBitFlags<const TriMeshFace&>,
        "const TriMesh Face& does not satisfy the HasTriangleBitFlags concept");
    static_assert(
        comp::HasTriangleBitFlags<TriMeshFace&&>,
        "TriMesh Face&& does not satisfy the HasTriangleBitFlags concept");

    static_assert(
        comp::HasPolygonBitFlags<PolyMeshFace>,
        "PolyMesh Face does not satisfy the HasPolygonBitFlags concept");
    static_assert(
        comp::HasPolygonBitFlags<const PolyMeshFace>,
        "const PolyMesh Face does not satisfy the HasPolygonBitFlags concept");
    static_assert(
        comp::HasPolygonBitFlags<PolyMeshFace&>,
        "PolyMesh Face& does not satisfy the HasPolygonBitFlags concept");
    static_assert(
        comp::HasPolygonBitFlags<const PolyMeshFace&>,
        "const PolyMesh Face& does not satisfy the HasPolygonBitFlags concept");
    static_assert(
        comp::HasPolygonBitFlags<PolyMeshFace&&>,
        "PolyMesh Face&& does not satisfy the HasPolygonBitFlags concept");

    static_assert(
        comp::HasFaceBitFlags<TriMeshFace>,
        "TriMesh Face does not satisfy the HasFaceBitFlags concept");
    static_assert(
        comp::HasFaceBitFlags<const TriMeshFace>,
        "const TriMesh Face does not satisfy the HasFaceBitFlags concept");
    static_assert(
        comp::HasFaceBitFlags<TriMeshFace&>,
        "TriMesh Face& does not satisfy the HasFaceBitFlags concept");
    static_assert(
        comp::HasFaceBitFlags<const TriMeshFace&>,
        "const TriMesh Face& does not satisfy the HasFaceBitFlags concept");
    static_assert(
        comp::HasFaceBitFlags<TriMeshFace&&>,
        "TriMesh Face&& does not satisfy the HasFaceBitFlags concept");

    static_assert(
        comp::HasFaceBitFlags<PolyMeshFace>,
        "PolyMesh Face does not satisfy the HasFaceBitFlags concept");
    static_assert(
        comp::HasFaceBitFlags<const PolyMeshFace>,
        "const PolyMesh Face does not satisfy the HasFaceBitFlags concept");
    static_assert(
        comp::HasFaceBitFlags<PolyMeshFace&>,
        "PolyMesh Face& does not satisfy the HasFaceBitFlags concept");
    static_assert(
        comp::HasFaceBitFlags<const PolyMeshFace&>,
        "const PolyMesh Face& does not satisfy the HasFaceBitFlags concept");
    static_assert(
        comp::HasFaceBitFlags<PolyMeshFace&&>,
        "PolyMesh Face&& does not satisfy the HasFaceBitFlags concept");

    // layout guarantees for static vs dynamic PolygonBitFlags
    using DynPolyBFData  = face::PolygonBitFlags::DataType;
    using QuadPolyBFData = comp::PolygonBitFlags<4>::DataType;

    static_assert(
        sizeof(QuadPolyBFData) == 2 * sizeof(uint),
        "Fixed-size PolygonBitFlags<4>::DataType must have zero SBO overhead");
    static_assert(
        sizeof(decltype(DynPolyBFData::edgeFlags)) ==
            sizeof(SmallVector<BitSet<uchar>, 4>),
        "PolygonBitFlags::edgeFlags must use SmallVector<BitSet<uchar>, 4>");
    static_assert(
        std::is_nothrow_move_constructible_v<DynPolyBFData> &&
            std::is_nothrow_move_assignable_v<DynPolyBFData>,
        "PolygonBitFlags::DataType must be nothrow movable");
}

#endif // COMP_BIT_FLAGS_H
