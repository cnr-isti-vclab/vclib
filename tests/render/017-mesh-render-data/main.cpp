// VCLib - Visual Computing Library
// Copyright (C) 2021-2027 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include <vclib/meshes.h>
#include <vclib/render/drawable/mesh/mesh_render_data.h>
#include <vclib/render/drawable/mesh/mesh_render_settings.h>

#include <catch2/catch_template_test_macros.hpp>
#include <catch2/catch_test_macros.hpp>

#include <cstdint>
#include <cstring>
#include <new>
#include <vector>

namespace {

template<vcl::MeshConcept Mesh>
class TestMeshRenderData : public vcl::MeshRenderData
{
    using MeshType = Mesh;
    using Base     = vcl::MeshRenderData;
    using MRI      = vcl::MeshRenderInfo;

    friend Base;

public:
    std::vector<float>    vertPositions;
    std::vector<float>    vertNormals;
    std::vector<uint32_t> vertColors;
    std::vector<float>    vertTexCoords;
    std::vector<float>    wedgeTexCoords;
    std::vector<uint32_t> triIndices;
    std::vector<float>    triNormals;
    std::vector<uint32_t> triColors;
    std::vector<uint32_t> edgeIndices;
    std::vector<float>    edgeNormals;
    std::vector<uint32_t> edgeColors;
    std::vector<uint32_t> wireframeIndices;

    TestMeshRenderData() = default;

    explicit TestMeshRenderData(
        const MeshType&    mesh,
        MRI::BuffersBitSet buffersToFill = MRI::BUFFERS_ALL) :
            Base(buffersToFill)
    {
        Base::update(mesh, buffersToFill);
    }

    using Base::numWireframeLines;

private:
    void setVertexPositionsBuffer(const MeshType& mesh)
    {
        vertPositions.resize(Base::numVerts() * 3);
        Base::fillVertexPositions(mesh, vertPositions.data());
    }

    void setVertexNormalsBuffer(const MeshType& mesh)
    {
        vertNormals.resize(Base::numVerts() * 3);
        Base::fillVertexNormals(mesh, vertNormals.data());
    }

    void setVertexColorsBuffer(const MeshType& mesh)
    {
        vertColors.resize(Base::numVerts());
        Base::fillVertexColors(
            mesh, vertColors.data(), vcl::Color::Format::ABGR);
    }

    void setVertexTexCoordsBuffer(const MeshType& mesh)
    {
        vertTexCoords.resize(Base::numVerts() * 2);
        Base::fillVertexTexCoords(mesh, vertTexCoords.data());
    }

    void setWedgeTexCoordsBuffer(const vcl::FaceMeshConcept auto& mesh)
    {
        wedgeTexCoords.resize(Base::numVerts() * 2);
        Base::fillWedgeTexCoords(mesh, wedgeTexCoords.data());
    }

    void setTriangleIndicesBuffer(const vcl::FaceMeshConcept auto& mesh)
    {
        triIndices.resize(Base::numTris() * 3);
        Base::fillTriangleIndices(mesh, triIndices.data());
        triIndices.resize(Base::numTris() * 3);
    }

    void setTriangleNormalsBuffer(const vcl::FaceMeshConcept auto& mesh)
    {
        triNormals.resize(Base::numTris() * 3);
        Base::fillTriangleNormals(mesh, triNormals.data());
    }

    void setTriangleColorsBuffer(const vcl::FaceMeshConcept auto& mesh)
    {
        triColors.resize(Base::numTris());
        Base::fillTriangleColors(
            mesh, triColors.data(), vcl::Color::Format::ABGR);
    }

    void setEdgeIndicesBuffer(const vcl::EdgeMeshConcept auto& mesh)
    {
        edgeIndices.resize(Base::numEdges() * 2);
        Base::fillEdgeIndices(mesh, edgeIndices.data());
    }

    void setEdgeNormalsBuffer(const vcl::EdgeMeshConcept auto& mesh)
    {
        edgeNormals.resize(Base::numEdges() * 3);
        Base::fillEdgeNormals(mesh, edgeNormals.data());
    }

    void setEdgeColorsBuffer(const vcl::EdgeMeshConcept auto& mesh)
    {
        edgeColors.resize(Base::numEdges());
        Base::fillEdgeColors(mesh, edgeColors.data(), vcl::Color::Format::ABGR);
    }

