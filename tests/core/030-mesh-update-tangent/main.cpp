// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include <vclib/algorithms.h>
#include <vclib/meshes.h>

#include <catch2/catch_approx.hpp>
#include <catch2/catch_template_test_macros.hpp>
#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <limits>
#include <vector>

namespace {

template<typename MeshType>
MeshType makePlanarQuadTriMesh()
{
    using PointType   = vcl::VertexType<MeshType>::PositionType;
    using NormalType  = vcl::VertexType<MeshType>::NormalType;
    using TexCoordT   = vcl::VertexType<MeshType>::TexCoordType;

    MeshType m;
    m.enableVertexTexCoord();
    m.enableVertexTangent();

    auto v0 = m.addVertex(PointType(0, 0, 0));
    auto v1 = m.addVertex(PointType(1, 0, 0));
    auto v2 = m.addVertex(PointType(1, 1, 0));
    auto v3 = m.addVertex(PointType(0, 1, 0));

    for (auto v : m.vertices()) {
        v.normal() = NormalType(0, 0, 1);
    }

    // Top-left UV convention: (0,0) top-left (v3), (1,1) bottom-right (v1)
    m.vertex(v0).texCoord() = TexCoordT(0, 1);
    m.vertex(v1).texCoord() = TexCoordT(1, 1);
    m.vertex(v2).texCoord() = TexCoordT(1, 0);
    m.vertex(v3).texCoord() = TexCoordT(0, 0);

    m.addFace(v0, v1, v2);
    m.addFace(v0, v2, v3);

    return m;
}

template<typename MeshType>
MeshType makeMirroredSeamTriMesh()
{
    using PointType  = vcl::VertexType<MeshType>::PositionType;
    using NormalType = vcl::VertexType<MeshType>::NormalType;
    using TexCoordT =
        vcl::TexCoordType<vcl::WedgeType<vcl::FaceType<MeshType>>>;

    MeshType m;
    m.enableFaceWedgeTexCoords();
    m.enableVertexTangent();

    // Two adjacent triangles in XY plane sharing diagonal edge (v0, v2):
    //   v3(0,1) --- v2(1,1)
    //     |       /   |
    //     | f1  /  f0 |
    //     |   /       |
    //   v0(0,0) --- v1(1,0)
    auto v0 = m.addVertex(PointType(0, 0, 0));
    auto v1 = m.addVertex(PointType(1, 0, 0));
    auto v2 = m.addVertex(PointType(1, 1, 0));
    auto v3 = m.addVertex(PointType(0, 1, 0));

    for (auto v : m.vertices()) {
        v.normal() = NormalType(0, 0, 1);
    }

    auto f0 = m.addFace(v0, v1, v2);
    auto f1 = m.addFace(v0, v2, v3);

    // Face 0: standard top-left right-handed UVs (u along +X, v along -Y)
    m.face(f0).wedge(0).texCoord() = TexCoordT(0, 1);
    m.face(f0).wedge(1).texCoord() = TexCoordT(1, 1);
    m.face(f0).wedge(2).texCoord() = TexCoordT(1, 0);

    // Face 1: mirrored top-left UVs (u along -X, v along -Y -> opposite handedness)
    m.face(f1).wedge(0).texCoord() = TexCoordT(1, 1);
    m.face(f1).wedge(1).texCoord() = TexCoordT(0, 0);
    m.face(f1).wedge(2).texCoord() = TexCoordT(1, 0);

    return m;
}

} // namespace

