// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include <vclib/io.h>
#include <vclib/meshes.h>

#include <catch2/catch_template_test_macros.hpp>
#include <catch2/catch_test_macros.hpp>

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

std::istringstream plyPolyCube()
{
    // string containing a cube in PLY format

    std::string s =
        "ply\n"
        "format ascii 1.0\n"
        "comment Created by VCLib\n"
        "element vertex 8\n"
        "property float x\n"
        "property float y\n"
        "property float z\n"
        "element face 6\n"
        "property list uchar int vertex_indices\n"
        "element edge 4\n"
        "property int vertex1\n"
        "property int vertex2\n"
        "end_header\n"
        "-0.500000 -0.500000 0.500000\n"
        "0.500000 -0.500000 0.500000\n"
        "-0.500000 0.500000 0.500000\n"
        "0.500000 0.500000 0.500000\n"
        "-0.500000 0.500000 -0.500000\n"
        "0.500000 0.500000 -0.500000\n"
        "-0.500000 -0.500000 -0.500000\n"
        "0.500000 -0.500000 -0.500000\n"
        "4 0 1 3 2\n"
        "4 2 3 5 4\n"
        "4 4 5 7 6\n"
        "4 6 7 1 0\n"
        "4 1 7 5 3\n"
        "4 6 0 2 4\n"
        "0 4\n"
        "1 5\n"
        "2 6\n"
        "3 7\n";

    std::istringstream ss(s);
    return ss;
}

std::istringstream plyPolyWithWedgeTexCoords()
{
    std::string s =
        "ply\n"
        "format ascii 1.0\n"
        "element vertex 4\n"
        "property float x\n"
        "property float y\n"
        "property float z\n"
        "element face 1\n"
        "property list uchar int vertex_indices\n"
        "property list uchar float texcoord\n"
        "end_header\n"
        "0.0 0.0 0.0\n"
        "1.0 0.0 0.0\n"
        "1.0 1.0 0.0\n"
        "0.0 1.0 0.0\n"
        "4 0 1 2 3 8 0.0 0.0 1.0 0.0 1.0 1.0 0.0 1.0\n";
    return std::istringstream(s);
}

std::istringstream plyEdgeWithProperties()
{
    std::string s =
        "ply\n"
        "format ascii 1.0\n"
        "element vertex 2\n"
        "property float x\n"
        "property float y\n"
        "property float z\n"
        "element edge 1\n"
        "property int vertex1\n"
        "property int vertex2\n"
        "property float nx\n"
        "property float ny\n"
        "property float nz\n"
        "property uchar red\n"
        "property uchar green\n"
        "property uchar blue\n"
        "property float quality\n"
        "end_header\n"
        "0.0 0.0 0.0\n"
        "1.0 0.0 0.0\n"
        "0 1 0.0 1.0 0.0 255 128 64 42.5\n";
    return std::istringstream(s);
}

std::istringstream plyTriCube()
{
    // string containing a triangulted cube in PLY format

    std::string s =
        "ply\n"
        "format ascii 1.0\n"
        "comment Created by VCLib\n"
        "element vertex 8\n"
        "property float x\n"
        "property float y\n"
        "property float z\n"
        "element face 12\n"
        "property list uchar int vertex_indices\n"
        "element edge 4\n"
        "property int vertex1\n"
        "property int vertex2\n"
        "end_header\n"
        "-0.500000 -0.500000 0.500000\n"
        "0.500000 -0.500000 0.500000\n"
        "-0.500000 0.500000 0.500000\n"
        "0.500000 0.500000 0.500000\n"
        "-0.500000 0.500000 -0.500000\n"
        "0.500000 0.500000 -0.500000\n"
        "-0.500000 -0.500000 -0.500000\n"
        "0.500000 -0.500000 -0.500000\n"
        "3 0 1 2\n"
        "3 1 3 2\n"
        "3 2 3 4\n"
        "3 3 5 4\n"
        "3 4 5 6\n"
        "3 5 7 6\n"
        "3 6 7 0\n"
        "3 7 1 0\n"
        "3 1 7 3\n"
        "3 7 5 3\n"
        "3 5 7 6\n"
        "3 7 5 4\n"
        "0 4\n"
        "1 5\n"
        "2 6\n"
        "3 7\n";

    std::istringstream ss(s);
    return ss;
}

using Meshes   = std::tuple<vcl::TriMesh, vcl::PolyMesh, vcl::EdgeMesh>;
using Meshesf  = std::tuple<vcl::TriMeshf, vcl::PolyMeshf, vcl::EdgeMeshf>;
using Meshes64 = std::tuple<vcl::TriMesh64, vcl::PolyMesh64, vcl::EdgeMesh64>;
using Meshes64f =
    std::tuple<vcl::TriMesh64f, vcl::PolyMesh64f, vcl::EdgeMesh64f>;