    void setWireframeIndicesBuffer(const vcl::FaceMeshConcept auto& mesh)
    {
        wireframeIndices.resize(Base::numWireframeLines() * 2);
        Base::fillWireframeIndices(mesh, wireframeIndices.data());
    }
};

template<typename TriMeshType>
TriMeshType makeBaseTriMesh()
{
    using ScalarType = vcl::ScalarType<TriMeshType>;
    using PointType  = vcl::Point3<ScalarType>;

    TriMeshType m;
    m.addVertices(6);
    m.vertex(0).position() = PointType(0, 0, 0);
    m.vertex(1).position() = PointType(1, 0, 0);
    m.vertex(2).position() = PointType(1, 1, 0);
    m.vertex(3).position() = PointType(0, 1, 0);
    m.vertex(4).position() = PointType(2, 0, 0);
    m.vertex(5).position() = PointType(2, 1, 0);

    // 4 triangles
    m.addFace(0, 1, 2);
    m.addFace(0, 2, 3);
    m.addFace(1, 4, 5);
    m.addFace(1, 5, 2);

    m.enableVertexColor();
    m.enableFaceColor();
    for (vcl::uint i = 0; i < 6; ++i) {
        m.vertex(i).normal() = PointType(0, 0, static_cast<ScalarType>(i + 1));
        m.vertex(i).color()  = vcl::Color(10 + i * 20, 20 + i * 15, 30, 255);
    }
    for (vcl::uint i = 0; i < 4; ++i) {
        m.face(i).normal() = PointType(static_cast<ScalarType>(i + 1), 0, 0);
        m.face(i).color() =
            vcl::Color(50 + i * 40, 10 + i * 20, 200 - i * 30, 255);
    }
    return m;
}

} // namespace

