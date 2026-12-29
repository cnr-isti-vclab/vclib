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

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>

std::istringstream objPolyCube()
{
    // string containing a cube in OBJ format

    std::string s =
        "# a comment\n"
        "v -0.500000 -0.500000 0.500000\n"
        "v 0.500000 -0.500000 0.500000\n"
        "v -0.500000 0.500000 0.500000\n"
        "v 0.500000 0.500000 0.500000\n"
        "v -0.500000 0.500000 -0.500000\n"
        "v 0.500000 0.500000 -0.500000\n"
        "v -0.500000 -0.500000 -0.500000\n"
        "v 0.500000 -0.500000 -0.500000\n"
        "# another comment\n"
        "f 1 2 4 3\n"
        "f 3 4 6 5\n"
        "f 5 6 8 7\n"
        "f 7 8 2 1\n"
        "f 2 8 6 4\n"
        "f 7 1 3 5\n"
        "l 1 5\n"
        "l 2 6\n"
        "l 3 7\n"
        "l 4 8\n";

    std::istringstream ss(s);
    return ss;
}

std::istringstream objTriCube()
{
    // string containing a triangulted cube in OBJ format

    std::string s =
        "v -0.500000 -0.500000 0.500000\n"
        "v 0.500000 -0.500000 0.500000\n"
        "v -0.500000 0.500000 0.500000\n"
        "v 0.500000 0.500000 0.500000\n"
        "v -0.500000 0.500000 -0.500000\n"
        "v 0.500000 0.500000 -0.500000\n"
        "v -0.500000 -0.500000 -0.500000\n"
        "v 0.500000 -0.500000 -0.500000\n"
        "f 1 2 4\n"
        "f 1 4 3\n"
        "f 3 4 6\n"
        "f 3 6 5\n"
        "f 5 6 8\n"
        "f 5 8 7\n"
        "f 7 8 2\n"
        "f 7 2 1\n"
        "f 2 8 6\n"
        "f 2 6 4\n"
        "f 7 1 3\n"
        "f 7 3 5\n"
        "l 1 5\n"
        "l 2 6\n"
        "l 3 7\n"
        "l 4 8\n";

    std::istringstream ss(s);
    return ss;
}

using Meshes   = std::tuple<vcl::TriMesh, vcl::PolyMesh, vcl::EdgeMesh>;
using Meshesf  = std::tuple<vcl::TriMeshf, vcl::PolyMeshf, vcl::EdgeMeshf>;
using Meshes64 = std::tuple<vcl::TriMesh64, vcl::PolyMesh64, vcl::EdgeMesh64>;
using Meshes64f =
    std::tuple<vcl::TriMesh64f, vcl::PolyMesh64f, vcl::EdgeMesh64f>;