TEMPLATE_TEST_CASE(
    "TriMesh Update Vertex Tangents (MikkTSpace)",
    "",
    vcl::TriMesh,
    vcl::TriMeshf,
    vcl::TriMesh64,
    vcl::TriMesh64f)
{
    using MeshType    = TestType;
    using TangentType = vcl::VertexType<MeshType>::TangentType;

    SECTION("Planar quad with VertexTexCoord")
    {
        MeshType m = makePlanarQuadTriMesh<MeshType>();

        auto splitCount = vcl::updateVertexTangents(m);

        REQUIRE(splitCount == 0);
        REQUIRE(m.vertexCount() == 4);

        for (const auto v : m.vertices()) {
            const auto& t = v.tangent();
            const auto  b = v.bitangent();

            REQUIRE(t.x() == Catch::Approx(1.0).margin(1e-5));
            REQUIRE(t.y() == Catch::Approx(0.0).margin(1e-5));
            REQUIRE(t.z() == Catch::Approx(0.0).margin(1e-5));
            REQUIRE(v.tangentRightHanded() == true);

            // Bitangent = +1 * cross(N, T) = (0, 1, 0)
            REQUIRE(b.x() == Catch::Approx(0.0).margin(1e-5));
            REQUIRE(b.y() == Catch::Approx(1.0).margin(1e-5));
            REQUIRE(b.z() == Catch::Approx(0.0).margin(1e-5));
        }
    }

    SECTION("Mirrored UV seam with WedgeTexCoords and splitVertices = true")
    {
        MeshType m = makeMirroredSeamTriMesh<MeshType>();

        auto splitCount = vcl::updateVertexTangents(m, true);

        // Shared vertices v0 and v2 have opposite handedness between f0 and f1
        REQUIRE(splitCount == 2);
        REQUIRE(m.vertexCount() == 6);

        // Face 0 corners: T = (+1, 0, 0), right-handed
        for (vcl::uint c = 0; c < 3; ++c) {
            const auto v = m.face(0).vertex(c);
            REQUIRE(v.tangent().x() == Catch::Approx(1.0).margin(1e-5));
            REQUIRE(v.tangent().y() == Catch::Approx(0.0).margin(1e-5));
            REQUIRE(v.tangent().z() == Catch::Approx(0.0).margin(1e-5));
            REQUIRE(v.tangentRightHanded() == true);
        }

        // Face 1 corners: T = (-1, 0, 0), left-handed (bitangent still +Y)
        for (vcl::uint c = 0; c < 3; ++c) {
            const auto v = m.face(1).vertex(c);
            REQUIRE(v.tangent().x() == Catch::Approx(-1.0).margin(1e-5));
            REQUIRE(v.tangent().y() == Catch::Approx(0.0).margin(1e-5));
            REQUIRE(v.tangent().z() == Catch::Approx(0.0).margin(1e-5));
            REQUIRE(v.tangentRightHanded() == false);
        }
    }

    SECTION("Mirrored UV seam with splitVertices = false preserves topology")
    {
        MeshType m = makeMirroredSeamTriMesh<MeshType>();

        bool split      = false;
        auto splitCount = vcl::updateVertexTangents(m, split);

        REQUIRE(splitCount == 0);
        REQUIRE(m.vertexCount() == 4);
    }

    SECTION("Custom UVGetter without TexCoord component enabled")
    {
        using PointType  = vcl::VertexType<MeshType>::PositionType;
        using NormalType = vcl::VertexType<MeshType>::NormalType;

        MeshType m;
        m.enableVertexTangent();
        // Deliberately do NOT enable VertexTexCoord or FaceWedgeTexCoords

        auto v0 = m.addVertex(PointType(0, 0, 0));
        auto v1 = m.addVertex(PointType(1, 0, 0));
        auto v2 = m.addVertex(PointType(0, 1, 0));
        for (auto v : m.vertices()) {
            v.normal() = NormalType(0, 0, 1);
        }
        m.addFace(v0, v1, v2);

        auto uvGetter = [&m](vcl::IndexType<MeshType> faceIdx,
                             vcl::uint                cornerIdx) {
            const auto& p = m.face(faceIdx).vertex(cornerIdx).position();
            return vcl::Point2f(
                static_cast<float>(p.x()), static_cast<float>(1.0 - p.y()));
        };

        auto splitCount = vcl::updateVertexTangents(m, uvGetter);

        REQUIRE(splitCount == 0);
        for (const auto v : m.vertices()) {
            REQUIRE(v.tangent().x() == Catch::Approx(1.0).margin(1e-5));
            REQUIRE(v.tangent().y() == Catch::Approx(0.0).margin(1e-5));
            REQUIRE(v.tangent().z() == Catch::Approx(0.0).margin(1e-5));
            REQUIRE(v.tangentRightHanded() == true);
        }
    }

    SECTION("Degenerate UVs produce zero tangents without NaN")
    {
        using TexCoordT = vcl::VertexType<MeshType>::TexCoordType;

        MeshType m = makePlanarQuadTriMesh<MeshType>();
        for (auto v : m.vertices()) {
            v.texCoord() = TexCoordT(0, 0);
        }

        auto splitCount = vcl::updateVertexTangents(m);

        REQUIRE(splitCount == 0);
        for (const auto v : m.vertices()) {
            const auto& t = v.tangent();
            REQUIRE(std::isfinite(t.x()));
            REQUIRE(std::isfinite(t.y()));
            REQUIRE(std::isfinite(t.z()));
            REQUIRE(t == TangentType(0, 0, 0));
            REQUIRE(v.tangentRightHanded() == true);
        }
    }

    SECTION("Partially-connected degenerate UV face does not leak dummy tangent")
    {
        using PointType  = vcl::VertexType<MeshType>::PositionType;
        using NormalType = vcl::VertexType<MeshType>::NormalType;
        using TexCoordT  = vcl::VertexType<MeshType>::TexCoordType;

        MeshType m;
        m.enableVertexTexCoord();
        m.enableVertexTangent();

        // Valid triangle (v0, v1, v2) and edge-adjacent degenerate-UV triangle
        // (v2, v1, v3) sharing opposite-oriented edge (v1, v2).
        auto v0 = m.addVertex(PointType(0, 0, 0));
        auto v1 = m.addVertex(PointType(1, 0, 0));
        auto v2 = m.addVertex(PointType(1, 1, 0));
        auto v3 = m.addVertex(PointType(2, 1, 0));

        for (auto v : m.vertices()) {
            v.normal() = NormalType(0, 0, 1);
        }

        m.vertex(v0).texCoord() = TexCoordT(0, 1);
        m.vertex(v1).texCoord() = TexCoordT(1, 1);
        m.vertex(v2).texCoord() = TexCoordT(1, 0);
        // Collapsed UV on v3 (equal to v2) -> face (v2, v1, v3) has 0 UV area
        m.vertex(v3).texCoord() = TexCoordT(1, 0);

        m.addFace(v0, v1, v2);
        m.addFace(v2, v1, v3);

        auto splitCount = vcl::updateVertexTangents(m);

        REQUIRE(splitCount == 0);
        for (auto vid : {v0, v1, v2}) {
            REQUIRE(m.vertex(vid).tangent().x() == Catch::Approx(1.0).margin(1e-5));
            REQUIRE(m.vertex(vid).tangent().y() == Catch::Approx(0.0).margin(1e-5));
            REQUIRE(m.vertex(vid).tangent().z() == Catch::Approx(0.0).margin(1e-5));
            REQUIRE(m.vertex(vid).tangentRightHanded() == true);
        }
        // Unshared vertex v3 must be zero (not dummy (1,0,0) / false)
        REQUIRE(m.vertex(v3).tangent() == TangentType(0, 0, 0));
        REQUIRE(m.vertex(v3).tangentRightHanded() == true);
    }

    SECTION("Geometrically collapsed triangle produces zero tangents")
    {
        using PointType  = vcl::VertexType<MeshType>::PositionType;
        using NormalType = vcl::VertexType<MeshType>::NormalType;
        using TexCoordT  = vcl::VertexType<MeshType>::TexCoordType;

        MeshType m;
        m.enableVertexTexCoord();
        m.enableVertexTangent();

        auto v0 = m.addVertex(PointType(0, 0, 0));
        auto v1 = m.addVertex(PointType(0, 0, 0)); // collapsed with v0
        auto v2 = m.addVertex(PointType(1, 1, 0));

        for (auto v : m.vertices()) {
            v.normal() = NormalType(0, 0, 1);
        }
        m.vertex(v0).texCoord() = TexCoordT(0, 0);
        m.vertex(v1).texCoord() = TexCoordT(1, 0);
        m.vertex(v2).texCoord() = TexCoordT(1, 1);
        m.addFace(v0, v1, v2);

        auto splitCount = vcl::updateVertexTangents(m);

        REQUIRE(splitCount == 0);
        for (const auto v : m.vertices()) {
            REQUIRE(v.tangent() == TangentType(0, 0, 0));
            REQUIRE(v.tangentRightHanded() == true);
        }
    }

    SECTION("Unnormalized normals are normalized and zero normals give zero tangent")
    {
        using NormalType = vcl::VertexType<MeshType>::NormalType;

        MeshType m = makePlanarQuadTriMesh<MeshType>();
        // Unnormalized non-zero normal on v0..v2, zero normal on v3
        m.vertex(0).normal() = NormalType(0, 0, 5);
        m.vertex(1).normal() = NormalType(0, 0, 5);
        m.vertex(2).normal() = NormalType(0, 0, 5);
        m.vertex(3).normal() = NormalType(0, 0, 0);

        auto splitCount = vcl::updateVertexTangents(m);

        REQUIRE(splitCount == 0);
        for (vcl::uint vid = 0; vid < 3; ++vid) {
            REQUIRE(m.vertex(vid).tangent().x() == Catch::Approx(1.0).margin(1e-5));
            REQUIRE(m.vertex(vid).tangent().y() == Catch::Approx(0.0).margin(1e-5));
            REQUIRE(m.vertex(vid).tangent().z() == Catch::Approx(0.0).margin(1e-5));
            REQUIRE(m.vertex(vid).tangentRightHanded() == true);
        }
        REQUIRE(m.vertex(3).tangent() == TangentType(0, 0, 0));
        REQUIRE(m.vertex(3).tangentRightHanded() == true);
    }

    SECTION("Missing prerequisites throw MissingComponentException")
    {
        MeshType m;
        REQUIRE_THROWS_AS(
            vcl::updateVertexTangents(m), vcl::MissingComponentException);

        m.enableVertexTangent();
        REQUIRE_THROWS_AS(
            vcl::updateVertexTangents(m), vcl::MissingComponentException);
    }
}

