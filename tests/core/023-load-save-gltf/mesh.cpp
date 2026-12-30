// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include "common.h"

#include <vclib/io.h>
#include <vclib/meshes.h>

#include <catch2/catch_approx.hpp>
#include <catch2/catch_template_test_macros.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <numbers>
#include <set>
#include <string>
#include <vector>

namespace {

template<typename MeshType>
const vcl::Material* findMaterialByName(
    const MeshType&    mesh,
    const std::string& name)
{
    for (const auto& mat : mesh.materials()) {
        if (mat.name() == name) {
            return &mat;
        }
    }
    return nullptr;
}

} // namespace

using Meshes    = std::tuple<vcl::TriMesh, vcl::PolyMesh>;
using Meshesf   = std::tuple<vcl::TriMeshf, vcl::PolyMeshf>;
using Meshes64  = std::tuple<vcl::TriMesh64, vcl::PolyMesh64>;
using Meshes64f = std::tuple<vcl::TriMesh64f, vcl::PolyMesh64f>;

// Test to load obj from a istringstream
TEMPLATE_TEST_CASE("Load gltf", "", Meshes, Meshesf, Meshes64, Meshes64f)
{
    using TriMesh  = std::tuple_element_t<0, TestType>;
    using PolyMesh = std::tuple_element_t<1, TestType>;

    vcl::MeshInfo info;

    SECTION("Load Duck.gltf")
    {
        info.clear();

        TriMesh tm;

        vcl::loadGltf(
            tm, VCLIB_EXAMPLE_MESHES_PATH "/gltf/Duck/Duck.gltf", info);
        REQUIRE(tm.vertexCount() == 2399);
        REQUIRE(tm.faceCount() == 4212);

        REQUIRE(info.hasVertices());
        REQUIRE(info.hasFaces());
        REQUIRE(!info.hasEdges());
    }

    SECTION("Load and Save CompareEmissiveStrength.gltf")
    {
        std::vector<TriMesh>       meshes;
        std::vector<vcl::MeshInfo> infos;

        vcl::loadGltf(
            meshes,
            VCLIB_EXAMPLE_MESHES_PATH
            "/gltf/CompareEmissiveStrength/CompareEmissiveStrength.gltf",
            infos);

        REQUIRE(meshes.size() == 2);
        REQUIRE(meshes[0].materials().size() == 1);
        REQUIRE(meshes[0].material(0).emissiveStrength() == 1.0f);
        REQUIRE(meshes[1].materials().size() == 1);
        REQUIRE(meshes[1].material(0).emissiveStrength() == 3.0f);

        // Test saving as .gltf (ASCII JSON)
        {
            std::string       tmpFile = "temp_emissive_strength.gltf";
            vcl::SaveSettings settings;
            settings.binary = false;
            vcl::saveGltf(meshes, tmpFile, settings);

            std::vector<TriMesh>       reloadedMeshes;
            std::vector<vcl::MeshInfo> reloadedInfos;
            vcl::loadGltf(reloadedMeshes, tmpFile, reloadedInfos);

            std::filesystem::remove(tmpFile);
            std::filesystem::remove("temp_emissive_strength.bin");

            REQUIRE(reloadedMeshes.size() == 2);
            REQUIRE(reloadedMeshes[0].materials().size() == 1);
            REQUIRE(reloadedMeshes[0].material(0).emissiveStrength() == 1.0f);
            REQUIRE(reloadedMeshes[1].materials().size() == 1);
            REQUIRE(reloadedMeshes[1].material(0).emissiveStrength() == 3.0f);
        }

        // Test saving as .glb (binary)
        {
            std::string tmpFile = "temp_emissive_strength.glb";
            vcl::saveGltf(meshes, tmpFile);

            std::vector<TriMesh>       reloadedMeshes;
            std::vector<vcl::MeshInfo> reloadedInfos;
            vcl::loadGltf(reloadedMeshes, tmpFile, reloadedInfos);

            std::filesystem::remove(tmpFile);

            REQUIRE(reloadedMeshes.size() == 2);
            REQUIRE(reloadedMeshes[0].materials().size() == 1);
            REQUIRE(reloadedMeshes[0].material(0).emissiveStrength() == 1.0f);
            REQUIRE(reloadedMeshes[1].materials().size() == 1);
            REQUIRE(reloadedMeshes[1].material(0).emissiveStrength() == 3.0f);
        }
    }
}

TEST_CASE("Non-indexed glTF primitive loading on PolyMesh", "[io][gltf]")
{
    vcl::PolyMesh pm;
    // Add 9 vertices: vertices 0..2 from a first primitive, vertices 3..8 from
    // a second non-indexed primitive
    pm.addVertices(9);
    bool ok = vcl::detail::populateGltfTriangles<vcl::PolyMesh, vcl::uint>(
        pm, 3, nullptr, 0);
    REQUIRE(ok);
    REQUIRE(pm.faceCount() == 2);
    REQUIRE(pm.face(0).vertexCount() == 3);
    REQUIRE(pm.face(1).vertexCount() == 3);
    REQUIRE(pm.face(0).vertexIndex(0) == 3);
    REQUIRE(pm.face(0).vertexIndex(1) == 4);
    REQUIRE(pm.face(0).vertexIndex(2) == 5);
    REQUIRE(pm.face(1).vertexIndex(0) == 6);
    REQUIRE(pm.face(1).vertexIndex(1) == 7);
    REQUIRE(pm.face(1).vertexIndex(2) == 8);
}