TEMPLATE_TEST_CASE(
    "MeshRenderData - TriMesh no materials, empty, and material chunks",
    "[render][mesh_render_data]",
    vcl::TriMesh,
    vcl::TriMeshf)
{
    using TriMesh = TestType;

    SECTION("Empty TriMesh")
    {
        TriMesh                     empty;
        TestMeshRenderData<TriMesh> rd(empty);

        REQUIRE(rd.numVerts() == 0);
        REQUIRE(rd.numTris() == 0);
        REQUIRE(rd.triangleChunksNumber() == 0);
        REQUIRE(rd.triPolyIndexMap().triangleCount() == 0);
        REQUIRE(rd.triPolyIndexMap().isMappingTrivial());
        REQUIRE(rd.triIndices.empty());
    }

    SECTION("Compact TriMesh with no materials")
    {
        TriMesh                     m = makeBaseTriMesh<TriMesh>();
        TestMeshRenderData<TriMesh> rd(m);

        REQUIRE(rd.numVerts() == 6);
        REQUIRE(rd.numTris() == 4);
        REQUIRE(rd.triPolyIndexMap().isMappingTrivial());
        REQUIRE(rd.triPolyIndexMap().triangleCount() == 4);
        REQUIRE(rd.triangleChunksNumber() == 1);

        auto c0 = rd.triangleChunk(0);
        REQUIRE(c0.firstTriangle == 0);
        REQUIRE(c0.triangleCount == 4);
        REQUIRE(c0.vertMaterialId == vcl::USHORT_NULL);
        REQUIRE(c0.faceMaterialId == vcl::USHORT_NULL);

        REQUIRE(
            rd.triIndices ==
            std::vector<uint32_t> {0, 1, 2, 0, 2, 3, 1, 4, 5, 1, 5, 2});

        for (vcl::uint i = 0; i < 4; ++i) {
            REQUIRE(rd.triPolyIndexMap().polygon(i) == i);
            REQUIRE(rd.triColors[i] == m.face(i).color().abgr());
            REQUIRE(
                rd.triNormals[i * 3 + 0] ==
                static_cast<float>(m.face(i).normal().x()));
        }
        for (vcl::uint i = 0; i < 6; ++i) {
            REQUIRE(rd.vertColors[i] == m.vertex(i).color().abgr());
            REQUIRE(
                rd.vertPositions[i * 3 + 0] ==
                static_cast<float>(m.vertex(i).position().x()));
            REQUIRE(
                rd.vertNormals[i * 3 + 2] ==
                static_cast<float>(m.vertex(i).normal().z()));
        }
    }

    SECTION("Single-material TriMesh (all faces share one material)")
    {
        TriMesh m = makeBaseTriMesh<TriMesh>();
        m.enableFaceMaterialIndex();
        for (auto f : m.faces())
            f.materialIndex() = 2;

        TestMeshRenderData<TriMesh> rd(m);

        REQUIRE(rd.numTris() == 4);
        REQUIRE(rd.triPolyIndexMap().isMappingTrivial());
        REQUIRE(rd.triangleChunksNumber() == 1);

        auto c0 = rd.triangleChunk(0);
        REQUIRE(c0.firstTriangle == 0);
        REQUIRE(c0.triangleCount == 4);
        REQUIRE(c0.vertMaterialId == vcl::USHORT_NULL);
        REQUIRE(c0.faceMaterialId == 2);
        REQUIRE(
            rd.triIndices ==
            std::vector<uint32_t> {0, 1, 2, 0, 2, 3, 1, 4, 5, 1, 5, 2});
    }

    SECTION("Already-sorted multi-material TriMesh")
    {
        TriMesh m = makeBaseTriMesh<TriMesh>();
        m.enableFaceMaterialIndex();
        m.face(0).materialIndex() = 0;
        m.face(1).materialIndex() = 0;
        m.face(2).materialIndex() = 3;
        m.face(3).materialIndex() = vcl::USHORT_NULL;

        TestMeshRenderData<TriMesh> rd(m);

        REQUIRE(rd.numTris() == 4);
        REQUIRE(rd.triPolyIndexMap().isMappingTrivial());
        REQUIRE(rd.triangleChunksNumber() == 3);

        auto c0 = rd.triangleChunk(0);
        REQUIRE(c0.firstTriangle == 0);
        REQUIRE(c0.triangleCount == 2);
        REQUIRE(c0.vertMaterialId == vcl::USHORT_NULL);
        REQUIRE(c0.faceMaterialId == 0);

        auto c1 = rd.triangleChunk(1);
        REQUIRE(c1.firstTriangle == 2);
        REQUIRE(c1.triangleCount == 1);
        REQUIRE(c1.faceMaterialId == 3);

        auto c2 = rd.triangleChunk(2);
        REQUIRE(c2.firstTriangle == 3);
        REQUIRE(c2.triangleCount == 1);
        REQUIRE(c2.faceMaterialId == vcl::USHORT_NULL);

        for (vcl::uint i = 0; i < 4; ++i) {
            REQUIRE(rd.triColors[i] == m.face(i).color().abgr());
        }
    }

    SECTION("Unsorted multi-material TriMesh (stable sort + permutation)")
    {
        TriMesh m = makeBaseTriMesh<TriMesh>();
        m.enableFaceMaterialIndex();
        m.face(0).materialIndex() = 3;
        m.face(1).materialIndex() = 0;
        m.face(2).materialIndex() = vcl::USHORT_NULL;
        m.face(3).materialIndex() = 0;

        TestMeshRenderData<TriMesh> rd(m);

        // Expected stable order: face 1 (0), face 3 (0), face 0 (3), face 2
        // (USHORT_NULL)
        REQUIRE(rd.numTris() == 4);
        REQUIRE_FALSE(rd.triPolyIndexMap().isMappingTrivial());
        REQUIRE(rd.triPolyIndexMap().polygon(0) == 1);
        REQUIRE(rd.triPolyIndexMap().polygon(1) == 3);
        REQUIRE(rd.triPolyIndexMap().polygon(2) == 0);
        REQUIRE(rd.triPolyIndexMap().polygon(3) == 2);

        REQUIRE(rd.triangleChunksNumber() == 3);
        REQUIRE(rd.triangleChunk(0).firstTriangle == 0);
        REQUIRE(rd.triangleChunk(0).triangleCount == 2);
        REQUIRE(rd.triangleChunk(0).faceMaterialId == 0);
        REQUIRE(rd.triangleChunk(1).firstTriangle == 2);
        REQUIRE(rd.triangleChunk(1).triangleCount == 1);
        REQUIRE(rd.triangleChunk(1).faceMaterialId == 3);
        REQUIRE(rd.triangleChunk(2).firstTriangle == 3);
        REQUIRE(rd.triangleChunk(2).triangleCount == 1);
        REQUIRE(rd.triangleChunk(2).faceMaterialId == vcl::USHORT_NULL);

        // Triangles and per-triangle attributes must follow permuted order
        REQUIRE(
            rd.triIndices ==
            std::vector<uint32_t> {0, 2, 3, 1, 5, 2, 0, 1, 2, 1, 4, 5});
        for (vcl::uint t = 0; t < 4; ++t) {
            vcl::uint fIdx = rd.triPolyIndexMap().polygon(t);
            REQUIRE(rd.triColors[t] == m.face(fIdx).color().abgr());
            REQUIRE(
                rd.triNormals[t * 3 + 0] ==
                static_cast<float>(m.face(fIdx).normal().x()));
        }
    }

    SECTION("Both vertex and face material indices (lexicographic ordering)")
    {
        TriMesh m = makeBaseTriMesh<TriMesh>();
        m.enableVertexMaterialIndex();
        m.enableFaceMaterialIndex();

        // Face first vertices: f0->v0, f1->v0, f2->v1, f3->v1
        // Set v0 mat=1, v1 mat=0 so (vMat, fMat) pairs are:
        // f0: (1, 0), f1: (1, 2), f2: (0, 2), f3: (0, 1)
        m.vertex(0).materialIndex() = 1;
        m.vertex(1).materialIndex() = 0;
        m.face(0).materialIndex()   = 0;
        m.face(1).materialIndex()   = 2;
        m.face(2).materialIndex()   = 2;
        m.face(3).materialIndex()   = 1;

        TestMeshRenderData<TriMesh> rd(m);

        // Expected order: f3 (0,1), f2 (0,2), f0 (1,0), f1 (1,2)
        REQUIRE_FALSE(rd.triPolyIndexMap().isMappingTrivial());
        REQUIRE(rd.triPolyIndexMap().polygon(0) == 3);
        REQUIRE(rd.triPolyIndexMap().polygon(1) == 2);
        REQUIRE(rd.triPolyIndexMap().polygon(2) == 0);
        REQUIRE(rd.triPolyIndexMap().polygon(3) == 1);

        REQUIRE(rd.triangleChunksNumber() == 4);
        REQUIRE(rd.triangleChunk(0).vertMaterialId == 0);
        REQUIRE(rd.triangleChunk(0).faceMaterialId == 1);
        REQUIRE(rd.triangleChunk(1).vertMaterialId == 0);
        REQUIRE(rd.triangleChunk(1).faceMaterialId == 2);
        REQUIRE(rd.triangleChunk(2).vertMaterialId == 1);
        REQUIRE(rd.triangleChunk(2).faceMaterialId == 0);
        REQUIRE(rd.triangleChunk(3).vertMaterialId == 1);
        REQUIRE(rd.triangleChunk(3).faceMaterialId == 2);

        // Already-sorted (vertMat, faceMat) case
        m.vertex(0).materialIndex() = 0;
        m.vertex(1).materialIndex() = 1;
        m.face(0).materialIndex()   = 1;
        m.face(1).materialIndex()   = 2;
        m.face(2).materialIndex()   = 0;
        m.face(3).materialIndex()   = 0;

        TestMeshRenderData<TriMesh> rdSorted(m);
        REQUIRE(rdSorted.triPolyIndexMap().isMappingTrivial());
        REQUIRE(rdSorted.triangleChunksNumber() == 3);
        REQUIRE(rdSorted.triangleChunk(0).triangleCount == 1);
        REQUIRE(rdSorted.triangleChunk(0).vertMaterialId == 0);
        REQUIRE(rdSorted.triangleChunk(0).faceMaterialId == 1);
        REQUIRE(rdSorted.triangleChunk(1).triangleCount == 1);
        REQUIRE(rdSorted.triangleChunk(1).vertMaterialId == 0);
        REQUIRE(rdSorted.triangleChunk(1).faceMaterialId == 2);
        REQUIRE(rdSorted.triangleChunk(2).triangleCount == 2);
        REQUIRE(rdSorted.triangleChunk(2).vertMaterialId == 1);
        REQUIRE(rdSorted.triangleChunk(2).faceMaterialId == 0);

        // materialIndex() picks faceMaterialId vs vertMaterialId by surface
        // color mode when both are available
        vcl::MeshRenderSettings mrsBoth(m);
        mrsBoth.setSurface(vcl::MeshRenderInfo::Surface::COLOR_FACE);
        REQUIRE(rdSorted.materialIndex(mrsBoth, 0) == 1);
        mrsBoth.setSurface(vcl::MeshRenderInfo::Surface::COLOR_USER);
        REQUIRE(rdSorted.materialIndex(mrsBoth, 0) == 0);
    }

    SECTION(
        "materialIndex selection when only face or only vertex material "
        "index is available")
    {
        using enum vcl::MeshRenderInfo::Surface;

        // Face-only materials (e.g. glTF with VertexTexCoord +
        // FaceMaterialIndex): COLOR_VERTEX_TEX and COLOR_USER must use
        // faceMaterialId, while USHORT_NULL chunks stay USHORT_NULL.
        TriMesh mFaceOnly = makeBaseTriMesh<TriMesh>();
        mFaceOnly.enableVertexTexCoord();
        mFaceOnly.enableFaceMaterialIndex();
        mFaceOnly.pushMaterial(vcl::Material());
        mFaceOnly.pushMaterial(vcl::Material());
        mFaceOnly.face(0).materialIndex() = 0;
        mFaceOnly.face(1).materialIndex() = 1;
        mFaceOnly.face(2).materialIndex() = vcl::USHORT_NULL;
        mFaceOnly.face(3).materialIndex() = vcl::USHORT_NULL;

        TestMeshRenderData<TriMesh> rdFaceOnly(mFaceOnly);
        REQUIRE(rdFaceOnly.triangleChunksNumber() == 3);

        vcl::MeshRenderSettings mrsFaceOnly(mFaceOnly);
        mrsFaceOnly.setSurface(COLOR_VERTEX_TEX);
        REQUIRE(rdFaceOnly.materialIndex(mrsFaceOnly, 0) == 0);
        REQUIRE(rdFaceOnly.materialIndex(mrsFaceOnly, 1) == 1);
        REQUIRE(rdFaceOnly.materialIndex(mrsFaceOnly, 2) == vcl::USHORT_NULL);

        mrsFaceOnly.setSurface(COLOR_USER);
        REQUIRE(rdFaceOnly.materialIndex(mrsFaceOnly, 0) == 0);
        REQUIRE(rdFaceOnly.materialIndex(mrsFaceOnly, 1) == 1);
        REQUIRE(rdFaceOnly.materialIndex(mrsFaceOnly, 2) == vcl::USHORT_NULL);

        // Vertex-only materials: COLOR_FACE also falls back to vertMaterialId.
        TriMesh mVertOnly = makeBaseTriMesh<TriMesh>();
        mVertOnly.enableVertexMaterialIndex();
        mVertOnly.enableFaceColor();
        mVertOnly.vertex(0).materialIndex() = 2;
        mVertOnly.vertex(1).materialIndex() = vcl::USHORT_NULL;

        TestMeshRenderData<TriMesh> rdVertOnly(mVertOnly);
        REQUIRE(rdVertOnly.triangleChunksNumber() == 2);

        vcl::MeshRenderSettings mrsVertOnly(mVertOnly);
        mrsVertOnly.setSurface(COLOR_FACE);
        REQUIRE(rdVertOnly.materialIndex(mrsVertOnly, 0) == 2);
        REQUIRE(rdVertOnly.materialIndex(mrsVertOnly, 1) == vcl::USHORT_NULL);

        // Both components enabled, but only face materials are populated on
        // triangles (e.g. mixed glTF with Triangles + Lines/Points materials):
        // COLOR_VERTEX_TEX and COLOR_USER must still resolve faceMaterialId.
        TriMesh mMixed = makeBaseTriMesh<TriMesh>();
        mMixed.enableVertexTexCoord();
        mMixed.enableFaceMaterialIndex();
        mMixed.enableVertexMaterialIndex();
        mMixed.pushMaterial(vcl::Material());
        mMixed.pushMaterial(vcl::Material());
        mMixed.face(0).materialIndex() = 0;
        mMixed.face(1).materialIndex() = 1;
        mMixed.face(2).materialIndex() = vcl::USHORT_NULL;
        mMixed.face(3).materialIndex() = vcl::USHORT_NULL;

        TestMeshRenderData<TriMesh> rdMixed(mMixed);
        REQUIRE(rdMixed.triangleChunksNumber() == 3);

        vcl::MeshRenderSettings mrsMixed(mMixed);
        mrsMixed.setSurface(COLOR_VERTEX_TEX);
        REQUIRE(rdMixed.materialIndex(mrsMixed, 0) == 0);
        REQUIRE(rdMixed.materialIndex(mrsMixed, 1) == 1);
        REQUIRE(rdMixed.materialIndex(mrsMixed, 2) == vcl::USHORT_NULL);

        mrsMixed.setSurface(COLOR_USER);
        REQUIRE(rdMixed.materialIndex(mrsMixed, 0) == 0);
        REQUIRE(rdMixed.materialIndex(mrsMixed, 1) == 1);
        REQUIRE(rdMixed.materialIndex(mrsMixed, 2) == vcl::USHORT_NULL);
    }

    SECTION("Non-compact TriMesh (deleted vertex and face)")
    {
        TriMesh m = makeBaseTriMesh<TriMesh>();
        // Delete face 1 (0,2,3) and vertex 3 (now unreferenced)
        m.deleteFace(1);
        m.deleteVertex(3);
        REQUIRE_FALSE(m.vertices().isCompact());
        REQUIRE_FALSE(m.faces().isCompact());

        // Without materials: 3 surviving faces (0, 2, 3), vertices 4->3, 5->4
        TestMeshRenderData<TriMesh> rdNoMat(m);
        REQUIRE(rdNoMat.numVerts() == 5);
        REQUIRE(rdNoMat.numTris() == 3);
        REQUIRE_FALSE(rdNoMat.triPolyIndexMap().isMappingTrivial());
        REQUIRE(rdNoMat.triPolyIndexMap().polygon(0) == 0);
        REQUIRE(rdNoMat.triPolyIndexMap().polygon(1) == 2);
        REQUIRE(rdNoMat.triPolyIndexMap().polygon(2) == 3);
        REQUIRE(rdNoMat.triangleChunksNumber() == 1);
        REQUIRE(rdNoMat.triangleChunk(0).triangleCount == 3);
        REQUIRE(
            rdNoMat.triIndices ==
            std::vector<uint32_t> {0, 1, 2, 1, 3, 4, 1, 4, 2});

        // With unsorted face materials on surviving faces: f0=5, f2=1, f3=1
        m.enableFaceMaterialIndex();
        m.face(0).materialIndex() = 5;
        m.face(2).materialIndex() = 1;
        m.face(3).materialIndex() = 1;

        TestMeshRenderData<TriMesh> rdMat(m);
        REQUIRE(rdMat.numTris() == 3);
        REQUIRE(rdMat.triPolyIndexMap().polygon(0) == 2);
        REQUIRE(rdMat.triPolyIndexMap().polygon(1) == 3);
        REQUIRE(rdMat.triPolyIndexMap().polygon(2) == 0);
        REQUIRE(rdMat.triangleChunksNumber() == 2);
        REQUIRE(rdMat.triangleChunk(0).firstTriangle == 0);
        REQUIRE(rdMat.triangleChunk(0).triangleCount == 2);
        REQUIRE(rdMat.triangleChunk(0).faceMaterialId == 1);
        REQUIRE(rdMat.triangleChunk(1).firstTriangle == 2);
        REQUIRE(rdMat.triangleChunk(1).triangleCount == 1);
        REQUIRE(rdMat.triangleChunk(1).faceMaterialId == 5);
    }

    SECTION("Wedge texcoords vertex duplication with unsorted materials")
    {
        using ScalarType   = vcl::ScalarType<TriMesh>;
        using TexCoordType = vcl::TexCoord<ScalarType>;

        TriMesh m = makeBaseTriMesh<TriMesh>();
        m.enableFaceWedgeTexCoords();
        m.enableFaceMaterialIndex();

        // Give faces 0 and 1 different UVs on shared vertices 0 and 2 so
        // duplication occurs.
        m.face(0).wedge(0).texCoord() = TexCoordType(0.0f, 0.0f);
        m.face(0).wedge(1).texCoord() = TexCoordType(1.0f, 0.0f);
        m.face(0).wedge(2).texCoord() = TexCoordType(1.0f, 1.0f);

        m.face(1).wedge(0).texCoord() = TexCoordType(0.5f, 0.5f);
        m.face(1).wedge(1).texCoord() = TexCoordType(0.8f, 0.8f);
        m.face(1).wedge(2).texCoord() = TexCoordType(0.0f, 1.0f);

        m.face(2).wedge(0).texCoord() = TexCoordType(1.0f, 0.0f);
        m.face(2).wedge(1).texCoord() = TexCoordType(2.0f, 0.0f);
        m.face(2).wedge(2).texCoord() = TexCoordType(2.0f, 1.0f);

        m.face(3).wedge(0).texCoord() = TexCoordType(1.0f, 0.0f);
        m.face(3).wedge(1).texCoord() = TexCoordType(2.0f, 1.0f);
        m.face(3).wedge(2).texCoord() = TexCoordType(1.0f, 1.0f);

        m.face(0).materialIndex() = 2;
        m.face(1).materialIndex() = 0;
        m.face(2).materialIndex() = 2;
        m.face(3).materialIndex() = 0;

        TestMeshRenderData<TriMesh> rd(m);

        // Vertices split across distinct (wedge UV, face material) pairs:
        // v0 (+1), v1 (+1), v2 (+2), v5 (+1) -> 6 + 5 = 11 render vertices
        REQUIRE(rd.numVerts() == 11);
        REQUIRE(rd.numTris() == 4);
        REQUIRE(rd.triangleChunksNumber() == 2);
        REQUIRE(rd.triangleChunk(0).faceMaterialId == 0);
        REQUIRE(rd.triangleChunk(0).triangleCount == 2);
        REQUIRE(rd.triangleChunk(1).faceMaterialId == 2);
        REQUIRE(rd.triangleChunk(1).triangleCount == 2);

        // Every triangle corner's duplicated vertex must carry the exact
        // position and wedge UV of its source face corner.
        for (vcl::uint t = 0; t < 4; ++t) {
            vcl::uint   fIdx = rd.triPolyIndexMap().polygon(t);
            const auto& f    = m.face(fIdx);
            for (vcl::uint k = 0; k < 3; ++k) {
                uint32_t    vi = rd.triIndices[t * 3 + k];
                const auto& p  = f.vertex(k).position();
                const auto& uv = f.wedge(k).texCoord();
                REQUIRE(
                    rd.vertPositions[vi * 3 + 0] == static_cast<float>(p.x()));
                REQUIRE(
                    rd.vertPositions[vi * 3 + 1] == static_cast<float>(p.y()));
                REQUIRE(
                    rd.vertPositions[vi * 3 + 2] == static_cast<float>(p.z()));
                REQUIRE(
                    rd.wedgeTexCoords[vi * 2 + 0] ==
                    static_cast<float>(uv.u()));
                REQUIRE(
                    rd.wedgeTexCoords[vi * 2 + 1] ==
                    static_cast<float>(uv.v()));
            }
        }
    }
}