// Test to load ply from a istringstream
TEMPLATE_TEST_CASE(
    "Load PLY cube from istringstream",
    "",
    Meshes,
    Meshesf,
    Meshes64,
    Meshes64f)
{
    using TriMesh  = std::tuple_element_t<0, TestType>;
    using PolyMesh = std::tuple_element_t<1, TestType>;
    using EdgeMesh = std::tuple_element_t<2, TestType>;

    vcl::MeshInfo info;

    SECTION("TriMesh - PolyCube")
    {
        TriMesh tm;
        auto    ss = plyPolyCube();
        vcl::loadPly(tm, ss, info);
        REQUIRE(tm.vertexCount() == 8);
        REQUIRE(tm.faceCount() == 12);
    }

    SECTION("TriMesh - TriCube")
    {
        TriMesh tm;
        auto    ss = plyTriCube();
        vcl::loadPly(tm, ss, info);
        REQUIRE(tm.vertexCount() == 8);
        REQUIRE(tm.faceCount() == 12);
    }

    SECTION("TriMesh - VertTextureDouble")
    {
        TriMesh tm;
        vcl::loadPly(
            tm, VCLIB_EXAMPLE_MESHES_PATH "/VertTextureDouble.ply", info);
        REQUIRE(tm.vertexCount() == 8);
        REQUIRE(tm.faceCount() == 4);
        REQUIRE(tm.materialCount() == 2);
        REQUIRE(tm.isVertexTexCoordAvailable());
        REQUIRE(tm.isVertexMaterialIndexAvailable());
        for (const auto& v : tm.vertices()) {
            // first four vertices have index 0, the other four have index 1
            REQUIRE(v.materialIndex() == v.index() / 4);
        }
    }

    SECTION("TriMesh - Wedge TextureDouble")
    {
        TriMesh tm;
        vcl::loadPly(tm, VCLIB_EXAMPLE_MESHES_PATH "/TextureDouble.ply", info);
        REQUIRE(tm.vertexCount() == 8);
        REQUIRE(tm.faceCount() == 4);
        REQUIRE(tm.materialCount() == 2);
        REQUIRE(tm.isFaceMaterialIndexAvailable());
        REQUIRE(tm.isFaceWedgeTexCoordsAvailable());
        for (const auto& f : tm.faces()) {
            // first two faces have material index 0, the other two have index 1
            REQUIRE(f.materialIndex() == f.index() / 2);
        }
    }

    SECTION("PolyMesh - PolyCube")
    {
        PolyMesh pm;
        auto     ss = plyPolyCube();
        vcl::loadPly(pm, ss, info);
        REQUIRE(pm.vertexCount() == 8);
        REQUIRE(pm.faceCount() == 6);
    }

    SECTION("PolyMesh - TriCube")
    {
        PolyMesh pm;
        auto     ss = plyTriCube();
        vcl::loadPly(pm, ss, info);
        REQUIRE(pm.vertexCount() == 8);
        REQUIRE(pm.faceCount() == 12);
    }

    SECTION("EdgeMesh - PolyCube")
    {
        EdgeMesh em;
        auto     ss = plyPolyCube();
        vcl::loadPly(em, ss, info);
        REQUIRE(em.vertexCount() == 8);
        REQUIRE(em.edgeCount() == 4);
    }

    SECTION("EdgeMesh - TriCube")
    {
        EdgeMesh pm;
        auto     ss = plyTriCube();
        vcl::loadPly(pm, ss, info);
        REQUIRE(pm.vertexCount() == 8);
        REQUIRE(pm.edgeCount() == 4);
    }

    SECTION("TriMesh - PolyWithWedgeTexCoords (split face with wedge UV)")
    {
        TriMesh tm;
        auto    ss = plyPolyWithWedgeTexCoords();
        vcl::loadPly(tm, ss, info);
        REQUIRE(tm.vertexCount() == 4);
        REQUIRE(tm.faceCount() == 2);
        REQUIRE(tm.isFaceWedgeTexCoordsAvailable());
        // Verify texcoords for both generated triangles match polygon vertices
        for (vcl::uint ff = 0; ff < tm.faceCount(); ++ff) {
            for (vcl::uint i = 0; i < 3; ++i) {
                vcl::uint vid       = tm.face(ff).vertexIndex(i);
                float     expectedU = (vid == 1 || vid == 2) ? 1.0f : 0.0f;
                float     expectedV = (vid >= 2) ? 1.0f : 0.0f;
                REQUIRE(tm.face(ff).wedge(i).texCoord().u() == expectedU);
                REQUIRE(tm.face(ff).wedge(i).texCoord().v() == expectedV);
            }
        }
    }

    SECTION("EdgeMesh - Edge with Normal, Color, Quality")
    {
        EdgeMesh em;
        auto     ss = plyEdgeWithProperties();
        vcl::loadPly(em, ss, info);
        REQUIRE(em.vertexCount() == 2);
        REQUIRE(em.edgeCount() == 1);
        REQUIRE(em.isEdgeNormalAvailable());
        REQUIRE(em.isEdgeColorAvailable());
        REQUIRE(em.isEdgeQualityAvailable());
        REQUIRE(em.edge(0).normal().y() == 1.0);
        REQUIRE(em.edge(0).color().red() == 255);
        REQUIRE(em.edge(0).color().green() == 128);
        REQUIRE(em.edge(0).color().blue() == 64);
        REQUIRE(em.edge(0).quality() == 42.5);
    }
}