TEST_CASE("glTF PBR extensions loading", "[io][gltf]")
{
    vcl::LoadSettings loadSettings;
    loadSettings.loadTextureImages = vcl::LoadSettings::TextureLoadingMode::ALL;

    SECTION("ClearcoatWicker.gltf (KHR_materials_clearcoat and sampler)")
    {
        auto mesh = vcl::loadMesh<vcl::TriMesh>(
            VCLIB_EXAMPLE_MESHES_PATH
            "/gltf/ClearcoatWicker/ClearcoatWicker.gltf",
            loadSettings);

        REQUIRE(mesh.materialCount() == 1);
        const auto& mat = mesh.material(0);
        REQUIRE(mat.name() == "ClearcoatWicker");
        REQUIRE(mat.metallic() == Catch::Approx(1.0f));
        REQUIRE(mat.roughness() == Catch::Approx(1.0f));
        REQUIRE(mat.clearcoatFactor() == Catch::Approx(1.0f));
        REQUIRE(mat.clearcoatRoughness() == Catch::Approx(0.1f));

        const auto& baseTex =
            mat.textureDescriptor(vcl::Material::TextureType::BASE_COLOR);
        REQUIRE(baseTex.path() == "wicker_basecolor.png");
        REQUIRE(
            baseTex.minFilter() ==
            vcl::TextureDescriptor::MinificationFilter::LINEAR_MIPMAP_LINEAR);
        REQUIRE(
            baseTex.magFilter() ==
            vcl::TextureDescriptor::MagnificationFilter::LINEAR);
        REQUIRE(
            mat.textureDescriptor(vcl::Material::TextureType::CLEARCOAT_NORMAL)
                .path() == "clearcoat_normal.png");
        REQUIRE_FALSE(mesh.textureImage("wicker_basecolor.png").isNull());
        REQUIRE_FALSE(mesh.textureImage("clearcoat_normal.png").isNull());
    }

    SECTION("SpecularTest.gltf (KHR_materials_specular)")
    {
        auto mesh = vcl::loadMesh<vcl::TriMesh>(
            VCLIB_EXAMPLE_MESHES_PATH "/gltf/SpecularTest/SpecularTest.gltf",
            loadSettings);

        const auto* specFacMat = findMaterialByName(mesh, "M1.2_specFac");
        REQUIRE(specFacMat != nullptr);
        REQUIRE(specFacMat->specularFactor() == Catch::Approx(0.051269f));

        const auto* specTexMat = findMaterialByName(mesh, "M2_SpecTex");
        REQUIRE(specTexMat != nullptr);
        REQUIRE(
            specTexMat->textureDescriptor(vcl::Material::TextureType::SPECULAR)
                .path() == "specularTextureGrid.png");

        const auto* specColorMat = findMaterialByName(mesh, "M5.5_yellowFac");
        REQUIRE(specColorMat != nullptr);
        REQUIRE(specColorMat->specularColor().isApprox(
            vcl::Point3f(1.0f, 1.0f, 0.0f), 1e-5f));

        const auto* specColorTexMat = findMaterialByName(mesh, "M6_yellowTex");
        REQUIRE(specColorTexMat != nullptr);
        REQUIRE(
            specColorTexMat
                ->textureDescriptor(vcl::Material::TextureType::SPECULAR_COLOR)
                .path() == "YellowGrid.png");
    }

    SECTION("AnisotropyRotationTest.gltf (KHR_materials_anisotropy)")
    {
        auto mesh = vcl::loadMesh<vcl::TriMesh>(
            VCLIB_EXAMPLE_MESHES_PATH
            "/gltf/AnisotropyRotationTest/AnisotropyRotationTest.gltf",
            loadSettings);

        const auto* anisoRotMat =
            findMaterialByName(mesh, "Aniso Tan + Rotation + Texture");
        REQUIRE(anisoRotMat != nullptr);
        REQUIRE(anisoRotMat->anisotropyStrength() == Catch::Approx(0.5f));
        REQUIRE(
            anisoRotMat->anisotropyRotation() ==
            Catch::Approx(0.349065850398866f));
        REQUIRE(
            anisoRotMat
                ->textureDescriptor(vcl::Material::TextureType::ANISOTROPY)
                .path() == "AnisoRotation10_Linear.png");
        REQUIRE(anisoRotMat->doubleSided());
    }
}