// Test to load obj from a istringstream
TEMPLATE_TEST_CASE(
    "Load OBJ cube from istringstream",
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
        info.clear();

        TriMesh tm;
        auto    ss = objPolyCube();

        vcl::loadObj(tm, ss, {}, info);
        REQUIRE(tm.vertexCount() == 8);
        REQUIRE(tm.faceCount() == 12);

        REQUIRE(info.hasVertices());
        REQUIRE(info.hasFaces());
        REQUIRE(info.hasEdges());

        REQUIRE(info.isQuadMesh());
    }

    SECTION("TriMesh - TriCube")
    {
        info.clear();

        TriMesh tm;
        auto    ss = objTriCube();
        vcl::loadObj(tm, ss, {}, info);
        REQUIRE(tm.vertexCount() == 8);
        REQUIRE(tm.faceCount() == 12);

        REQUIRE(info.hasVertices());
        REQUIRE(info.hasFaces());
        REQUIRE(info.hasEdges());

        REQUIRE(info.isTriangleMesh());
    }

    SECTION("TriMesh - Wedge TextureDouble")
    {
        info.clear();

        TriMesh tm;
        vcl::loadObj(tm, VCLIB_EXAMPLE_MESHES_PATH "/TextureDouble.obj", info);
        REQUIRE(tm.vertexCount() == 8);
        REQUIRE(tm.faceCount() == 4);
        REQUIRE(tm.materialCount() == 2);
        REQUIRE(tm.isFaceMaterialIndexAvailable());
        REQUIRE(tm.isFaceWedgeTexCoordsAvailable());
        for (const auto& f : tm.faces()) {
            // first two faces have material index 0, the other two have index 1
            REQUIRE(f.materialIndex() == f.index() % 2);
        }

        REQUIRE(info.hasVertices());
        REQUIRE(info.hasFaces());
        REQUIRE(!info.hasEdges());

        REQUIRE(info.isTriangleMesh());

        REQUIRE(info.hasFaceWedgeTexCoords());
        REQUIRE(info.hasMaterials());
    }

    SECTION("PolyMesh - PolyCube")
    {
        info.clear();

        PolyMesh pm;
        auto     ss = objPolyCube();
        vcl::loadObj(pm, ss, {}, info);
        REQUIRE(pm.vertexCount() == 8);
        REQUIRE(pm.faceCount() == 6);

        REQUIRE(info.hasVertices());
        REQUIRE(info.hasFaces());
        REQUIRE(info.hasEdges());

        REQUIRE(info.isQuadMesh());
    }

    SECTION("PolyMesh - TriCube")
    {
        info.clear();

        PolyMesh pm;
        auto     ss = objTriCube();
        vcl::loadObj(pm, ss, {}, info);
        REQUIRE(pm.vertexCount() == 8);
        REQUIRE(pm.faceCount() == 12);

        REQUIRE(info.hasVertices());
        REQUIRE(info.hasFaces());
        REQUIRE(info.hasEdges());

        REQUIRE(info.isTriangleMesh());
    }

    SECTION("TriMesh - Rhombicosidodecahedron")
    {
        info.clear();

        TriMesh pm;
        vcl::loadObj(
            pm, VCLIB_EXAMPLE_MESHES_PATH "/rhombicosidodecahedron.obj", info);
        REQUIRE(pm.vertexCount() == 60);
        REQUIRE(pm.faceCount() == 116);

        REQUIRE(info.hasVertices());
        REQUIRE(info.hasFaces());
        REQUIRE(!info.hasEdges());

        REQUIRE(info.isPolygonMesh());
    }

    SECTION("PolyMesh - Rhombicosidodecahedron")
    {
        info.clear();

        PolyMesh pm;
        vcl::loadObj(
            pm, VCLIB_EXAMPLE_MESHES_PATH "/rhombicosidodecahedron.obj", info);
        REQUIRE(pm.vertexCount() == 60);
        REQUIRE(pm.faceCount() == 62);

        REQUIRE(info.hasVertices());
        REQUIRE(info.hasFaces());
        REQUIRE(!info.hasEdges());

        REQUIRE(info.isPolygonMesh());
    }

    SECTION("EdgeMesh - PolyCube")
    {
        info.clear();

        EdgeMesh em;
        auto     ss = objPolyCube();
        vcl::loadObj(em, ss, {}, info);
        REQUIRE(em.vertexCount() == 8);
        REQUIRE(em.edgeCount() == 4);

        REQUIRE(info.hasVertices());
        REQUIRE(info.hasFaces());
        REQUIRE(info.hasEdges());
    }

    SECTION("EdgeMesh - TriCube")
    {
        info.clear();

        EdgeMesh pm;
        auto     ss = objTriCube();
        vcl::loadObj(pm, ss, {}, info);
        REQUIRE(pm.vertexCount() == 8);
        REQUIRE(pm.edgeCount() == 4);

        REQUIRE(info.hasVertices());
        REQUIRE(info.hasFaces());
        REQUIRE(info.hasEdges());
    }

    SECTION("Face 0 without usemtl followed by usemtl")
    {
        info.clear();
        TriMesh     tm;
        std::string objStr =
            "v 0 0 0\nv 1 0 0\nv 0 1 0\n"
            "v 0 0 1\nv 1 0 1\nv 0 1 1\n"
            "f 1 2 3\n"
            "usemtl mat1\n"
            "f 4 5 6\n";
        std::string mtlStr =
            "newmtl mat1\n"
            "Kd 1.0 0.5 0.2\n";
        std::istringstream         objStream(objStr);
        std::istringstream         mtlStream(mtlStr);
        std::vector<std::istream*> mtlStreams = {&mtlStream};
        vcl::loadObj(tm, objStream, mtlStreams, info);
        REQUIRE(tm.vertexCount() == 6);
        REQUIRE(tm.faceCount() == 2);
        REQUIRE(tm.isFaceMaterialIndexAvailable());
        REQUIRE(tm.face(0).materialIndex() == vcl::USHORT_NULL);
        REQUIRE(tm.face(1).materialIndex() == 0);
    }
}

