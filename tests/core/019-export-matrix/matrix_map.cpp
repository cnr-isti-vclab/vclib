// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include "helpers.h"

#include <vclib/algorithms/mesh/import_export/matrix_map.h>
#include <vclib/io/mesh/load_mesh.h>

#include <catch2/catch_template_test_macros.hpp>
#include <catch2/catch_test_macros.hpp>

#include <stdexcept>

TEMPLATE_TEST_CASE(
    "Zero-copy Eigen::Map views on TriMesh",
    "",
    vcl::TriMesh,
    vcl::TriMeshf,
    vcl::TriMesh64,
    vcl::TriMesh64f)
{
    using MeshType   = TestType;
    using ScalarType = vcl::ScalarType<MeshType>;
    using IndexType  = vcl::IndexType<MeshType>;

    MeshType m =
        vcl::loadMesh<MeshType>(VCLIB_EXAMPLE_MESHES_PATH "/cube_tri.ply");

    REQUIRE(m.vertexCount() > 0);
    REQUIRE(m.faceCount() > 0);

    SECTION("Vertex positions zero-copy read and in-place mutation")
    {
        auto V = vcl::vertexPositionsMatrixMap(m);
        REQUIRE(V.rows() == static_cast<Eigen::Index>(m.vertexCount()));
        REQUIRE(V.cols() == 3);
        REQUIRE(V.data() == m.vertices().positions().data()->data());

        for (vcl::uint i = 0; i < m.vertexCount(); ++i) {
            REQUIRE(V(i, 0) == m.vertex(i).position().x());
            REQUIRE(V(i, 1) == m.vertex(i).position().y());
            REQUIRE(V(i, 2) == m.vertex(i).position().z());
        }

        // Const map shares the exact same buffer address
        const MeshType& cm = m;
        auto            cV = vcl::vertexPositionsMatrixMap(cm);
        REQUIRE(cV.data() == V.data());

        // In-place mutation via Eigen expression reflects directly in mesh
        const ScalarType prevX = m.vertex(0).position().x();
        V.rowwise() += Eigen::Matrix<ScalarType, 1, 3>(
            ScalarType(2), ScalarType(-3), ScalarType(5));
        REQUIRE(m.vertex(0).position().x() == prevX + ScalarType(2));
        REQUIRE(cV(0, 0) == m.vertex(0).position().x());
    }

    SECTION("Face vertex indices zero-copy read and in-place mutation")
    {
        auto F = vcl::faceVertexIndicesMatrixMap(m);
        REQUIRE(F.rows() == static_cast<Eigen::Index>(m.faceCount()));
        REQUIRE(F.cols() == 3);
        REQUIRE(F.data() == m.faces().vertexIndices().data()->data());

        for (vcl::uint i = 0; i < m.faceCount(); ++i) {
            for (vcl::uint j = 0; j < 3; ++j) {
                REQUIRE(F(i, j) == m.face(i).vertexIndex(j));
            }
        }

        // Lazy .cast<int>() expression interoperates with Eigen
        Eigen::MatrixX3i Fi = F.template cast<int>();
        REQUIRE(Fi(0, 0) == static_cast<int>(m.face(0).vertexIndex(0)));

        // In-place mutation
        IndexType oldV0 = m.face(0).vertexIndex(0);
        IndexType oldV1 = m.face(0).vertexIndex(1);
        F(0, 0)         = oldV1;
        F(0, 1)         = oldV0;
        REQUIRE(m.face(0).vertexIndex(0) == oldV1);
        REQUIRE(m.face(0).vertexIndex(1) == oldV0);
    }

    SECTION("Normals, colors, quality, texcoords, and material indices")
    {
        // Normals
        for (vcl::uint i = 0; i < m.vertexCount(); ++i) {
            m.vertex(i).normal() = vcl::Point3<ScalarType>(
                ScalarType(i), ScalarType(i + 1), ScalarType(i + 2));
        }
        auto VN = vcl::vertexNormalsMatrixMap(m);
        REQUIRE(VN.data() == m.vertices().normals().data()->data());
        REQUIRE(VN(1, 0) == ScalarType(1));
        VN(1, 2) = ScalarType(42);
        REQUIRE(m.vertex(1).normal().z() == ScalarType(42));

        auto FN = vcl::faceNormalsMatrixMap(m);
        REQUIRE(FN.data() == m.faces().normals().data()->data());

        // Optional components throw when disabled
        REQUIRE_THROWS_AS(
            vcl::vertexColorsMatrixMap(m), vcl::MissingComponentException);
        REQUIRE_THROWS_AS(
            vcl::faceColorsMatrixMap(m), vcl::MissingComponentException);
        REQUIRE_THROWS_AS(
            vcl::vertexQualityVectorMap(m), vcl::MissingComponentException);
        REQUIRE_THROWS_AS(
            vcl::vertexTexCoordsMatrixMap(m), vcl::MissingComponentException);
        REQUIRE_THROWS_AS(
            vcl::vertexMaterialIndicesVectorMap(m),
            vcl::MissingComponentException);
        REQUIRE_THROWS_AS(
            vcl::faceMaterialIndicesVectorMap(m),
            vcl::MissingComponentException);

        // Colors
        m.enableVertexColor();
        m.enableFaceColor();
        m.vertex(0).color() = vcl::Color(10, 20, 30, 40);
        auto VC             = vcl::vertexColorsMatrixMap(m);
        REQUIRE(VC.rows() == static_cast<Eigen::Index>(m.vertexCount()));
        REQUIRE(VC.cols() == 4);
        REQUIRE(VC.data() == m.vertices().colors().data()->data());
        REQUIRE(VC(0, 0) == 10);
        REQUIRE(VC(0, 1) == 20);
        REQUIRE(VC(0, 2) == 30);
        REQUIRE(VC(0, 3) == 40);
        VC(0, 1) = 99;
        REQUIRE(m.vertex(0).color().green() == 99);

        auto FC = vcl::faceColorsMatrixMap(m);
        REQUIRE(FC.data() == m.faces().colors().data()->data());

        // Quality
        m.enableVertexQuality();
        m.enableFaceQuality();
        m.vertex(0).quality() = ScalarType(3.5);
        auto VQ               = vcl::vertexQualityVectorMap(m);
        REQUIRE(VQ.size() == static_cast<Eigen::Index>(m.vertexCount()));
        REQUIRE(VQ.data() == m.vertices().qualities().data());
        REQUIRE(VQ[0] == ScalarType(3.5));
        VQ[0] = ScalarType(7.25);
        REQUIRE(m.vertex(0).quality() == ScalarType(7.25));

        auto FQ = vcl::faceQualityVectorMap(m);
        REQUIRE(FQ.data() == m.faces().qualities().data());

        // TexCoords
        m.enableVertexTexCoord();
        m.vertex(0).texCoord() =
            vcl::TexCoord<ScalarType>(ScalarType(0.25), ScalarType(0.75));
        auto UV = vcl::vertexTexCoordsMatrixMap(m);
        REQUIRE(UV.rows() == static_cast<Eigen::Index>(m.vertexCount()));
        REQUIRE(UV.cols() == 2);
        REQUIRE(UV.data() == m.vertices().texCoords().data()->data());
        REQUIRE(UV(0, 0) == ScalarType(0.25));
        REQUIRE(UV(0, 1) == ScalarType(0.75));
        UV(0, 1) = ScalarType(0.5);
        REQUIRE(m.vertex(0).texCoord().v() == ScalarType(0.5));

        // Material indices
        m.enableVertexMaterialIndex();
        m.enableFaceMaterialIndex();
        m.vertex(0).materialIndex() = 3;
        m.face(0).materialIndex()   = 5;
        auto VM                     = vcl::vertexMaterialIndicesVectorMap(m);
        auto FM                     = vcl::faceMaterialIndicesVectorMap(m);
        REQUIRE(VM.data() == m.vertices().materialIndices().data());
        REQUIRE(FM.data() == m.faces().materialIndices().data());
        REQUIRE(VM[0] == 3);
        REQUIRE(VM[1] == vcl::USHORT_NULL);
        REQUIRE(FM[0] == 5);
        FM[0] = 2;
        REQUIRE(m.face(0).materialIndex() == 2);
    }

    SECTION("Custom component zero-copy vector and matrix maps")
    {
        m.template addVertexCustomComponent<double>("scalar_cc");
        m.template addVertexCustomComponent<bool>("flag_cc");
        m.template addFaceCustomComponent<vcl::Point3f>("vec_cc");
        m.template addVertexCustomComponent<vcl::Color>("col_cc");
        m.template addVertexCustomComponent<vcl::TexCoordd>("uv_cc");

        m.vertex(0).template customComponent<double>("scalar_cc") = 12.5;
        m.vertex(0).template customComponent<bool>("flag_cc")     = true;
        m.face(0).template customComponent<vcl::Point3f>("vec_cc") =
            vcl::Point3f(1.f, 2.f, 3.f);
        m.vertex(0).template customComponent<vcl::Color>("col_cc") =
            vcl::Color(11, 22, 33, 44);
        m.vertex(0).template customComponent<vcl::TexCoordd>("uv_cc") =
            vcl::TexCoordd(0.1, 0.9);

        auto sMap = vcl::vertexCustomComponentVectorMap<double>(m, "scalar_cc");
        auto bMap = vcl::vertexCustomComponentVectorMap<bool>(m, "flag_cc");
        auto pMap =
            vcl::faceCustomComponentMatrixMap<vcl::Point3f>(m, "vec_cc");
        auto cMap =
            vcl::vertexCustomComponentMatrixMap<vcl::Color>(m, "col_cc");
        auto tMap =
            vcl::vertexCustomComponentMatrixMap<vcl::TexCoordd>(m, "uv_cc");

        REQUIRE(
            sMap.data() ==
            m.template vertexCustomComponentVectorHandle<double>("scalar_cc")
                .data());
        REQUIRE(sMap[0] == 12.5);
        sMap[0] = -4.25;
        REQUIRE(
            m.vertex(0).template customComponent<double>("scalar_cc") == -4.25);

        REQUIRE(bMap[0] == true);
        bMap[0] = false;
        REQUIRE(m.vertex(0).template customComponent<bool>("flag_cc") == false);

        REQUIRE(pMap.rows() == static_cast<Eigen::Index>(m.faceCount()));
        REQUIRE(pMap.cols() == 3);
        REQUIRE(pMap(0, 2) == 3.f);
        pMap(0, 2) = 9.f;
        REQUIRE(
            m.face(0).template customComponent<vcl::Point3f>("vec_cc").z() ==
            9.f);

        REQUIRE(cMap.cols() == 4);
        REQUIRE(cMap(0, 3) == 44);
        cMap(0, 3) = 200;
        REQUIRE(
            m.vertex(0)
                .template customComponent<vcl::Color>("col_cc")
                .alpha() == 200);

        REQUIRE(tMap.cols() == 2);
        REQUIRE(tMap(0, 0) == 0.1);
        tMap(0, 0) = 0.6;
        REQUIRE(
            m.vertex(0).template customComponent<vcl::TexCoordd>("uv_cc").u() ==
            0.6);

        // Error handling for missing name / wrong type
        REQUIRE_THROWS_AS(
            vcl::vertexCustomComponentVectorMap<double>(m, "missing"),
            std::out_of_range);
        REQUIRE_THROWS_AS(
            vcl::vertexCustomComponentVectorMap<int>(m, "scalar_cc"),
            vcl::BadCustomComponentTypeException);
    }

    SECTION("Compactness enforcement")
    {
        m.template addVertexCustomComponent<double>("w");
        m.deleteVertex(0);

        REQUIRE_THROWS_AS(
            vcl::vertexPositionsMatrixMap(m), vcl::MissingCompactnessException);
        REQUIRE_THROWS_AS(
            vcl::vertexNormalsMatrixMap(m), vcl::MissingCompactnessException);
        // Face indices also require vertex compactness
        REQUIRE_THROWS_AS(
            vcl::faceVertexIndicesMatrixMap(m),
            vcl::MissingCompactnessException);
        REQUIRE_THROWS_AS(
            vcl::vertexCustomComponentVectorMap<double>(m, "w"),
            vcl::MissingCompactnessException);

        m.compactVertices();
        REQUIRE_NOTHROW(vcl::vertexPositionsMatrixMap(m));
        REQUIRE_NOTHROW(vcl::faceVertexIndicesMatrixMap(m));

        m.deleteFace(0);
        REQUIRE_THROWS_AS(
            vcl::faceVertexIndicesMatrixMap(m),
            vcl::MissingCompactnessException);
        REQUIRE_THROWS_AS(
            vcl::faceNormalsMatrixMap(m), vcl::MissingCompactnessException);

        m.compactFaces();
        REQUIRE_NOTHROW(vcl::faceVertexIndicesMatrixMap(m));
    }

    SECTION("Empty mesh maps safely")
    {
        MeshType empty;
        empty.enableVertexColor();
        empty.enableVertexQuality();
        empty.enableVertexTexCoord();
        empty.enableVertexMaterialIndex();
        empty.template addVertexCustomComponent<double>("cc");

        auto V  = vcl::vertexPositionsMatrixMap(empty);
        auto F  = vcl::faceVertexIndicesMatrixMap(empty);
        auto VC = vcl::vertexColorsMatrixMap(empty);
        auto VQ = vcl::vertexQualityVectorMap(empty);
        auto UV = vcl::vertexTexCoordsMatrixMap(empty);
        auto VM = vcl::vertexMaterialIndicesVectorMap(empty);
        auto CC = vcl::vertexCustomComponentVectorMap<double>(empty, "cc");

        REQUIRE(V.rows() == 0);
        REQUIRE(V.cols() == 3);
        REQUIRE(V.data() == nullptr);
        REQUIRE(F.rows() == 0);
        REQUIRE(F.cols() == 3);
        REQUIRE(F.data() == nullptr);
        REQUIRE(VC.rows() == 0);
        REQUIRE(VC.cols() == 4);
        REQUIRE(VC.data() == nullptr);
        REQUIRE(VQ.size() == 0);
        REQUIRE(VQ.data() == nullptr);
        REQUIRE(UV.rows() == 0);
        REQUIRE(UV.cols() == 2);
        REQUIRE(UV.data() == nullptr);
        REQUIRE(VM.size() == 0);
        REQUIRE(VM.data() == nullptr);
        REQUIRE(CC.size() == 0);
        REQUIRE(CC.data() == nullptr);
    }
}