TEST_CASE(
    "MeshRenderData - PolyMesh triangulation, degenerate faces, and EdgeMesh",
    "[render][mesh_render_data]")
{
    SECTION("PolyMesh quads + triangles (no materials and unsorted materials)")
    {
        vcl::PolyMesh pm;
        pm.addVertices(5);
        pm.vertex(0).position() = {0, 0, 0};
        pm.vertex(1).position() = {1, 0, 0};
        pm.vertex(2).position() = {1, 1, 0};
        pm.vertex(3).position() = {0, 1, 0};
        pm.vertex(4).position() = {2, 0.5, 0};

        pm.addFace(0, 1, 2, 3); // quad -> 2 triangles
        pm.addFace(1, 4, 2);    // tri  -> 1 triangle

        pm.enableFaceColor();
        pm.face(0).color() = vcl::Color::Red;
        pm.face(1).color() = vcl::Color::Blue;

        TestMeshRenderData<vcl::PolyMesh> rdNoMat(pm);
        REQUIRE(rdNoMat.numTris() == 3);
        REQUIRE_FALSE(rdNoMat.triPolyIndexMap().isMappingTrivial());
        REQUIRE(rdNoMat.triangleChunksNumber() == 1);
        REQUIRE(rdNoMat.triangleChunk(0).firstTriangle == 0);
        REQUIRE(rdNoMat.triangleChunk(0).triangleCount == 3);
        REQUIRE(rdNoMat.triPolyIndexMap().polygon(0) == 0);
        REQUIRE(rdNoMat.triPolyIndexMap().polygon(1) == 0);
        REQUIRE(rdNoMat.triPolyIndexMap().polygon(2) == 1);
        REQUIRE(rdNoMat.triColors[0] == vcl::Color(vcl::Color::Red).abgr());
        REQUIRE(rdNoMat.triColors[1] == vcl::Color(vcl::Color::Red).abgr());
        REQUIRE(rdNoMat.triColors[2] == vcl::Color(vcl::Color::Blue).abgr());

        // Unsorted materials: quad mat=2, tri mat=0 -> tri must come first
        pm.enableFaceMaterialIndex();
        pm.face(0).materialIndex() = 2;
        pm.face(1).materialIndex() = 0;

        TestMeshRenderData<vcl::PolyMesh> rdMat(pm);
        REQUIRE(rdMat.numTris() == 3);
        REQUIRE(rdMat.triangleChunksNumber() == 2);
        REQUIRE(rdMat.triangleChunk(0).firstTriangle == 0);
        REQUIRE(rdMat.triangleChunk(0).triangleCount == 1);
        REQUIRE(rdMat.triangleChunk(0).faceMaterialId == 0);
        REQUIRE(rdMat.triangleChunk(1).firstTriangle == 1);
        REQUIRE(rdMat.triangleChunk(1).triangleCount == 2);
        REQUIRE(rdMat.triangleChunk(1).faceMaterialId == 2);
        REQUIRE(rdMat.triPolyIndexMap().polygon(0) == 1);
        REQUIRE(rdMat.triPolyIndexMap().polygon(1) == 0);
        REQUIRE(rdMat.triPolyIndexMap().polygon(2) == 0);
        REQUIRE(rdMat.triColors[0] == vcl::Color(vcl::Color::Blue).abgr());
        REQUIRE(rdMat.triColors[1] == vcl::Color(vcl::Color::Red).abgr());
        REQUIRE(rdMat.triColors[2] == vcl::Color(vcl::Color::Red).abgr());
    }

    SECTION("PolyMesh with degenerate repeated-vertex quad")
    {
        vcl::PolyMesh pm;
        pm.addVertices(4);
        pm.vertex(0).position() = {0, 0, 0};
        pm.vertex(1).position() = {1, 0, 0};
        pm.vertex(2).position() = {0, 1, 0};
        pm.vertex(3).position() = {1, 1, 0};

        // Repeated vertex makes earCut emit 1 triangle instead of 2
        pm.addFace(0, 1, 2, 2);
        pm.addFace(1, 3, 2);

        TestMeshRenderData<vcl::PolyMesh> rd(pm);
        REQUIRE(rd.numTris() == 2);
        REQUIRE(rd.triIndices.size() == 6);
        REQUIRE(rd.triangleChunksNumber() == 1);
        REQUIRE(rd.triangleChunk(0).firstTriangle == 0);
        REQUIRE(rd.triangleChunk(0).triangleCount == 2);
    }

    SECTION("EdgeMesh compact and non-compact buffers")
    {
        vcl::EdgeMesh em;
        em.addVertices(4);
        em.vertex(0).position() = {0, 0, 0};
        em.vertex(1).position() = {1, 0, 0};
        em.vertex(2).position() = {2, 0, 0};
        em.vertex(3).position() = {3, 0, 0};

        em.addEdge(0, 1);
        em.addEdge(1, 2);
        em.addEdge(2, 3);

        em.enableEdgeNormal();
        em.enableEdgeColor();
        em.edge(0).normal() = {1, 0, 0};
        em.edge(1).normal() = {0, 1, 0};
        em.edge(2).normal() = {0, 0, 1};
        em.edge(0).color()  = vcl::Color::Red;
        em.edge(1).color()  = vcl::Color::Green;
        em.edge(2).color()  = vcl::Color::Blue;

        TestMeshRenderData<vcl::EdgeMesh> rd(em);
        REQUIRE(rd.numEdges() == 3);
        REQUIRE(rd.edgeIndices == std::vector<uint32_t> {0, 1, 1, 2, 2, 3});
        REQUIRE(rd.edgeColors[0] == vcl::Color(vcl::Color::Red).abgr());
        REQUIRE(rd.edgeColors[1] == vcl::Color(vcl::Color::Green).abgr());
        REQUIRE(rd.edgeColors[2] == vcl::Color(vcl::Color::Blue).abgr());
        REQUIRE(rd.edgeNormals[0] == 1.0f);
        REQUIRE(rd.edgeNormals[4] == 1.0f);
        REQUIRE(rd.edgeNormals[8] == 1.0f);

        em.deleteEdge(1);
        TestMeshRenderData<vcl::EdgeMesh> rdNc(em);
        REQUIRE(rdNc.numEdges() == 2);
        REQUIRE(rdNc.edgeIndices == std::vector<uint32_t> {0, 1, 2, 3});
        REQUIRE(rdNc.edgeColors[0] == vcl::Color(vcl::Color::Red).abgr());
        REQUIRE(rdNc.edgeColors[1] == vcl::Color(vcl::Color::Blue).abgr());
    }
}