TEST_CASE("OBJ materials defined in several material files", "[io][obj]")
{
    const std::string objStr =
        "v 0 0 0\nv 1 0 0\nv 0 1 0\n"
        "usemtl mat1\n"
        "f 1 2 3\n"
        "usemtl mat2\n"
        "f 3 2 1\n";
    const std::string mtl1 = "newmtl mat1\nKd 1 0 0\n";
    const std::string mtl2 = "newmtl mat2\nKd 0 1 0\n";

    vcl::TriMesh  tm;
    vcl::MeshInfo info;

    auto load = [&](const std::vector<std::string>& mtls) {
        std::istringstream              objStream(objStr);
        std::vector<std::istringstream> streams;
        std::vector<std::istream*>      mtlStreams;
        for (const std::string& mtl : mtls)
            streams.emplace_back(mtl);
        for (std::istringstream& stream : streams)
            mtlStreams.push_back(&stream);
        vcl::loadObj(tm, objStream, mtlStreams, info);
    };

    SECTION("Different materials")
    {
        load({mtl1, mtl2});
        REQUIRE(tm.materialCount() == 2);
        REQUIRE(tm.face(0).materialIndex() == 0);
        REQUIRE(tm.face(1).materialIndex() == 1);
    }

    SECTION("The same file twice")
    {
        load({mtl1 + mtl2, mtl1 + mtl2});
        REQUIRE(tm.materialCount() == 2);
        REQUIRE(tm.face(0).materialIndex() == 0);
        REQUIRE(tm.face(1).materialIndex() == 1);
    }

    SECTION("A material defined again with other values")
    {
        // the last definition is used
        load({mtl1 + mtl2, "newmtl mat1\nKd 0 0 1\n"});
        REQUIRE(tm.materialCount() == 3);
        REQUIRE(tm.face(0).materialIndex() == 2);
        REQUIRE(tm.material(2).baseColor() == vcl::Color(0, 0, 255));
        REQUIRE(tm.face(1).materialIndex() == 1);
    }

    SECTION("A mtllib with the name of the obj file")
    {
        // the material file with the name of the obj file is always loaded
        const std::string name =
            VCLIB_CORE_RESULTS_PATH "/006-obj-same-name-material";
        std::ofstream(name + ".mtl") << mtl1 << mtl2;
        std::ofstream(name + ".obj")
            << "mtllib 006-obj-same-name-material.mtl\n"
            << objStr;

        vcl::loadObj(tm, name + ".obj", info);
        REQUIRE(tm.materialCount() == 2);
        REQUIRE(tm.face(0).materialIndex() == 0);
        REQUIRE(tm.face(1).materialIndex() == 1);
    }
}

TEST_CASE("OBJ textures of a material file in another folder", "[io][obj]")
{
    namespace fs = std::filesystem;

    const fs::path dir = VCLIB_CORE_RESULTS_PATH "/006-obj-mtl-folder";
    fs::create_directories(dir / "sub");

    const std::string mtl = "newmtl mat1\nmap_Kd tex.png\nmap_Ke " +
                            (dir / "abs.png").generic_string() + "\n";
    std::ofstream(dir / "same.mtl") << mtl;
    std::ofstream(dir / "sub" / "other.mtl") << mtl;

    auto load = [&](const std::string& mtllib) {
        std::ofstream(dir / "mesh.obj")
            << "mtllib " << mtllib
            << "\nv 0 0 0\nv 1 0 0\nv 0 1 0\nusemtl mat1\nf 1 2 3\n";

        vcl::TriMesh  tm;
        vcl::MeshInfo info;
        vcl::loadObj(tm, (dir / "mesh.obj").string(), info);
        REQUIRE(tm.materialCount() == 1);
        // absolute paths are never changed
        REQUIRE(
            tm.material(0)
                .textureDescriptor(vcl::Material::TextureType::EMISSIVE)
                .path() == (dir / "abs.png").generic_string());
        return tm.material(0).baseColorTextureDescriptor().path();
    };

    // the paths in the mesh are relative to the folder of the obj file
    REQUIRE(load("same.mtl") == "tex.png");
    REQUIRE(load("./same.mtl") == "tex.png");
    REQUIRE(load("sub/other.mtl") == "sub/tex.png");
    REQUIRE(
        load((dir / "sub" / "other.mtl").generic_string()) ==
        (dir / "sub" / "tex.png").generic_string());
}