TEST_CASE("glTF textures, tangents and round-trip save/load", "[io][gltf]")
{
    GltfTestTempDirGuard tmpDir("vclib_test_gltf_roundtrip");

    vcl::LoadSettings loadSettings;
    loadSettings.loadTextureImages = vcl::LoadSettings::TextureLoadingMode::ALL;

    SECTION("DamagedHelmet textures and images round-trip (.gltf and .glb)")
    {
        auto orig = vcl::loadMesh<vcl::TriMesh>(
            VCLIB_EXAMPLE_MESHES_PATH "/gltf/DamagedHelmet/DamagedHelmet.gltf",
            loadSettings);

        REQUIRE(orig.vertexCount() > 0);
        REQUIRE(orig.faceCount() > 0);
        REQUIRE(orig.materialCount() == 1);
        REQUIRE(orig.isVertexNormalAvailable());
        REQUIRE(orig.isVertexTexCoordAvailable());

        const std::array<vcl::Material::TextureType, 5> texTypes = {
            vcl::Material::TextureType::BASE_COLOR,
            vcl::Material::TextureType::METALLIC_ROUGHNESS,
            vcl::Material::TextureType::NORMAL,
            vcl::Material::TextureType::OCCLUSION,
            vcl::Material::TextureType::EMISSIVE};

        for (auto tt : texTypes) {
            const auto& path = orig.material(0).textureDescriptor(tt).path();
            REQUIRE_FALSE(path.empty());
            REQUIRE_FALSE(orig.textureImage(path).isNull());
        }

        // Round-trip as .gltf with external textures
        {
            const auto gltfDir = tmpDir.path / "helmet_gltf";
            std::filesystem::create_directories(gltfDir);
            const std::string outPath = (gltfDir / "helmet.gltf").string();

            vcl::SaveSettings saveSettings;
            saveSettings.binary            = false;
            saveSettings.saveTextureImages = true;
            vcl::saveMesh(orig, outPath, saveSettings);

            auto [reloaded, reloadedInfo] =
                vcl::loadMeshWithInfo<vcl::TriMesh>(outPath, loadSettings);

            REQUIRE(reloaded.vertexCount() == orig.vertexCount());
            REQUIRE(reloaded.faceCount() == orig.faceCount());
            REQUIRE(reloaded.materialCount() == 1);
            REQUIRE(reloadedInfo.hasVertexTexCoord());

            for (auto tt : texTypes) {
                const auto& origTexPath =
                    orig.material(0).textureDescriptor(tt).path();
                const auto& reloadedTexPath =
                    reloaded.material(0).textureDescriptor(tt).path();
                REQUIRE(reloadedTexPath == origTexPath);

                const auto& origImg = orig.textureImage(origTexPath);
                const auto& reloadedImg =
                    reloaded.textureImage(reloadedTexPath);
                REQUIRE_FALSE(reloadedImg.isNull());
                REQUIRE(reloadedImg.width() == origImg.width());
                REQUIRE(reloadedImg.height() == origImg.height());
                REQUIRE(reloadedImg.isAlmostEqual(origImg, 15, 0.05f));
            }
        }

        // Round-trip as .glb with embedded images
        {
            const std::string outPath = (tmpDir.path / "helmet.glb").string();

            vcl::SaveSettings saveSettings;
            saveSettings.binary            = true;
            saveSettings.saveTextureImages = true;
            vcl::saveMesh(orig, outPath, saveSettings);

            auto [reloaded, reloadedInfo] =
                vcl::loadMeshWithInfo<vcl::TriMesh>(outPath, loadSettings);

            REQUIRE(reloaded.vertexCount() == orig.vertexCount());
            REQUIRE(reloaded.faceCount() == orig.faceCount());
            REQUIRE(reloaded.materialCount() == 1);

            for (auto tt : texTypes) {
                const auto& origTexPath =
                    orig.material(0).textureDescriptor(tt).path();
                const auto& reloadedTexPath =
                    reloaded.material(0).textureDescriptor(tt).path();
                REQUIRE_FALSE(reloadedTexPath.empty());

                const auto& origImg = orig.textureImage(origTexPath);
                const auto& reloadedImg =
                    reloaded.textureImage(reloadedTexPath);
                REQUIRE_FALSE(reloadedImg.isNull());
                REQUIRE(reloadedImg.width() == origImg.width());
                REQUIRE(reloadedImg.height() == origImg.height());
                REQUIRE(reloadedImg.isAlmostEqual(origImg, 5, 0.01f));
            }
        }
    }

    SECTION("NormalTangentMirrorTest tangents round-trip (.glb)")
    {
        auto [orig, info] = vcl::loadMeshWithInfo<vcl::TriMesh>(
            VCLIB_EXAMPLE_MESHES_PATH
            "/gltf/NormalTangentMirrorTest/NormalTangentMirrorTest.gltf",
            loadSettings);

        REQUIRE(info.hasVertexTangent());
        REQUIRE(orig.isVertexTangentAvailable());

        const std::string outPath = (tmpDir.path / "tangents.glb").string();
        vcl::SaveSettings saveSettings;
        saveSettings.binary = true;
        vcl::saveMesh(orig, outPath, saveSettings);

        auto [reloaded, reloadedInfo] =
            vcl::loadMeshWithInfo<vcl::TriMesh>(outPath, loadSettings);

        REQUIRE(reloadedInfo.hasVertexTangent());
        REQUIRE(reloaded.isVertexTangentAvailable());
        REQUIRE(reloaded.vertexCount() == orig.vertexCount());
        REQUIRE(reloaded.faceCount() == orig.faceCount());

        for (vcl::uint i = 0; i < orig.vertexCount(); ++i) {
            REQUIRE(reloaded.vertex(i).tangent().isApprox(
                orig.vertex(i).tangent(), 1e-4f));
            REQUIRE(
                reloaded.vertex(i).tangentRightHanded() ==
                orig.vertex(i).tangentRightHanded());
        }
    }

    SECTION("CesiumMilkTruck multi-mesh and node hierarchy round-trip")
    {
        auto meshes = vcl::loadMeshes<vcl::TriMesh>(
            VCLIB_EXAMPLE_MESHES_PATH
            "/gltf/CesiumMilkTruck/CesiumMilkTruck.gltf",
            loadSettings);

        REQUIRE(meshes.size() == 3);

        const std::string outPath = (tmpDir.path / "truck.glb").string();
        vcl::SaveSettings saveSettings;
        saveSettings.binary            = true;
        saveSettings.saveTextureImages = true;
        vcl::saveMeshes(meshes, outPath, saveSettings);

        auto reloaded = vcl::loadMeshes<vcl::TriMesh>(outPath, loadSettings);
        REQUIRE(reloaded.size() == meshes.size());
        for (std::size_t i = 0; i < meshes.size(); ++i) {
            REQUIRE(reloaded[i].vertexCount() == meshes[i].vertexCount());
            REQUIRE(reloaded[i].faceCount() == meshes[i].faceCount());
            REQUIRE(
                reloaded[i].transformMatrix().isApprox(
                    meshes[i].transformMatrix(), 1e-4));
        }
    }

    SECTION("TriEdgeMesh with faces and edges round-trip")
    {
        auto [orig, info] = vcl::loadMeshWithInfo<vcl::TriEdgeMesh>(
            VCLIB_EXAMPLE_MESHES_PATH "/gltf/bunny_edge_sections.gltf");

        REQUIRE(info.hasVertices());
        REQUIRE(info.hasFaces());
        REQUIRE(info.hasEdges());
        REQUIRE(orig.edgeCount() > 0);
        REQUIRE(orig.faceCount() > 0);

        for (const std::string& ext : {".gltf", ".glb"}) {
            const std::string outPath =
                (tmpDir.path / ("bunny_edges" + ext)).string();
            vcl::SaveSettings saveSettings;
            saveSettings.binary = (ext == ".glb");
            vcl::saveMesh(orig, outPath, saveSettings);

            auto [reloaded, reloadedInfo] =
                vcl::loadMeshWithInfo<vcl::TriEdgeMesh>(outPath);

            REQUIRE(reloadedInfo.hasFaces());
            REQUIRE(reloadedInfo.hasEdges());
            REQUIRE(reloaded.vertexCount() == orig.vertexCount());
            REQUIRE(reloaded.faceCount() == orig.faceCount());
            REQUIRE(reloaded.edgeCount() == orig.edgeCount());
        }
    }

    SECTION("PointCloud round-trip")
    {
        auto [orig, info] = vcl::loadMeshWithInfo<vcl::PointCloud>(
            VCLIB_EXAMPLE_MESHES_PATH "/gltf/FlowerPointCloud/scene.gltf");

        REQUIRE(info.hasVertices());
        REQUIRE_FALSE(info.hasFaces());
        REQUIRE(orig.vertexCount() > 0);
        REQUIRE(orig.isVertexColorAvailable());

        for (const std::string& ext : {".gltf", ".glb"}) {
            const std::string outPath =
                (tmpDir.path / ("point_cloud" + ext)).string();
            vcl::SaveSettings saveSettings;
            saveSettings.binary = (ext == ".glb");
            vcl::saveMesh(orig, outPath, saveSettings);

            auto [reloaded, reloadedInfo] =
                vcl::loadMeshWithInfo<vcl::PointCloud>(outPath);

            REQUIRE(reloadedInfo.hasVertices());
            REQUIRE_FALSE(reloadedInfo.hasFaces());
            REQUIRE(reloaded.vertexCount() == orig.vertexCount());
            REQUIRE(reloaded.isVertexColorAvailable());
            REQUIRE(reloaded.vertex(0).color() == orig.vertex(0).color());
        }
    }

    SECTION("PolyMesh wedge texcoords export and reload")
    {
        auto orig = vcl::loadMesh<vcl::PolyMesh>(
            VCLIB_EXAMPLE_MESHES_PATH "/spot/spot_quadrangulated.obj",
            loadSettings);

        REQUIRE(orig.isFaceWedgeTexCoordsAvailable());
        REQUIRE(orig.materialCount() == 1);

        const auto gltfDir = tmpDir.path / "spot_gltf";
        std::filesystem::create_directories(gltfDir);
        const std::string outPath = (gltfDir / "spot.gltf").string();

        vcl::SaveSettings saveSettings;
        saveSettings.binary            = false;
        saveSettings.saveTextureImages = true;
        vcl::saveMesh(orig, outPath, saveSettings);

        auto [reloaded, reloadedInfo] =
            vcl::loadMeshWithInfo<vcl::PolyMesh>(outPath, loadSettings);

        REQUIRE(reloadedInfo.hasVertexTexCoord());
        REQUIRE(reloaded.isVertexTexCoordAvailable());
        // Wedge seams may duplicate vertices; quads are triangulated on export
        REQUIRE(reloaded.vertexCount() >= orig.vertexCount());
        REQUIRE(reloaded.faceCount() > orig.faceCount());
        REQUIRE(reloaded.materialCount() == 1);
    }

    SECTION(
        "TextureLoadingMode policy for external (.gltf) and embedded (.glb)")
    {
        using enum vcl::LoadSettings::TextureLoadingMode;
        const std::string gltfPath =
            VCLIB_EXAMPLE_MESHES_PATH "/gltf/DamagedHelmet/DamagedHelmet.gltf";

        // Default (EMBEDDED_ONLY) on .gltf: external textures are not loaded
        {
            auto mesh = vcl::loadMesh<vcl::TriMesh>(gltfPath);
            REQUIRE(mesh.materialCount() == 1);
            REQUIRE(mesh.textureImageCount() == 0);
            const auto& td = mesh.material(0).baseColorTextureDescriptor();
            REQUIRE_FALSE(td.isNull());
            REQUIRE_FALSE(td.embedded());

            // Explicit loadTextureImages() hydrates external textures on demand
            vcl::loadTextureImages(mesh);
            REQUIRE_FALSE(mesh.textureImage(td.path()).isNull());
        }

        // NONE on .gltf: external textures are not loaded
        {
            vcl::LoadSettings noneSettings;
            noneSettings.loadTextureImages = NONE;
            auto mesh = vcl::loadMesh<vcl::TriMesh>(gltfPath, noneSettings);
            REQUIRE(mesh.materialCount() == 1);
            REQUIRE(mesh.textureImageCount() == 0);
            REQUIRE_FALSE(
                mesh.material(0).baseColorTextureDescriptor().embedded());
        }

        // Export a .glb with embedded images to test embedded loading modes
        auto orig = vcl::loadMesh<vcl::TriMesh>(gltfPath, loadSettings);
        const std::string glbPath = (tmpDir.path / "helmet_modes.glb").string();
        {
            vcl::SaveSettings saveSettings;
            saveSettings.binary            = true;
            saveSettings.saveTextureImages = true;
            vcl::saveMesh(orig, glbPath, saveSettings);
        }

        // Default (EMBEDDED_ONLY) on .glb: embedded images are loaded
        {
            auto mesh = vcl::loadMesh<vcl::TriMesh>(glbPath);
            REQUIRE(mesh.materialCount() == 1);
            REQUIRE(mesh.textureImageCount() > 0);
            const auto& td = mesh.material(0).baseColorTextureDescriptor();
            REQUIRE_FALSE(td.isNull());
            REQUIRE(td.embedded());
            REQUIRE_FALSE(mesh.textureImage(td.path()).isNull());

            // Saving without saveTextureImages skips embedded descriptors
            const std::string noImgGltf =
                (tmpDir.path / "helmet_no_embed.gltf").string();
            vcl::SaveSettings saveNoImg;
            saveNoImg.binary            = false;
            saveNoImg.saveTextureImages = false;
            vcl::saveMesh(mesh, noImgGltf, saveNoImg);

            auto reloadedNoImg = vcl::loadMesh<vcl::TriMesh>(noImgGltf);
            REQUIRE(reloadedNoImg.materialCount() == 1);
            REQUIRE(reloadedNoImg.material(0)
                        .baseColorTextureDescriptor()
                        .isNull());
        }

        // NONE on .glb: embedded images are NOT decoded, descriptor is flagged
        {
            vcl::LoadSettings noneSettings;
            noneSettings.loadTextureImages = NONE;
            auto mesh = vcl::loadMesh<vcl::TriMesh>(glbPath, noneSettings);
            REQUIRE(mesh.materialCount() == 1);
            REQUIRE(mesh.textureImageCount() == 0);
            const auto& td = mesh.material(0).baseColorTextureDescriptor();
            REQUIRE_FALSE(td.isNull());
            REQUIRE(td.embedded());
            REQUIRE(mesh.textureImage(td.path()).isNull());

            // loadTextureImages() skips embedded descriptors cleanly
            REQUIRE_NOTHROW(vcl::loadTextureImages(mesh));
            REQUIRE(mesh.textureImageCount() == 0);
        }

        // The path tells whether the texture is embedded: with the path of a
        // file, its image is loaded from the file
        {
            using enum vcl::Material::TextureType;
            auto  mesh = vcl::loadMesh<vcl::TriMesh>(glbPath);
            auto& mat  = mesh.material(0);
            auto& td   = mat.baseColorTextureDescriptor();
            REQUIRE(td.embedded());
            td.path() = mat.textureDescriptor(NORMAL).path();
            CHECK(td.embedded());
            td.path() = VCLIB_EXAMPLE_MESHES_PATH "/TextureDouble_A.png";
            CHECK_FALSE(td.embedded());
            vcl::loadTextureImages(mesh);
            REQUIRE_FALSE(mesh.textureImage(td.path()).isNull());
        }

        // An embedded image saved in a .gltf becomes an external file
        {
            const std::string outPath =
                (tmpDir.path / "helmet_extracted.gltf").string();
            vcl::SaveSettings saveSettings;
            saveSettings.binary            = false;
            saveSettings.saveTextureImages = true;
            vcl::saveMesh(
                vcl::loadMesh<vcl::TriMesh>(glbPath), outPath, saveSettings);

            auto mesh = vcl::loadMesh<vcl::TriMesh>(outPath, loadSettings);
            REQUIRE(mesh.materialCount() == 1);
            const auto& td = mesh.material(0).baseColorTextureDescriptor();
            CHECK_FALSE(td.embedded());
            CHECK(std::filesystem::exists(tmpDir.path / td.path()));
            CHECK_FALSE(mesh.textureImage(td.path()).isNull());
        }

        // ALL on .glb: embedded images are loaded
        {
            auto mesh = vcl::loadMesh<vcl::TriMesh>(glbPath, loadSettings);
            REQUIRE(mesh.materialCount() == 1);
            REQUIRE(mesh.textureImageCount() > 0);
            const auto& td = mesh.material(0).baseColorTextureDescriptor();
            REQUIRE(td.embedded());
            REQUIRE_FALSE(mesh.textureImage(td.path()).isNull());
        }

        auto makeSolidImage = [](vcl::Color c) {
            std::vector<std::uint32_t> pixels(16, c.abgr());
            return vcl::Image(pixels.data(), 4, 4);
        };

        // Non-binary .gltf rebases absolute texture paths into the output dir
        // without overwriting the source texture files
        {
            namespace fs          = std::filesystem;
            const fs::path srcDir = tmpDir.path / "gltf_abs_src";
            const fs::path outDir = tmpDir.path / "gltf_abs_out";
            fs::create_directories(srcDir);
            fs::create_directories(outDir);

            const fs::path srcTex = srcDir / "tex.png";
            {
                std::ofstream ofs(srcTex, std::ios::binary);
                ofs << "ORIGINAL_GLTF_SOURCE";
            }

            const vcl::Image imgA = makeSolidImage(vcl::Color(255, 0, 0, 255));
            const vcl::Image imgB = makeSolidImage(vcl::Color(0, 255, 0, 255));

            vcl::TriMesh mesh;
            mesh.addVertices(
                vcl::Point3d(0, 0, 0),
                vcl::Point3d(1, 0, 0),
                vcl::Point3d(0, 1, 0));
            mesh.enableFaceMaterialIndex();

            vcl::Material mat0;
            mat0.name()                              = "m0";
            mat0.baseColorTextureDescriptor().path() = "tex.png";
            mesh.pushMaterial(mat0);
            mesh.pushTextureImage("tex.png", imgA);

            vcl::Material mat1;
            mat1.name()                              = "m1";
            mat1.baseColorTextureDescriptor().path() = srcTex.string();
            mesh.pushMaterial(mat1);
            mesh.pushTextureImage(srcTex.string(), imgB);

            const vcl::uint f0            = mesh.addFace(0, 1, 2);
            mesh.face(f0).materialIndex() = 0;
            const vcl::uint f1            = mesh.addFace(0, 2, 1);
            mesh.face(f1).materialIndex() = 1;

            vcl::SaveSettings saveSettings;
            saveSettings.binary            = false;
            saveSettings.saveTextureImages = true;
            const std::string outGltf      = (outDir / "scene.gltf").string();
            REQUIRE_NOTHROW(vcl::saveMesh(mesh, outGltf, saveSettings));

            // Source file must remain untouched
            {
                std::ifstream ifs(srcTex, std::ios::binary);
                std::string   content(
                    (std::istreambuf_iterator<char>(ifs)),
                    std::istreambuf_iterator<char>());
                REQUIRE(content == "ORIGINAL_GLTF_SOURCE");
            }

            REQUIRE(fs::exists(outDir / "tex.png"));
            REQUIRE(fs::exists(outDir / "tex_1.png"));

            auto reloaded = vcl::loadMesh<vcl::TriMesh>(outGltf, loadSettings);
            REQUIRE(reloaded.materialCount() == 2);
            const auto* m0 = findMaterialByName(reloaded, "m0");
            const auto* m1 = findMaterialByName(reloaded, "m1");
            REQUIRE(m0 != nullptr);
            REQUIRE(m1 != nullptr);
            REQUIRE(m0->baseColorTextureDescriptor().path() == "tex.png");
            REQUIRE(m1->baseColorTextureDescriptor().path() == "tex_1.png");
            REQUIRE(
                reloaded.textureImage("tex.png").isAlmostEqual(imgA, 0, 0.0f));
            REQUIRE(reloaded.textureImage("tex_1.png")
                        .isAlmostEqual(imgB, 0, 0.0f));
        }

        // Multi-mesh non-binary .gltf ignores unused materials and prioritizes
        // safe relative paths across all meshes before rebasing absolute paths
        {
            namespace fs          = std::filesystem;
            const fs::path srcDir = tmpDir.path / "gltf_multi_src";
            const fs::path outDir = tmpDir.path / "gltf_multi_out";
            fs::create_directories(srcDir);
            fs::create_directories(outDir);

            const vcl::Image imgA = makeSolidImage(vcl::Color(255, 0, 0, 255));
            const vcl::Image imgB = makeSolidImage(vcl::Color(0, 255, 0, 255));
            const vcl::Image imgC = makeSolidImage(vcl::Color(0, 0, 255, 255));

            const std::string absShared = (srcDir / "shared.png").string();

            vcl::TriMesh mesh0;
            mesh0.addVertices(
                vcl::Point3d(0, 0, 0),
                vcl::Point3d(1, 0, 0),
                vcl::Point3d(0, 1, 0));
            mesh0.enableFaceMaterialIndex();
            vcl::Material m0Used;
            m0Used.name()                              = "m0_used";
            m0Used.baseColorTextureDescriptor().path() = absShared;
            mesh0.pushMaterial(m0Used);
            mesh0.pushTextureImage(absShared, imgA);
            // Unused material on mesh0: must not reserve "only_m1.png"
            vcl::Material m0Unused;
            m0Unused.name()                              = "m0_unused";
            m0Unused.baseColorTextureDescriptor().path() = "only_m1.png";
            mesh0.pushMaterial(m0Unused);
            mesh0.pushTextureImage("only_m1.png", imgB);
            mesh0.addFace(0, 1, 2);
            mesh0.face(0).materialIndex() = 0;

            vcl::TriMesh mesh1;
            mesh1.addVertices(
                vcl::Point3d(2, 0, 0),
                vcl::Point3d(3, 0, 0),
                vcl::Point3d(2, 1, 0));
            mesh1.enableFaceMaterialIndex();
            vcl::Material m1Rel;
            m1Rel.name()                              = "m1_rel";
            m1Rel.baseColorTextureDescriptor().path() = "shared.png";
            mesh1.pushMaterial(m1Rel);
            mesh1.pushTextureImage("shared.png", imgB);
            vcl::Material m1Only;
            m1Only.name()                              = "m1_only";
            m1Only.baseColorTextureDescriptor().path() = "only_m1.png";
            mesh1.pushMaterial(m1Only);
            mesh1.pushTextureImage("only_m1.png", imgC);
            const vcl::uint mf0             = mesh1.addFace(0, 1, 2);
            mesh1.face(mf0).materialIndex() = 0;
            const vcl::uint mf1             = mesh1.addFace(0, 2, 1);
            mesh1.face(mf1).materialIndex() = 1;

            std::vector<vcl::TriMesh> meshes = {mesh0, mesh1};

            vcl::SaveSettings saveSettings;
            saveSettings.binary            = false;
            saveSettings.saveTextureImages = true;
            const std::string outGltf      = (outDir / "multi.gltf").string();
            REQUIRE_NOTHROW(vcl::saveGltf(meshes, outGltf, saveSettings));

            REQUIRE(fs::exists(outDir / "shared.png"));
            REQUIRE(fs::exists(outDir / "shared_1.png"));
            REQUIRE(fs::exists(outDir / "only_m1.png"));
            REQUIRE_FALSE(fs::exists(outDir / "only_m1_1.png"));

            auto reloaded = vcl::loadMesh<vcl::TriMesh>(outGltf, loadSettings);
            const auto* rm0 = findMaterialByName(reloaded, "m0_used");
            const auto* rm1 = findMaterialByName(reloaded, "m1_rel");
            const auto* rm2 = findMaterialByName(reloaded, "m1_only");
            REQUIRE(rm0 != nullptr);
            REQUIRE(rm1 != nullptr);
            REQUIRE(rm2 != nullptr);
            REQUIRE(rm0->baseColorTextureDescriptor().path() == "shared_1.png");
            REQUIRE(rm1->baseColorTextureDescriptor().path() == "shared.png");
            REQUIRE(rm2->baseColorTextureDescriptor().path() == "only_m1.png");
            REQUIRE(reloaded.textureImage("shared_1.png")
                        .isAlmostEqual(imgA, 0, 0.0f));
            REQUIRE(reloaded.textureImage("shared.png")
                        .isAlmostEqual(imgB, 0, 0.0f));
            REQUIRE(reloaded.textureImage("only_m1.png")
                        .isAlmostEqual(imgC, 0, 0.0f));
        }
    }
}

