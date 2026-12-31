// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include "helpers.h"

#include <vclib/algorithms/mesh/import_export/export_matrix.h>
#include <vclib/algorithms/mesh/update/topology.h>

#include <catch2/catch_test_macros.hpp>

#include <cstdint>
#include <vector>

TEST_CASE(
    "Export Material Index and Adjacency Sentinels",
    "[export][sentinels]")
{
    using TriMesh = vcl::TriMesh;
    TriMesh mesh;
    mesh.addVertices(3);
    mesh.addFace(0, 1, 2);

    SECTION("Material Index Sentinel Export")
    {
        mesh.enableVertexMaterialIndex();
        mesh.enableFaceMaterialIndex();

        mesh.vertex(0).materialIndex() = 0;
        mesh.vertex(1).materialIndex() = 42;
        mesh.vertex(2).materialIndex() = vcl::USHORT_NULL;

        mesh.face(0).materialIndex() = vcl::USHORT_NULL;

        auto vMatInt = vcl::vertexMaterialIndicesVector<Eigen::VectorXi>(mesh);
        REQUIRE(vMatInt.size() == 3);
        REQUIRE(vMatInt(0) == 0);
        REQUIRE(vMatInt(1) == 42);
        REQUIRE(vMatInt(2) == -1);

        auto vMatDouble =
            vcl::vertexMaterialIndicesVector<Eigen::VectorXd>(mesh);
        REQUIRE(vMatDouble.size() == 3);
        REQUIRE(vMatDouble(0) == 0.0);
        REQUIRE(vMatDouble(1) == 42.0);
        REQUIRE(vMatDouble(2) == -1.0);

        auto fMatInt = vcl::faceMaterialIndicesVector<Eigen::VectorXi>(mesh);
        REQUIRE(fMatInt.size() == 1);
        REQUIRE(fMatInt(0) == -1);

        auto fMatDouble = vcl::faceMaterialIndicesVector<Eigen::VectorXd>(mesh);
        REQUIRE(fMatDouble.size() == 1);
        REQUIRE(fMatDouble(0) == -1.0);
    }

    SECTION("64-bit Adjacency Sentinel Export")
    {
        mesh.enableFaceAdjacentFaces();
        vcl::updateFaceAdjacentFaces(mesh);

        // Since it's a single triangle, all adjacent faces are NULL_INDEX
        auto fAdj64 =
            vcl::faceAdjacentFacesMatrix<EigenRowMatrix<int64_t>>(mesh);
        REQUIRE(fAdj64.rows() == 1);
        REQUIRE(fAdj64.cols() == 3);
        REQUIRE(fAdj64(0, 0) == -1);
        REQUIRE(fAdj64(0, 1) == -1);
        REQUIRE(fAdj64(0, 2) == -1);

        auto fAdjInt = vcl::faceAdjacentFacesMatrix<EigenRowMatrix<int>>(mesh);
        REQUIRE(fAdjInt(0, 0) == -1);
        REQUIRE(fAdjInt(0, 1) == -1);
        REQUIRE(fAdjInt(0, 2) == -1);
    }
}