TEST_CASE("Zero-copy Eigen::Map views on EdgeMesh and PolyMesh")
{
    SECTION("EdgeMesh")
    {
        vcl::EdgeMesh em;
        em.addVertices(
            vcl::Point3d(0, 0, 0),
            vcl::Point3d(1, 0, 0),
            vcl::Point3d(1, 1, 0));
        em.addEdge(0, 1);
        em.addEdge(1, 2);
        em.enableEdgeColor();
        em.enableEdgeQuality();
        em.enableEdgeNormal();
        em.edge(0).color()   = vcl::Color(1, 2, 3, 4);
        em.edge(0).quality() = 8.5;
        em.edge(0).normal()  = vcl::Point3d(0, 0, 1);

        auto E  = vcl::edgeVertexIndicesMatrixMap(em);
        auto EC = vcl::edgeColorsMatrixMap(em);
        auto EQ = vcl::edgeQualityVectorMap(em);
        auto EN = vcl::edgeNormalsMatrixMap(em);

        REQUIRE(E.rows() == 2);
        REQUIRE(E.cols() == 2);
        REQUIRE(E.data() == em.edges().vertexIndices().data()->data());
        REQUIRE(E(0, 0) == 0);
        REQUIRE(E(0, 1) == 1);
        REQUIRE(E(1, 0) == 1);
        REQUIRE(E(1, 1) == 2);

        E(1, 1) = 0;
        REQUIRE(em.edge(1).vertexIndex(1) == 0);

        REQUIRE(EC(0, 0) == 1);
        REQUIRE(EQ[0] == 8.5);
        REQUIRE(EN(0, 2) == 1.0);

        em.deleteVertex(2);
        REQUIRE_THROWS_AS(
            vcl::edgeVertexIndicesMatrixMap(em),
            vcl::MissingCompactnessException);
    }

    SECTION("PolyMesh supports vertex/face attribute maps")
    {
        vcl::PolyMesh pm = vcl::loadMesh<vcl::PolyMesh>(
            VCLIB_EXAMPLE_MESHES_PATH "/cube_poly.ply");

        auto V  = vcl::vertexPositionsMatrixMap(pm);
        auto FN = vcl::faceNormalsMatrixMap(pm);
        REQUIRE(V.rows() == static_cast<Eigen::Index>(pm.vertexCount()));
        REQUIRE(V.cols() == 3);
        REQUIRE(V.data() == pm.vertices().positions().data()->data());
        REQUIRE(FN.rows() == static_cast<Eigen::Index>(pm.faceCount()));
        REQUIRE(FN.cols() == 3);
        REQUIRE(FN.data() == pm.faces().normals().data()->data());
    }
}
