// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef COMP_ADJACENT_VERTICES_H
#define COMP_ADJACENT_VERTICES_H

#include <vclib/meshes.h>

void adjacentVerticesComponentStaticAsserts()
{
    using namespace vcl;

    using TriMeshVertex = VertexType<TriMesh>;

    using AVPComponent = vert::AdjacentVertices<>;

    // test only the adjacent vertices indices/pointers component
    static_assert(
        comp::HasAdjacentVertices<AVPComponent>,
        "vert::AdjacentVertices does not satisfy the HasAdjacentVertices "
        "concept");
    static_assert(
        comp::HasAdjacentVertices<const AVPComponent>,
        "const vert::AdjacentVertices does not satisfy the HasAdjacentVertices "
        "concept");
    static_assert(
        comp::HasAdjacentVertices<AVPComponent&>,
        "vert::AdjacentVertices& does not satisfy the HasAdjacentVertices "
        "concept");
    static_assert(
        comp::HasAdjacentVertices<const AVPComponent&>,
        "const vert::AdjacentVertices& does not satisfy the "
        "HasAdjacentVertices concept");
    static_assert(
        comp::HasAdjacentVertices<AVPComponent&&>,
        "vert::AdjacentVertices&& does not satisfy the HasAdjacentVertices "
        "concept");

    static_assert(
        comp::HasAdjacentVertices<TriMeshVertex>,
        "TriMesh Vertex does not satisfy the HasAdjacentVertices concept");
    static_assert(
        comp::HasAdjacentVertices<const TriMeshVertex>,
        "const TriMesh Vertex does not satisfy the HasAdjacentVertices "
        "concept");
    static_assert(
        comp::HasAdjacentVertices<TriMeshVertex&>,
        "TriMesh Vertex& does not satisfy the HasAdjacentVertices concept");
    static_assert(
        comp::HasAdjacentVertices<const TriMeshVertex&>,
        "const TriMesh Vertex& does not satisfy the HasAdjacentVertices "
        "concept");
    static_assert(
        comp::HasAdjacentVertices<TriMeshVertex&&>,
        "TriMesh Vertex&& does not satisfy the HasAdjacentVertices concept");

    static_assert(
        comp::HasOptionalAdjacentVertices<TriMeshVertex>,
        "TriMesh Vertex does not satisfy the HasOptionalAdjacentVertices "
        "concept");
    static_assert(
        comp::HasOptionalAdjacentVertices<const TriMeshVertex>,
        "const TriMesh Vertex does not satisfy the HasOptionalAdjacentVertices "
        "concept");
    static_assert(
        comp::HasOptionalAdjacentVertices<TriMeshVertex&>,
        "TriMesh Vertex& does not satisfy the HasOptionalAdjacentVertices "
        "concept");
    static_assert(
        comp::HasOptionalAdjacentVertices<const TriMeshVertex&>,
        "const TriMesh Vertex& does not satisfy the "
        "HasOptionalAdjacentVertices concept");
    static_assert(
        comp::HasOptionalAdjacentVertices<TriMeshVertex&&>,
        "TriMesh Vertex&& does not satisfy the HasOptionalAdjacentVertices "
        "concept");

    // SBO layout guarantees for vertex AdjacentVertices
    using VertAVData   = vert::AdjacentVertices<uint>::DataType;
    using VertAV64Data = vert::AdjacentVertices<uint64_t>::DataType;

    static_assert(
        sizeof(VertAVData) == sizeof(SmallVector<uint, 8>),
        "vert::AdjacentVertices<uint>::DataType must use SmallVector<uint, 8>");
    static_assert(
        sizeof(VertAV64Data) == sizeof(SmallVector<uint64_t, 8>),
        "vert::AdjacentVertices<uint64_t>::DataType must use "
        "SmallVector<uint64_t, 8>");
    static_assert(
        std::is_nothrow_move_constructible_v<VertAVData> &&
            std::is_nothrow_move_assignable_v<VertAVData> &&
            std::is_nothrow_swappable_v<VertAVData>,
        "vert::AdjacentVertices::DataType must be nothrow movable/swappable");
}

#endif // COMP_ADJACENT_VERTICES_H