TEST_CASE("glTF texture filters and wrap modes round-trip", "[io][gltf]")
{
    using enum vcl::TextureDescriptor::WrapMode;
    using MinFilter = vcl::TextureDescriptor::MinificationFilter;
    using MagFilter = vcl::TextureDescriptor::MagnificationFilter;

    const std::vector<MinFilter> minFilters = {
        MinFilter::NONE,
        MinFilter::NEAREST,
        MinFilter::LINEAR,
        MinFilter::NEAREST_MIPMAP_NEAREST,
        MinFilter::LINEAR_MIPMAP_NEAREST,
        MinFilter::NEAREST_MIPMAP_LINEAR,
        MinFilter::LINEAR_MIPMAP_LINEAR};
    const std::vector<MagFilter> magFilters = {
        MagFilter::NONE, MagFilter::NEAREST, MagFilter::LINEAR};
    const auto wrapModes = {REPEAT, CLAMP_TO_EDGE, MIRRORED_REPEAT};

    // a face, with its own material, for each combination: all the materials
    // use the same image
    vcl::TriMesh mesh;
    mesh.addVertices(
        vcl::Point3d(0, 0, 0), vcl::Point3d(1, 0, 0), vcl::Point3d(0, 1, 0));
    mesh.enableFaceMaterialIndex();
    for (auto minFilter : minFilters) {
        for (auto magFilter : magFilters) {
            for (auto wrapU : wrapModes) {
                for (auto wrapV : wrapModes) {
                    vcl::Material mat;
                    mat.name() = std::to_string(mesh.materialCount());

                    vcl::TextureDescriptor& tex =
                        mat.baseColorTextureDescriptor();
                    tex.path()      = "tex.png";
                    tex.minFilter() = minFilter;
                    tex.magFilter() = magFilter;
                    tex.wrapU()     = wrapU;
                    tex.wrapV()     = wrapV;

                    const vcl::uint f            = mesh.addFace(0, 1, 2);
                    mesh.face(f).materialIndex() = mesh.materialCount();
                    mesh.pushMaterial(mat);
                }
            }
        }
    }

    GltfTestTempDirGuard tmpDir("vclib_test_gltf_samplers");
    const std::string    path = (tmpDir.path / "samplers.gltf").string();
    vcl::saveMesh(mesh, path);

    const auto loaded = vcl::loadMesh<vcl::TriMesh>(path);
    REQUIRE(loaded.materialCount() == mesh.materialCount());
    for (const vcl::Material& mat : loaded.materials()) {
        const vcl::Material& expected = mesh.material(std::stoi(mat.name()));
        INFO("material " << mat.name());
        CHECK(
            mat.baseColorTextureDescriptor() ==
            expected.baseColorTextureDescriptor());
    }
}