namespace {

using MRI = vcl::MeshRenderInfo;

// Returns true if, for a primitive that can be drawn, one option of each group
// of exclusive options (e.g. COLOR_*) is selected.
template<MRI::Primitive PRIMITIVE, typename Enum>
bool hasOneOptionPerGroup(const vcl::MeshRenderSettings& settings)
{
    if (!settings.can<PRIMITIVE>(Enum::VISIBLE))
        return true;
    for (vcl::uint i = 0; i < vcl::toUnderlying(Enum::COUNT); ++i) {
        const auto [first, last] =
            MRI::exclusiveRange<PRIMITIVE>(static_cast<Enum>(i));
        if (first == last)
            continue;
        vcl::uint selected = 0;
        for (auto j = first; j <= last; ++j)
            selected += settings.is<PRIMITIVE>(static_cast<Enum>(j));
        if (selected != 1)
            return false;
    }
    return true;
}

bool hasOneOptionPerGroup(const vcl::MeshRenderSettings& settings)
{
    using enum MRI::Primitive;
    return hasOneOptionPerGroup<POINTS, MRI::Points>(settings) &&
           hasOneOptionPerGroup<SURFACE, MRI::Surface>(settings) &&
           hasOneOptionPerGroup<WIREFRAME, MRI::Wireframe>(settings) &&
           hasOneOptionPerGroup<EDGES, MRI::Edges>(settings);
}

} // namespace