TEST_CASE("Save OBJ materials with the same name", "[io][obj]")
{
    vcl::TriMesh tm;
    tm.addVertices(
        vcl::Point3d(0, 0, 0), vcl::Point3d(1, 0, 0), vcl::Point3d(0, 1, 0));
    tm.enableFaceMaterialIndex();

    const std::vector<std::string> names = {"mat", "mat", "mat_1", "", "mat"};
    for (vcl::uint i = 0; i < names.size(); ++i) {
        vcl::Material mat;
        mat.name()      = names[i];
        mat.baseColor() = vcl::Color(i * 50, 0, 0);
        tm.pushMaterial(mat);
        tm.addFace(0, 1, 2);
        tm.face(i).materialIndex() = i;
    }

    const std::string filename =
        VCLIB_CORE_RESULTS_PATH "/006-obj-same-material-names.obj";
    vcl::saveMesh(tm, filename);

    vcl::TriMesh  loaded;
    vcl::MeshInfo info;
    vcl::loadObj(loaded, filename, info);
    REQUIRE(loaded.materialCount() == names.size());
    for (vcl::uint i = 0; i < names.size(); ++i) {
        const vcl::Material& mat =
            loaded.material(loaded.face(i).materialIndex());
        // the colors are saved as floats
        REQUIRE(std::abs(int(mat.baseColor().red()) - int(i * 50)) <= 1);
    }
    REQUIRE(loaded.material(loaded.face(0).materialIndex()).name() == "mat");
}

TEST_CASE("OBJ names with spaces", "[io][obj]")
{
    namespace fs = std::filesystem;

    const fs::path dir = VCLIB_CORE_RESULTS_PATH "/006-obj-spaces";
    fs::create_directories(dir);
    std::ofstream(dir / "my mat.mtl")
        << "newmtl wood light\nmap_Kd -s 1 1 1 light wood.png\n"
        << "newmtl wood dark\nmap_Kd dark wood.png\nmap_Ke glow map.png\n";
    std::ofstream(dir / "a.mtl") << "newmtl wood light\nmap_Kd a.png\n";
    std::ofstream(dir / "b.mtl") << "newmtl wood dark\nmap_Kd b.png\n";

    vcl::TriMesh  tm;
    vcl::MeshInfo info;

    auto load = [&](const std::string& mtllib) {
        std::ofstream(dir / "mesh.obj")
            << "mtllib " << mtllib << "\nv 0 0 0\nv 1 0 0\nv 0 1 0\n"
            << "usemtl wood light\nf 1 2 3\nusemtl wood dark\nf 3 2 1\n";
        vcl::loadObj(tm, (dir / "mesh.obj").string(), info);
    };

    auto requireFaceMaterial = [&](vcl::uint          face,
                                   const std::string& name,
                                   const std::string& texture) {
        const vcl::Material& mat = tm.material(tm.face(face).materialIndex());
        REQUIRE(mat.name() == name);
        REQUIRE(mat.baseColorTextureDescriptor().path() == texture);
    };

    SECTION("One material file")
    {
        load("my mat.mtl");
        REQUIRE(tm.materialCount() == 2);
        requireFaceMaterial(0, "wood light", "light wood.png");
        requireFaceMaterial(1, "wood dark", "dark wood.png");
        REQUIRE(
            tm.material(tm.face(1).materialIndex())
                .textureDescriptor(vcl::Material::TextureType::EMISSIVE)
                .path() == "glow map.png");
    }

    SECTION("Several material files in a mtllib")
    {
        load("a.mtl b.mtl");
        REQUIRE(tm.materialCount() == 2);
        requireFaceMaterial(0, "wood light", "a.png");
        requireFaceMaterial(1, "wood dark", "b.png");
    }
}