TEST_CASE("PLY texture file name with spaces", "[io][ply]")
{
    std::istringstream ss(
        "ply\n"
        "format ascii 1.0\n"
        "comment TextureFile my texture.png\n"
        "element vertex 1\n"
        "property float x\n"
        "property float y\n"
        "property float z\n"
        "end_header\n"
        "0 0 0\n");

    vcl::TriMesh  tm;
    vcl::MeshInfo info;
    vcl::loadPly(tm, ss, info);
    REQUIRE(tm.materialCount() == 1);
    REQUIRE(
        tm.material(0).baseColorTextureDescriptor().path() == "my texture.png");
}

TEST_CASE(
    "Save PLY with appended absolute textures and embedded textures",
    "[io][ply]")
{
    namespace fs = std::filesystem;

    auto makeSolidImage = [](vcl::Color c) {
        std::vector<std::uint32_t> pixels(16, c.abgr());
        return vcl::Image(pixels.data(), 4, 4);
    };

    struct TempDirGuard
    {
        fs::path path;

        explicit TempDirGuard(fs::path p) : path(std::move(p))
        {
            fs::remove_all(path);
            fs::create_directories(path);
        }

        ~TempDirGuard()
        {
            std::error_code ec;
            fs::remove_all(path, ec);
        }
    };

    TempDirGuard rootGuard(
        fs::temp_directory_path() / "vclib_test_ply_save_textures");
    const fs::path& root = rootGuard.path;
    const fs::path  dirA = root / "dirA";
    const fs::path  dirB = root / "dirB";
    const fs::path  out  = root / "out";
    fs::create_directories(dirA);
    fs::create_directories(dirB);
    fs::create_directories(out);

    const vcl::Image imgA = makeSolidImage(vcl::Color(255, 0, 0, 255));
    const vcl::Image imgB = makeSolidImage(vcl::Color(0, 255, 0, 255));
    const vcl::Image imgC = makeSolidImage(vcl::Color(0, 0, 255, 255));

    SECTION("Appending from another folder does not overwrite source textures")
    {
        auto writeSimplePly = [&](const fs::path& dir, const vcl::Image& img) {
            vcl::TriMesh m;
            m.addVertices(
                vcl::Point3d(0, 0, 0),
                vcl::Point3d(1, 0, 0),
                vcl::Point3d(0, 1, 0));
            m.enableFaceMaterialIndex();
            vcl::Material mat;
            mat.name()                              = "mat";
            mat.baseColorTextureDescriptor().path() = "tex.bmp";
            m.pushMaterial(mat);
            m.pushTextureImage("tex.bmp", img);
            m.addFace(0, 1, 2);
            m.face(0).materialIndex() = 0;

            vcl::SaveSettings s;
            s.saveTextureImages = true;
            vcl::saveMesh(m, (dir / "mesh.ply").string(), s);
        };

        writeSimplePly(dirA, imgA);
        writeSimplePly(dirB, imgB);

        auto mA = vcl::loadMesh<vcl::TriMesh>((dirA / "mesh.ply").string());
        auto mB = vcl::loadMesh<vcl::TriMesh>((dirB / "mesh.ply").string());
        mA.append(mB);

        REQUIRE(mA.materialCount() == 2);
        const std::string absPathB =
            mA.material(1).baseColorTextureDescriptor().path();
        REQUIRE(fs::path(absPathB).is_absolute());

        if (vcl::loadImageFormats().contains(vcl::FileFormat("bmp"))) {
            vcl::loadTextureImages(mA);
        }
        else {
            mA.pushTextureImage("tex.bmp", imgA);
        }
        mA.pushTextureImage(absPathB, imgC);

        auto readFileBytes = [](const fs::path& p) {
            std::ifstream ifs(p, std::ios::binary);
            return std::string(
                std::istreambuf_iterator<char>(ifs),
                std::istreambuf_iterator<char>());
        };

        const std::string origBytesB = readFileBytes(dirB / "tex.bmp");

        vcl::SaveSettings settings;
        settings.binary            = false;
        settings.saveTextureImages = true;
        const std::string outPly   = (out / "merged.ply").string();
        REQUIRE_NOTHROW(vcl::saveMesh(mA, outPly, settings));

        // dirB/tex.bmp must be untouched
        REQUIRE(readFileBytes(dirB / "tex.bmp") == origBytesB);

        REQUIRE(fs::exists(out / "tex.bmp"));
        REQUIRE(fs::exists(out / "tex_1.bmp"));

        // Verify header comments also use relative paths (no absolute path)
        const std::string plyText = readFileBytes(outPly);
        REQUIRE(
            plyText.find("comment TextureFile tex.bmp") != std::string::npos);
        REQUIRE(
            plyText.find("comment TextureFile tex_1.bmp") != std::string::npos);
        REQUIRE(plyText.find(absPathB) == std::string::npos);

        vcl::LoadSettings loadAll;
        loadAll.loadTextureImages = vcl::LoadSettings::TextureLoadingMode::ALL;
        auto reloaded = vcl::loadMesh<vcl::TriMesh>(outPly, loadAll);
        REQUIRE(reloaded.materialCount() == 2);
        const std::string p0 =
            reloaded.material(0).baseColorTextureDescriptor().path();
        const std::string p1 =
            reloaded.material(1).baseColorTextureDescriptor().path();
        REQUIRE(p0 == "tex.bmp");
        REQUIRE(p1 == "tex_1.bmp");
        if (vcl::loadImageFormats().contains(vcl::FileFormat("bmp"))) {
            REQUIRE(reloaded.textureImage(p0).isAlmostEqual(imgA, 0, 0.0f));
            REQUIRE(reloaded.textureImage(p1).isAlmostEqual(imgC, 0, 0.0f));
        }
    }

    SECTION("Embedded textures save cleanly in PLY")
    {
        vcl::TriMesh tm;
        tm.addVertices(
            vcl::Point3d(0, 0, 0),
            vcl::Point3d(1, 0, 0),
            vcl::Point3d(0, 1, 0));
        tm.enableFaceMaterialIndex();
        const std::string embKey =
            std::string(vcl::TextureDescriptor::EMBEDDED_PREFIX) + "texture_0";
        vcl::Material mat;
        mat.name()                              = "emb_mat";
        mat.baseColorTextureDescriptor().path() = embKey;
        tm.pushMaterial(mat);
        tm.pushTextureImage(embKey, imgA);
        tm.addFace(0, 1, 2);
        tm.face(0).materialIndex() = 0;

        // With saveTextureImages = true: extracts image without throwing
        {
            vcl::SaveSettings settings;
            settings.binary            = true;
            settings.saveTextureImages = true;
            const std::string outPly   = (out / "embedded.ply").string();
            REQUIRE_NOTHROW(vcl::saveMesh(tm, outPly, settings));

            vcl::LoadSettings loadAll;
            loadAll.loadTextureImages =
                vcl::LoadSettings::TextureLoadingMode::ALL;
            auto reloaded = vcl::loadMesh<vcl::TriMesh>(outPly, loadAll);
            REQUIRE(reloaded.materialCount() == 1);
            const auto& td = reloaded.material(0).baseColorTextureDescriptor();
            REQUIRE_FALSE(td.isNull());
            REQUIRE_FALSE(td.embedded());
            REQUIRE(fs::exists(out / td.path()));
            if (vcl::loadImageFormats().contains(
                    vcl::FileInfo::fileFormat(td.path()))) {
                REQUIRE(reloaded.textureImage(td.path()).isAlmostEqual(
                    imgA, 0, 0.0f));
            }
        }

        // With saveTextureImages = false: skips embedded path
        {
            vcl::SaveSettings settings;
            settings.binary            = false;
            settings.saveTextureImages = false;
            const std::string outPly   = (out / "embedded_no_img.ply").string();
            REQUIRE_NOTHROW(vcl::saveMesh(tm, outPly, settings));

            auto reloaded = vcl::loadMesh<vcl::TriMesh>(outPly);
            REQUIRE(reloaded.materialCount() == 1);
            REQUIRE(reloaded.material(0).baseColorTextureDescriptor().isNull());
        }
    }
}
