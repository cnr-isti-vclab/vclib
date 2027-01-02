// VCLib - Visual Computing Library
// Copyright (C) 2021-2027 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef COMP_ADJACENT_FACES_H
#define COMP_ADJACENT_FACES_H

#include <vclib/meshes.h>

void adjacentFacesComponentStaticAsserts()
{
    using namespace vcl;

    using TriMeshVertex = VertexType<TriMesh>;
    using TriMeshFace   = FaceType<TriMesh>;
    using PolyMeshFace  = FaceType<PolyMesh>;

    using ATPComponent = face::TriangleAdjacentFaces<>;
    using APIComponent = face::PolygonAdjacentFaces<>;

    // test only the adjacent faces indices/pointers component
    static_assert(
        comp::HasAdjacentFaces<ATPComponent>,
        "face::TriangleAdjacentFaces does not satisfy the HasAdjacentFaces "
        "concept");
    static_assert(
        comp::HasAdjacentFaces<const ATPComponent>,
        "const face::TriangleAdjacentFaces does not satisfy the "
        "HasAdjacentFaces concept");
    static_assert(
        comp::HasAdjacentFaces<ATPComponent&>,
        "face::TriangleAdjacentFaces& does not satisfy the HasAdjacentFaces "
        "concept");
    static_assert(
        comp::HasAdjacentFaces<const ATPComponent&>,
        "const face::TriangleAdjacentFaces& does not satisfy the "
        "HasAdjacentFaces concept");
    static_assert(
        comp::HasAdjacentFaces<ATPComponent&&>,
        "face::TriangleAdjacentFaces&& does not satisfy the HasAdjacentFaces "
        "concept");

    static_assert(
        comp::HasAdjacentFaces<APIComponent>,
        "face::PolygonAdjacentFaces does not satisfy the HasAdjacentFaces "
        "concept");
    static_assert(
        comp::HasAdjacentFaces<const APIComponent>,
        "const face::PolygonAdjacentFaces does not satisfy the "
        "HasAdjacentFaces "
        "concept");
    static_assert(
        comp::HasAdjacentFaces<APIComponent&>,
        "face::PolygonAdjacentFaces& does not satisfy the HasAdjacentFaces "
        "concept");
    static_assert(
        comp::HasAdjacentFaces<const APIComponent&>,
        "const face::PolygonAdjacentFaces& does not satisfy the "
        "HasAdjacentFaces "
        "concept");
    static_assert(
        comp::HasAdjacentFaces<APIComponent&&>,
        "face::PolygonAdjacentFaces&& does not satisfy the HasAdjacentFaces "
        "concept");

    static_assert(
        comp::HasAdjacentFaces<TriMeshVertex>,
        "TriMesh Vertex does not satisfy the HasAdjacentFaces concept");
    static_assert(
        comp::HasAdjacentFaces<const TriMeshVertex>,
        "const TriMesh Vertex does not satisfy the HasAdjacentFaces concept");
    static_assert(
        comp::HasAdjacentFaces<TriMeshVertex&>,
        "TriMesh Vertex& does not satisfy the HasAdjacentFaces concept");
    static_assert(
        comp::HasAdjacentFaces<const TriMeshVertex&>,
        "const TriMesh Vertex& does not satisfy the HasAdjacentFaces concept");
    static_assert(
        comp::HasAdjacentFaces<TriMeshVertex&&>,
        "TriMesh Vertex&& does not satisfy the HasAdjacentFaces concept");

    static_assert(
        comp::HasAdjacentFaces<TriMeshFace>,
        "TriMesh Face does not satisfy the HasAdjacentFaces concept");
    static_assert(
        comp::HasAdjacentFaces<const TriMeshFace>,
        "const TriMesh Face does not satisfy the HasAdjacentFaces concept");
    static_assert(
        comp::HasAdjacentFaces<TriMeshFace&>,
        "TriMesh Face& does not satisfy the HasAdjacentFaces concept");
    static_assert(
        comp::HasAdjacentFaces<const TriMeshFace&>,
        "const TriMesh Face& does not satisfy the HasAdjacentFaces concept");
    static_assert(
        comp::HasAdjacentFaces<TriMeshFace&&>,
        "TriMesh Face&& does not satisfy the HasAdjacentFaces concept");

    static_assert(
        comp::HasAdjacentFaces<PolyMeshFace>,
        "PolyMesh Face does not satisfy the HasAdjacentFaces concept");
    static_assert(
        comp::HasAdjacentFaces<const PolyMeshFace>,
        "const PolyMesh Face does not satisfy the HasAdjacentFaces concept");
    static_assert(
        comp::HasAdjacentFaces<PolyMeshFace&>,
        "PolyMesh Face& does not satisfy the HasAdjacentFaces concept");
    static_assert(
        comp::HasAdjacentFaces<const PolyMeshFace&>,
        "const PolyMesh Face& does not satisfy the HasAdjacentFaces concept");
    static_assert(
        comp::HasAdjacentFaces<PolyMeshFace&&>,
        "PolyMesh Face&& does not satisfy the HasAdjacentFaces concept");

    static_assert(
        comp::HasOptionalAdjacentFaces<TriMeshVertex>,
        "TriMesh Vertex does not satisfy the HasOptionalAdjacentFaces concept");
    static_assert(
        comp::HasOptionalAdjacentFaces<const TriMeshVertex>,
        "const TriMesh Vertex does not satisfy the HasOptionalAdjacentFaces "
        "concept");
    static_assert(
        comp::HasOptionalAdjacentFaces<TriMeshVertex&>,
        "TriMesh Vertex& does not satisfy the HasOptionalAdjacentFaces "
        "concept");
    static_assert(
        comp::HasOptionalAdjacentFaces<const TriMeshVertex&>,
        "const TriMesh Vertex& does not satisfy the HasOptionalAdjacentFaces "
        "concept");
    static_assert(
        comp::HasOptionalAdjacentFaces<TriMeshVertex&&>,
        "TriMesh Vertex&& does not satisfy the HasOptionalAdjacentFaces "
        "concept");

    static_assert(
        comp::HasOptionalAdjacentFaces<TriMeshFace>,
        "TriMesh Face does not satisfy the HasOptionalAdjacentFaces concept");
    static_assert(
        comp::HasOptionalAdjacentFaces<const TriMeshFace>,
        "const TriMesh Face does not satisfy the HasOptionalAdjacentFaces "
        "concept");
    static_assert(
        comp::HasOptionalAdjacentFaces<TriMeshFace&>,
        "TriMesh Face& does not satisfy the HasOptionalAdjacentFaces concept");
    static_assert(
        comp::HasOptionalAdjacentFaces<const TriMeshFace&>,
        "const TriMesh Face& does not satisfy the HasOptionalAdjacentFaces "
        "concept");
    static_assert(
        comp::HasOptionalAdjacentFaces<TriMeshFace&&>,
        "TriMesh Face&& does not satisfy the HasOptionalAdjacentFaces concept");

    static_assert(
        comp::HasOptionalAdjacentFaces<PolyMeshFace>,
        "PolyMesh Face does not satisfy the HasOptionalAdjacentFaces concept");
    static_assert(
        comp::HasOptionalAdjacentFaces<const PolyMeshFace>,
        "const PolyMesh Face does not satisfy the HasOptionalAdjacentFaces "
        "concept");
    static_assert(
        comp::HasOptionalAdjacentFaces<PolyMeshFace&>,
        "PolyMesh Face& does not satisfy the HasOptionalAdjacentFaces concept");
    static_assert(
        comp::HasOptionalAdjacentFaces<const PolyMeshFace&>,
        "const PolyMesh Face& does not satisfy the HasOptionalAdjacentFaces "
        "concept");
    static_assert(
        comp::HasOptionalAdjacentFaces<PolyMeshFace&&>,
        "PolyMesh Face&& does not satisfy the HasOptionalAdjacentFaces "
        "concept");

    // memory layout & SBO guarantees for static vs dynamic AdjacentFaces
    using TriAFData    = face::TriangleAdjacentFaces<uint>::DataType;
    using PolyAFData   = face::PolygonAdjacentFaces<uint>::DataType;
    using VertAFData   = vert::AdjacentFaces<uint>::DataType;
    using VertAF64Data = vert::AdjacentFaces<uint64_t>::DataType;

    static_assert(
        std::is_trivially_copyable_v<TriAFData> &&
            sizeof(TriAFData) == 3 * sizeof(uint),
        "TriangleAdjacentFaces<uint>::DataType must remain tightly packed");
    static_assert(
        sizeof(PolyAFData) == sizeof(SmallVector<uint, 4>),
        "PolygonAdjacentFaces<uint>::DataType must use SmallVector<uint, 4>");
    static_assert(
        sizeof(VertAFData) == sizeof(SmallVector<uint, 8>),
        "vert::AdjacentFaces<uint>::DataType must use SmallVector<uint, 8>");
    static_assert(
        sizeof(VertAF64Data) == sizeof(SmallVector<uint64_t, 8>),
        "vert::AdjacentFaces<uint64_t>::DataType must use "
        "SmallVector<uint64_t, 8>");
    static_assert(
        std::is_nothrow_move_constructible_v<VertAFData> &&
            std::is_nothrow_move_assignable_v<VertAFData> &&
            std::is_nothrow_swappable_v<VertAFData>,
        "vert::AdjacentFaces::DataType must be nothrow movable/swappable");
}

#endif // COMP_ADJACENT_FACES_H