TEST_CASE("OBJ texture options", "[io][obj]")
{
    // the name of the texture after the options of a map_Kd
    auto textureName = [](const std::string& map) {
        std::istringstream obj("v 0 0 0\n");
        std::istringstream mtl("newmtl mat\nmap_Kd " + map + "\n");

        vcl::TriMesh  tm;
        vcl::MeshInfo info;
        vcl::loadObj(tm, obj, {&mtl}, info);
        REQUIRE(tm.materialCount() == 1);
        return tm.material(0).baseColorTextureDescriptor().path();
    };

    REQUIRE(textureName("tex.png") == "tex.png");
    // options with one value, also when they are not known
    REQUIRE(textureName("-bm 0.5 tex.png") == "tex.png");
    REQUIRE(textureName("-imfchan r -clamp on tex.png") == "tex.png");
    REQUIRE(textureName("-unknown 1 tex.png") == "tex.png");
    // two values
    REQUIRE(textureName("-mm 0 1 tex.png") == "tex.png");
    // from one to three values
    REQUIRE(textureName("-s 2 tex.png") == "tex.png");
    REQUIRE(textureName("-s 2 2 tex.png") == "tex.png");
    REQUIRE(
        textureName("-o -0.5 -.5 1e-3 -t 0 0 0 my tex.png") == "my tex.png");
    // no name
    REQUIRE(textureName("").empty());
    REQUIRE(textureName("-bm").empty());
}

TEST_CASE("OBJ comments at the end of the lines", "[io][obj]")
{
    vcl::PolyMesh pm;

    auto load = [&](const std::string& mtl, const std::string& obj) {
        std::istringstream mtlStream(mtl);
        std::istringstream objStream(obj);
        vcl::MeshInfo      info;
        vcl::loadObj(pm, objStream, {&mtlStream}, info);
    };

    // name of the material of a face, empty if it has none
    auto materialName = [&](vcl::uint face) -> std::string {
        if (!pm.isFaceMaterialIndexAvailable())
            return "";
        const vcl::uint id = pm.face(face).materialIndex();
        return id < pm.materialCount() ? pm.material(id).name() : "";
    };

    const std::string vertices = "v 0 0 0\nv 1 0 0\nv 0 1 0\n";

    // the names are the whole rest of the line, also with a #
    SECTION("Names of the materials")
    {
        load(
            "newmtl Material #25\nnewmtl Material # 26\n",
            vertices + "usemtl Material #25\nf 1 2 3\n" +
                "usemtl Material # 26\nf 1 2 3\n");
        REQUIRE(pm.materialCount() == 2);
        CHECK(materialName(0) == "Material #25");
        CHECK(materialName(1) == "Material # 26");
    }

    SECTION("Names of the textures")
    {
        load("newmtl red\nmap_Kd my tex # 1.png\n", vertices);
        REQUIRE(pm.materialCount() == 1);
        CHECK(
            pm.material(0).baseColorTextureDescriptor().path() ==
            "my tex # 1.png");
    }

    SECTION("Vertices")
    {
        // as many words as the values of a vertex with a color
        load(
            "",
            "v 1 2 3 #a longer comment\n"
            "v 1 2 3 # a longer comment\n"
            "v 1 2 3#a longer comment\n");
        REQUIRE(pm.vertexCount() == 3);
        for (const auto& v : pm.vertices())
            CHECK(v.position() == vcl::Point3d(1, 2, 3));
        CHECK_FALSE(pm.isVertexColorAvailable());
    }

    SECTION("Faces")
    {
        load(
            "",
            vertices + "f 1 2 3 # a comment\n" + "f 1 2 3 #a comment\n" +
                "f 1 2 3#a comment\n");
        REQUIRE(pm.faceCount() == 3);
        for (const auto& f : pm.faces())
            CHECK(f.vertexCount() == 3);
    }
}

TEST_CASE("ObjMaterial serialization with map_Ke", "[io][obj]")
{
    vcl::detail::ObjMaterial mat;
    mat.matName = "test_material";
    mat.map_Ke  = "emissive.png";
    std::ostringstream ss;
    ss << mat;
    std::string s = ss.str();
    REQUIRE(s.find("map_Ke emissive.png") != std::string::npos);

    vcl::detail::ObjMaterial matEmpty;
    matEmpty.matName = "test_empty";
    std::ostringstream ssEmpty;
    ssEmpty << matEmpty;
    std::string sEmpty = ssEmpty.str();
    REQUIRE(sEmpty.find("map_Ke") == std::string::npos);
}