TEMPLATE_TEST_CASE(
    "PolyMesh Update Vertex Tangents (Quad and >4-gon)",
    "",
    vcl::PolyMesh,
    vcl::PolyMeshf)
{
    using MeshType   = TestType;
    using PointType  = vcl::VertexType<MeshType>::PositionType;
    using NormalType = vcl::VertexType<MeshType>::NormalType;
    using TexCoordT  = vcl::VertexType<MeshType>::TexCoordType;

    MeshType m;
    m.enableVertexTexCoord();
    m.enableVertexTangent();

    // Quad face: (0,0), (1,0), (1,1), (0,1)
    auto q0 = m.addVertex(PointType(0, 0, 0));
    auto q1 = m.addVertex(PointType(1, 0, 0));
    auto q2 = m.addVertex(PointType(1, 1, 0));
    auto q3 = m.addVertex(PointType(0, 1, 0));
    m.addFace(q0, q1, q2, q3);

    // Convex pentagon face (>4 vertices -> earCut path)
    auto p0 = m.addVertex(PointType(2.0, 0.0, 0.0));
    auto p1 = m.addVertex(PointType(3.0, 0.0, 0.0));
    auto p2 = m.addVertex(PointType(3.5, 0.6, 0.0));
    auto p3 = m.addVertex(PointType(2.5, 1.2, 0.0));
    auto p4 = m.addVertex(PointType(1.8, 0.6, 0.0));
    m.addFace(p0, p1, p2, p3, p4);

    for (auto v : m.vertices()) {
        v.normal() = NormalType(0, 0, 1);
        // Top-left UV convention: u grows along +X, v grows along -Y
        v.texCoord() = TexCoordT(v.position().x(), -v.position().y());
    }

    vcl::uint splitCount = vcl::updateVertexTangents(m);

    REQUIRE(splitCount == 0);
    for (const auto v : m.vertices()) {
        REQUIRE(v.tangent().x() == Catch::Approx(1.0).margin(1e-5));
        REQUIRE(v.tangent().y() == Catch::Approx(0.0).margin(1e-5));
        REQUIRE(v.tangent().z() == Catch::Approx(0.0).margin(1e-5));
        REQUIRE(v.tangentRightHanded() == true);
    }

    SECTION("Quad with NaN UV on 4th corner produces zero tangents without NaN")
    {
        using ScalarT     = typename TexCoordT::ScalarType;
        using TangentType = vcl::VertexType<MeshType>::TangentType;

        MeshType mq;
        mq.enableVertexTexCoord();
        mq.enableVertexTangent();

        auto v0 = mq.addVertex(PointType(0, 0, 0));
        auto v1 = mq.addVertex(PointType(1, 0, 0));
        auto v2 = mq.addVertex(PointType(1, 1, 0));
        auto v3 = mq.addVertex(PointType(0, 1, 0));
        mq.addFace(v0, v1, v2, v3);

        for (auto v : mq.vertices()) {
            v.normal() = NormalType(0, 0, 1);
        }
        mq.vertex(v0).texCoord() = TexCoordT(0, 0);
        mq.vertex(v1).texCoord() = TexCoordT(1, 0);
        mq.vertex(v2).texCoord() = TexCoordT(1, 1);
        mq.vertex(v3).texCoord() =
            TexCoordT(std::numeric_limits<ScalarT>::quiet_NaN(), 1);

        auto sc = vcl::updateVertexTangents(mq);

        REQUIRE(sc == 0);
        for (const auto v : mq.vertices()) {
            REQUIRE(std::isfinite(v.tangent().x()));
            REQUIRE(std::isfinite(v.tangent().y()));
            REQUIRE(std::isfinite(v.tangent().z()));
            REQUIRE(v.tangent() == TangentType(0, 0, 0));
            REQUIRE(v.tangentRightHanded() == true);
        }
    }
}