TEMPLATE_TEST_CASE(
    "glTF materials of the faces round-trip",
    "[io][gltf]",
    vcl::TriMesh,
    vcl::PolyMesh)
{
    using vcl::uint;
    using vcl::USHORT_NULL;

    // the same material for all the faces, sorted, not sorted, mixed with
    // USHORT_NULL, without materials
    const std::vector<std::vector<vcl::ushort>> cases = {
        {1, 1, 1, 1, 1},
        {0, 0, 1, 2, 2},
        {2, 0, 1, 0, 2},
        {0, USHORT_NULL, 1, USHORT_NULL, 2},
        {USHORT_NULL, 2, 0, USHORT_NULL},
        {USHORT_NULL, USHORT_NULL, USHORT_NULL}
    };

    const bool  perFace   = GENERATE(true, false);
    const auto& materials = cases[GENERATE(0, 1, 2, 3, 4, 5)];
    CAPTURE(perFace, materials);

    TestType mesh;
    if (perFace)
        mesh.enableFaceMaterialIndex();
    else
        mesh.enableVertexMaterialIndex();

    for (uint i = 0; i < 3; ++i) {
        vcl::Material mat;
        mat.name() = std::to_string(i);
        mesh.pushMaterial(mat);
    }

    // The i-th face is a regular polygon with center (3 * i, 0) and radius 1.
    constexpr double SPACING = 3;
    for (uint i = 0; i < materials.size(); ++i) {
        const uint nSides = vcl::TriangleMeshConcept<TestType> ? 3 : 3 + i % 4;
        std::vector<uint> face;
        for (uint j = 0; j < nSides; ++j) {
            const double a = 2 * std::numbers::pi * j / nSides;
            face.push_back(mesh.addVertex(
                vcl::Point3d(SPACING * i + std::cos(a), std::sin(a), 0)));
            if (!perFace)
                mesh.vertex(face.back()).materialIndex() = materials[i];
        }
        const uint f = mesh.addFace(face);
        if (perFace)
            mesh.face(f).materialIndex() = materials[i];
    }

    GltfTestTempDirGuard tmpDir("vclib_test_gltf_materials");
    const std::string    path = (tmpDir.path / "materials.gltf").string();
    vcl::saveMesh(mesh, path);

    const auto [loaded, loadedInfo] = vcl::loadMeshWithInfo<TestType>(path);

    // the loader adds a material for each primitive that has one: there must be
    // a primitive for each used material
    std::set<vcl::ushort> used(materials.begin(), materials.end());
    used.erase(USHORT_NULL);
    CHECK(loaded.materialCount() == used.size());
    CHECK(loaded.isFaceMaterialIndexAvailable() == !used.empty());
    CHECK(loadedInfo.hasFaceMaterialIndex() == !used.empty());
    CHECK(loadedInfo.hasMaterials() == !used.empty());
    CHECK_FALSE(loaded.isVertexMaterialIndexAvailable());
    CHECK_FALSE(loadedInfo.hasVertexMaterialIndex());

    // the polygons are triangulated
    std::vector<uint> nTriangles(materials.size(), 0);
    for (const auto& f : loaded.faces()) {
        const uint i = std::lround(f.vertex(0).position().x() / SPACING);
        REQUIRE(i < materials.size());
        ++nTriangles[i];
        for (const auto& v : f.vertices()) {
            CHECK(std::lround(v.position().x() / SPACING) == i);
        }
        if (materials[i] == USHORT_NULL) {
            if (loaded.isFaceMaterialIndexAvailable()) {
                CHECK(f.materialIndex() == USHORT_NULL);
            }
        }
        else {
            REQUIRE(loaded.isFaceMaterialIndexAvailable());
            REQUIRE(f.materialIndex() < loaded.materialCount());
            CHECK(
                loaded.material(f.materialIndex()).name() ==
                std::to_string(materials[i]));
        }
    }
    for (uint i = 0; i < materials.size(); ++i)
        CHECK(nTriangles[i] == mesh.face(i).vertexCount() - 2);
}