TEST_CASE("TriPolyIndexBiMap - isMappingTrivial and exportBuffer cleanup")
{
    SECTION("isMappingTrivial")
    {
        vcl::TriPolyIndexBiMap map;
        REQUIRE(map.isMappingTrivial());

        // Identity 1:1 mapping: 0->0, 1->1, 2->2
        map.insert(0, 0);
        map.insert(1, 1);
        map.insert(2, 2);
        REQUIRE(map.isMappingTrivial());

        // Permuted mapping: polygon 0 -> triangle 1, polygon 1 -> triangle 0
        vcl::TriPolyIndexBiMap permutedMap;
        permutedMap.insert(1, 0);
        permutedMap.insert(0, 1);
        REQUIRE_FALSE(permutedMap.isMappingTrivial());

        // Non-trivial 1:N mapping (quad triangulated into 2 triangles)
        vcl::TriPolyIndexBiMap multiMap;
        multiMap.insert(0, 0);
        multiMap.insert(1, 0);
        REQUIRE_FALSE(multiMap.isMappingTrivial());

        // Non-trivial mapping with gap (deleted face in middle)
        vcl::TriPolyIndexBiMap gapMap;
        gapMap.insert(0, 0);
        gapMap.insert(1, 2); // polygon 1 was deleted
        REQUIRE_FALSE(gapMap.isMappingTrivial());

        // Out-of-order identity inserts fall back to scan and still return true
        vcl::TriPolyIndexBiMap outOfOrderMap;
        outOfOrderMap.insert(1, 1);
        outOfOrderMap.insert(0, 0);
        REQUIRE(outOfOrderMap.isMappingTrivial());

        // Duplicate insert breaks triviality
        vcl::TriPolyIndexBiMap dupMap;
        dupMap.insert(0, 0);
        dupMap.insert(0, 0);
        REQUIRE_FALSE(dupMap.isMappingTrivial());
    }

    SECTION("setTrivial and transitions")
    {
        vcl::TriPolyIndexBiMap map;
        map.setTrivial(0);
        REQUIRE(map.triangleCount() == 0);
        REQUIRE(map.polygonCount() == 0);
        REQUIRE(map.isMappingTrivial());

        map.setTrivial(5);
        REQUIRE(map.triangleCount() == 5);
        REQUIRE(map.polygonCount() == 5);
        REQUIRE(map.isMappingTrivial());
        for (std::size_t i = 0; i < 5; ++i) {
            REQUIRE(map.polygon(i) == i);
            REQUIRE(map.triangleBegin(i) == i);
            REQUIRE(map.triangleCount(i) == 1);
        }

        // Sequential identity insert keeps triviality
        map.insert(5, 5);
        REQUIRE(map.triangleCount() == 6);
        REQUIRE(map.polygonCount() == 6);
        REQUIRE(map.isMappingTrivial());

        // Non-identity insert invalidates triviality
        map.insert(6, 5);
        REQUIRE_FALSE(map.isMappingTrivial());

        // setTrivial resets a previously non-trivial map cleanly
        map.setTrivial(3);
        REQUIRE(map.triangleCount() == 3);
        REQUIRE(map.polygonCount() == 3);
        REQUIRE(map.isMappingTrivial());

        // clear resets to empty trivial map
        map.insert(3, 0);
        REQUIRE_FALSE(map.isMappingTrivial());
        map.clear();
        REQUIRE(map.triangleCount() == 0);
        REQUIRE(map.polygonCount() == 0);
        REQUIRE(map.isMappingTrivial());
    }

    SECTION(
        "triangulatedFaceVertexIndicesToBuffer leaves detail::indexMap empty")
    {
        vcl::TriMesh tm;
        tm.addVertices(3);
        tm.vertex(0).position() = vcl::Point3d(0, 0, 0);
        tm.vertex(1).position() = vcl::Point3d(1, 0, 0);
        tm.vertex(2).position() = vcl::Point3d(0, 1, 0);
        tm.addFace(0, 1, 2);

        std::vector<vcl::uint> buffer(3);
        // Call using default indexMap argument (&detail::indexMap)
        vcl::triangulatedFaceVertexIndicesToBuffer(tm, buffer.data());

        // detail::indexMap should remain empty after the call
        REQUIRE(vcl::detail::indexMap.triangleCount() == 0);
        REQUIRE(vcl::detail::indexMap.polygonCount() == 0);

        vcl::PolyMesh pm;
        pm.addVertices(4);
        pm.vertex(0).position() = vcl::Point3d(0, 0, 0);
        pm.vertex(1).position() = vcl::Point3d(1, 0, 0);
        pm.vertex(2).position() = vcl::Point3d(1, 1, 0);
        pm.vertex(3).position() = vcl::Point3d(0, 1, 0);
        pm.addFace(0, 1, 2, 3);

        std::vector<vcl::uint> polyBuf(6);
        vcl::triangulatedFaceVertexIndicesToBuffer(pm, polyBuf.data());
        REQUIRE(vcl::detail::indexMap.triangleCount() == 0);
        REQUIRE(vcl::detail::indexMap.polygonCount() == 0);
    }
}