TEST_CASE(
    "The render settings follow the changes of the mesh",
    "[mesh-render-settings]")
{
    vcl::TriMesh tm;
    tm.addVertices(3);

    SECTION("The lost options are replaced by the default ones")
    {
        tm.addFace(0, 1, 2);
        tm.enableVertexColor();
        vcl::MeshRenderSettings settings(tm);
        settings.setWireframe(MRI::Wireframe::VISIBLE, true);
        settings.setWireframe(MRI::Wireframe::COLOR_VERTEX);
        REQUIRE(settings.isPoints(MRI::Points::COLOR_VERTEX));
        REQUIRE(settings.isSurface(MRI::Surface::COLOR_VERTEX));
        REQUIRE(hasOneOptionPerGroup(settings));

        tm.disableVertexColor();
        settings.setRenderCapabilityFrom(tm);

        REQUIRE(settings.isPoints(MRI::Points::COLOR_USER));
        REQUIRE(settings.isSurface(MRI::Surface::COLOR_USER));
        REQUIRE(settings.isWireframe(MRI::Wireframe::COLOR_USER));
        REQUIRE(settings.isWireframe(MRI::Wireframe::VISIBLE));
        REQUIRE(hasOneOptionPerGroup(settings));
    }

    SECTION("The options that are still possible do not change")
    {
        tm.addFace(0, 1, 2);
        tm.enableVertexColor();
        vcl::MeshRenderSettings settings(tm);
        settings.setSurface(MRI::Surface::VISIBLE, false);
        settings.setSurface(MRI::Surface::SPECULAR, false);
        settings.setSurface(MRI::Surface::SHADING_FLAT);
        settings.setSurface(MRI::Surface::COLOR_MESH);
        settings.setPoints(MRI::Points::SHAPE_CIRCLE);
        const vcl::MeshRenderInfo surfaceBefore = settings.drawMode();

        tm.disableVertexColor();
        tm.enableFaceColor();
        settings.setRenderCapabilityFrom(tm);

        REQUIRE(settings.drawMode().surface() == surfaceBefore.surface());
        REQUIRE(settings.isPoints(MRI::Points::SHAPE_CIRCLE));
        REQUIRE(hasOneOptionPerGroup(settings));
    }

    SECTION("A new primitive gets the default options")
    {
        vcl::MeshRenderSettings settings(tm);
        REQUIRE(!settings.canSurface(MRI::Surface::VISIBLE));

        tm.addFace(0, 1, 2);
        settings.setRenderCapabilityFrom(tm);

        REQUIRE(
            settings.drawMode().surface() ==
            vcl::MeshRenderSettings(tm).drawMode().surface());
        REQUIRE(hasOneOptionPerGroup(settings));
    }

    SECTION(
        "The settings read from a file, that have no capabilities, are kept")
    {
        tm.addFace(0, 1, 2);
        vcl::MeshRenderSettings saved(tm);
        saved.setSurface(MRI::Surface::VISIBLE, false);
        saved.setWireframe(MRI::Wireframe::VISIBLE, true);
        saved.setVisibility(false);
        const nlohmann::json j = saved;

        vcl::MeshRenderSettings settings = j.get<vcl::MeshRenderSettings>();
        settings.setRenderCapabilityFrom(tm);

        REQUIRE(settings == saved);
    }

    SECTION("An empty mesh that is filled is visible")
    {
        vcl::MeshRenderSettings settings((vcl::TriMesh()));
        REQUIRE(!settings.isVisible());

        settings.setRenderCapabilityFrom(tm);

        REQUIRE(settings.isVisible());
        REQUIRE(settings.isPoints(MRI::Points::VISIBLE));
    }
}

TEST_CASE(
    "The render settings without a mesh are not visible",
    "[mesh-render-settings]")
{
    // built on memory already used, to not depend on what it contains
    alignas(vcl::MeshRenderSettings) unsigned char
        memory[sizeof(vcl::MeshRenderSettings)];
    std::memset(memory, 1, sizeof(memory));
    auto* settings = new (memory) vcl::MeshRenderSettings;

    REQUIRE(!settings->isVisible());
    REQUIRE(!settings->canBeVisible());
    REQUIRE(*settings == vcl::MeshRenderSettings());

    vcl::TriMesh tm;
    tm.addVertices(3);
    settings->setRenderCapabilityFrom(tm);

    REQUIRE(settings->isVisible());
    REQUIRE(*settings == vcl::MeshRenderSettings(tm));
}