TEMPLATE_TEST_CASE(
    "glTF materials on shared vertices round-trip",
    "[io][gltf]",
    vcl::TriMesh,
    vcl::PolyMesh)
{
    using vcl::uint;
    using vcl::USHORT_NULL;

    // Connected strip of triangles/quads where adjacent faces share vertices
    // and have different materials or no material (USHORT_NULL).
    const std::vector<vcl::ushort> cellMaterials = {
        0, 1, USHORT_NULL, 2, 0, USHORT_NULL};
    const std::size_t nCells = cellMaterials.size();

    TestType mesh;
    mesh.enableFaceMaterialIndex();
    for (uint i = 0; i < 3; ++i) {
        vcl::Material mat;
        mat.name() = "mat_" + std::to_string(i);
        mesh.pushMaterial(mat);
    }

    // Two rows of shared vertices: bottom (i, 0, 0) and top (i, 1, 0)
    for (std::size_t i = 0; i <= nCells; ++i) {
        mesh.addVertex(vcl::Point3d(static_cast<double>(i), 0.0, 0.0));
        mesh.addVertex(vcl::Point3d(static_cast<double>(i), 1.0, 0.0));
    }

    for (std::size_t i = 0; i < nCells; ++i) {
        const uint bl = static_cast<uint>(2 * i);
        const uint tl = static_cast<uint>(2 * i + 1);
        const uint br = static_cast<uint>(2 * (i + 1));
        const uint tr = static_cast<uint>(2 * (i + 1) + 1);

        if constexpr (vcl::TriangleMeshConcept<TestType>) {
            const uint f0                 = mesh.addFace(bl, br, tr);
            const uint f1                 = mesh.addFace(bl, tr, tl);
            mesh.face(f0).materialIndex() = cellMaterials[i];
            mesh.face(f1).materialIndex() = cellMaterials[i];
        }
        else {
            const uint f = mesh.addFace(std::vector<uint> {bl, br, tr, tl});
            mesh.face(f).materialIndex() = cellMaterials[i];
        }
    }

    GltfTestTempDirGuard tmpDir("vclib_test_gltf_shared_vert_materials");

    for (const std::string& ext : {".gltf", ".glb"}) {
        const std::string path = (tmpDir.path / ("shared" + ext)).string();
        vcl::saveMesh(mesh, path);

        const auto [loaded, loadedInfo] = vcl::loadMeshWithInfo<TestType>(path);

        REQUIRE(loaded.vertexCount() == mesh.vertexCount());
        REQUIRE(loaded.faceCount() == 2 * nCells);
        REQUIRE(loaded.materialCount() == 3);
        REQUIRE(loaded.isFaceMaterialIndexAvailable());
        REQUIRE(loadedInfo.hasFaceMaterialIndex());
        REQUIRE(loadedInfo.hasMaterials());
        REQUIRE_FALSE(loaded.isVertexMaterialIndexAvailable());

        std::vector<uint> triCountPerCell(nCells, 0);
        for (const auto& f : loaded.faces()) {
            const double cx =
                (f.vertex(0).position().x() + f.vertex(1).position().x() +
                 f.vertex(2).position().x()) /
                3.0;
            const std::size_t cell = static_cast<std::size_t>(std::floor(cx));
            REQUIRE(cell < nCells);
            ++triCountPerCell[cell];

            if (cellMaterials[cell] == USHORT_NULL) {
                CHECK(f.materialIndex() == USHORT_NULL);
            }
            else {
                REQUIRE(f.materialIndex() < loaded.materialCount());
                CHECK(
                    loaded.material(f.materialIndex()).name() ==
                    "mat_" + std::to_string(cellMaterials[cell]));
            }
        }
        for (std::size_t i = 0; i < nCells; ++i) {
            CHECK(triCountPerCell[i] == 2);
        }
    }

    // Fallback to VertexMaterialIndex when enableOptionalComponents == false
    // and FaceMaterialIndex is optional (disabled) while VertexMaterialIndex is
    // available
    if constexpr (vcl::TriangleMeshConcept<TestType>) {
        using VertMatTriMesh = vcl::Mesh<
            vcl::mesh::VertexContainer<vcl::VertexComponents<
                vcl::vert::BitFlags,
                vcl::vert::Position3d,
                vcl::vert::MaterialIndex>>,
            vcl::mesh::FaceContainer<vcl::FaceComponents<
                vcl::face::TriangleBitFlags,
                vcl::face::TriangleVertexReferences<>,
                vcl::face::OptionalMaterialIndex>>,
            vcl::mesh::Materials>;

        const std::string path = (tmpDir.path / "shared.gltf").string();
        vcl::LoadSettings settings;
        settings.enableOptionalComponents = false;
        const auto [loaded, loadedInfo] =
            vcl::loadMeshWithInfo<VertMatTriMesh>(path, settings);

        REQUIRE_FALSE(loaded.isFaceMaterialIndexAvailable());
        REQUIRE_FALSE(loadedInfo.hasFaceMaterialIndex());
        REQUIRE(loaded.isVertexMaterialIndexAvailable());
        REQUIRE(loadedInfo.hasVertexMaterialIndex());
        REQUIRE(loaded.materialCount() == 3);

        for (const auto& f : loaded.faces()) {
            const double cx =
                (f.vertex(0).position().x() + f.vertex(1).position().x() +
                 f.vertex(2).position().x()) /
                3.0;
            const std::size_t cell = static_cast<std::size_t>(std::floor(cx));
            REQUIRE(cell < nCells);

            for (const auto& v : f.vertices()) {
                if (cellMaterials[cell] == USHORT_NULL) {
                    CHECK(v.materialIndex() == USHORT_NULL);
                }
                else {
                    REQUIRE(v.materialIndex() < loaded.materialCount());
                    CHECK(
                        loaded.material(v.materialIndex()).name() ==
                        "mat_" + std::to_string(cellMaterials[cell]));
                }
            }
        }
    }
}

TEST_CASE(
    "glTF POINTS primitives sharing vertex buffer do not overwrite other "
    "primitives",
    "[io][gltf]")
{
    GltfTestTempDirGuard tmpDir("vclib_test_gltf_points_shared_vb");

    // 2 point buffers of 1 vertex each (float32 x 3 = 12 bytes each):
    // buffer A at (0,0,0), buffer B at (10,0,0).
    // Primitive 0: POINTS using A, material 0
    // Primitive 1: POINTS using B, material 1
    // Primitive 2: POINTS using A, material 0 (reuses primitive 0's vertices;
    //              must NOT overwrite primitive 1's vertex material!)
    const std::filesystem::path binPath  = tmpDir.path / "points.bin";
    const std::filesystem::path gltfPath = tmpDir.path / "points.gltf";

    {
        const std::array<float, 6> coords = {
            0.0f, 0.0f, 0.0f, 10.0f, 0.0f, 0.0f};
        std::ofstream ofs(binPath, std::ios::binary);
        ofs.write(
            reinterpret_cast<const char*>(coords.data()),
            static_cast<std::streamsize>(coords.size() * sizeof(float)));
    }

    {
        std::ofstream ofs(gltfPath);
        ofs << R"({
  "asset": { "version": "2.0" },
  "scene": 0,
  "scenes": [ { "nodes": [0] } ],
  "nodes": [ { "mesh": 0 } ],
  "buffers": [ { "uri": "points.bin", "byteLength": 24 } ],
  "bufferViews": [
    { "buffer": 0, "byteOffset": 0, "byteLength": 12 },
    { "buffer": 0, "byteOffset": 12, "byteLength": 12 }
  ],
  "accessors": [
    { "bufferView": 0, "componentType": 5126, "count": 1, "type": "VEC3", "min": [0,0,0], "max": [0,0,0] },
    { "bufferView": 1, "componentType": 5126, "count": 1, "type": "VEC3", "min": [10,0,0], "max": [10,0,0] }
  ],
  "materials": [
    { "name": "mat_a" },
    { "name": "mat_b" }
  ],
  "meshes": [
    {
      "primitives": [
        { "attributes": { "POSITION": 0 }, "mode": 0, "material": 0 },
        { "attributes": { "POSITION": 1 }, "mode": 0, "material": 1 },
        { "attributes": { "POSITION": 0 }, "mode": 0, "material": 0 }
      ]
    }
  ]
})";
    }

    const auto loaded = vcl::loadMesh<vcl::TriMesh>(gltfPath.string());
    REQUIRE(loaded.vertexCount() == 2);
    REQUIRE(loaded.isVertexMaterialIndexAvailable());

    for (const auto& v : loaded.vertices()) {
        REQUIRE(v.materialIndex() < loaded.materialCount());
        if (v.position().x() < 5.0) {
            CHECK(loaded.material(v.materialIndex()).name() == "mat_a");
        }
        else {
            CHECK(loaded.material(v.materialIndex()).name() == "mat_b");
        }
    }
}
