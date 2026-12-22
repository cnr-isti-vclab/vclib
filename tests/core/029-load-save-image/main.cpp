// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include <vclib/io.h>
#include <vclib/meshes.h>
#include <vclib/space.h>

#include <catch2/catch_test_macros.hpp>

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace {

struct TempDirGuard
{
    std::filesystem::path path;

    explicit TempDirGuard(const std::string& name) :
            path(std::filesystem::temp_directory_path() / name)
    {
        std::filesystem::remove_all(path);
        std::filesystem::create_directories(path);
    }

    ~TempDirGuard()
    {
        std::error_code ec;
        std::filesystem::remove_all(path, ec);
    }
};

vcl::Image makeTestImage(int w = 16, int h = 16)
{
    std::vector<std::uint32_t> pixels(
        static_cast<std::size_t>(w) * static_cast<std::size_t>(h));
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            std::uint8_t r = static_cast<std::uint8_t>(x * 16);
            std::uint8_t g = static_cast<std::uint8_t>(y * 16);
            std::uint8_t b = static_cast<std::uint8_t>((x + y) * 8);
            std::uint8_t a = 255;
            vcl::Color   c(r, g, b, a);
            pixels[static_cast<std::size_t>(y) * w + x] = c.abgr();
        }
    }
    return vcl::Image(pixels.data(), w, h);
}

} // namespace

TEST_CASE("Save and load image files", "[io][image]")
{
    TempDirGuard tmpDir("vclib_test_image_io");
    const auto   img = makeTestImage();

    SECTION("BMP save")
    {
        const std::string bmpPath = (tmpDir.path / "test.bmp").string();
        REQUIRE_NOTHROW(vcl::saveImage(img, bmpPath));
        REQUIRE(std::filesystem::exists(bmpPath));

        if (vcl::loadImageFormats().contains(vcl::FileFormat("bmp"))) {
            vcl::Image loaded = vcl::loadImage(bmpPath);
            REQUIRE_FALSE(loaded.isNull());
            REQUIRE(loaded.width() == img.width());
            REQUIRE(loaded.height() == img.height());
            REQUIRE(loaded.isAlmostEqual(img, 0, 0.0f));
        }
    }

    SECTION("Built-in BMP writer")
    {
        // saveImage uses it only when no library saves bmp: call it directly
        REQUIRE(vcl::saveImageFormats().contains(vcl::FileFormat("bmp")));
        const std::string bmpPath = (tmpDir.path / "builtin.bmp").string();
        REQUIRE_NOTHROW(
            vcl::saveImageToBmp(
                bmpPath, img.width(), img.height(), img.data()));
        REQUIRE(std::filesystem::exists(bmpPath));

        if (vcl::loadImageFormats().contains(vcl::FileFormat("bmp"))) {
            vcl::Image loaded = vcl::loadImage(bmpPath);
            REQUIRE_FALSE(loaded.isNull());
            REQUIRE(loaded.isAlmostEqual(img, 0, 0.0f));
        }
    }

    SECTION("PNG save and load (when supported)")
    {
        const vcl::FileFormat png("png");
        if (vcl::saveImageFormats().contains(png) &&
            vcl::loadImageFormats().contains(png)) {
            const std::string pngPath = (tmpDir.path / "test.png").string();
            vcl::saveImage(img, pngPath);
            REQUIRE(std::filesystem::exists(pngPath));

            vcl::Image loaded = vcl::loadImage(pngPath);
            REQUIRE_FALSE(loaded.isNull());
            REQUIRE(loaded.width() == img.width());
            REQUIRE(loaded.height() == img.height());
            REQUIRE(loaded.isAlmostEqual(img, 0, 0.0f));
        }
    }

    SECTION("JPG save and load (when supported)")
    {
        const vcl::FileFormat jpg("jpg");
        if (vcl::saveImageFormats().contains(jpg) &&
            vcl::loadImageFormats().contains(jpg)) {
            const std::string jpgPath = (tmpDir.path / "test.jpg").string();
            vcl::saveImage(img, jpgPath);
            REQUIRE(std::filesystem::exists(jpgPath));

            vcl::Image loaded = vcl::loadImage(jpgPath);
            REQUIRE_FALSE(loaded.isNull());
            REQUIRE(loaded.width() == img.width());
            REQUIRE(loaded.height() == img.height());
            REQUIRE(loaded.isAlmostEqual(img, 15, 0.05f));
        }
    }

    SECTION("Unknown format throws UnknownFileFormatException")
    {
        REQUIRE_THROWS_AS(
            vcl::loadImage((tmpDir.path / "test.unknown").string()),
            vcl::UnknownFileFormatException);
        REQUIRE_THROWS_AS(
            vcl::saveImage(img, (tmpDir.path / "test.unknown").string()),
            vcl::UnknownFileFormatException);
    }
}

TEST_CASE("FileInfo path resolution and separation", "[io][file_info]")
{
    SECTION("separateFileNameFromPath handles Unix and Windows separators")
    {
        std::string path = "stale";
        std::string name;

        vcl::FileInfo::separateFileNameFromPath("/usr/bin/foo.obj", path, name);
        REQUIRE(path == "/usr/bin/");
        REQUIRE(name == "foo.obj");

        vcl::FileInfo::separateFileNameFromPath(
            "C:\\models\\scene\\foo.obj", path, name);
        REQUIRE(path == "C:\\models\\scene\\");
        REQUIRE(name == "foo.obj");

        vcl::FileInfo::separateFileNameFromPath("foo.obj", path, name);
        REQUIRE(path.empty());
        REQUIRE(name == "foo.obj");
    }

    SECTION("resolvePath handles relative, trailing-slash, and absolute paths")
    {
        const std::filesystem::path baseDir =
            std::filesystem::temp_directory_path() / "vclib_base";
        const std::filesystem::path absTex =
            std::filesystem::temp_directory_path() / "vclib_other" / "tex.png";

        REQUIRE(vcl::FileInfo::resolvePath(baseDir.string(), "").empty());
        REQUIRE(vcl::FileInfo::resolvePath("", "sub/tex.png") == "sub/tex.png");
        REQUIRE(
            vcl::FileInfo::resolvePath(baseDir.string(), absTex.string()) ==
            absTex.string());
        REQUIRE(
            vcl::FileInfo::resolvePath(
                (baseDir / "").string(), absTex.string()) == absTex.string());
        REQUIRE(
            std::filesystem::path(
                vcl::FileInfo::resolvePath(baseDir.string(), "tex.png")) ==
            baseDir / "tex.png");
        REQUIRE(
            std::filesystem::path(
                vcl::FileInfo::resolvePath(
                    (baseDir / "").string(), "tex.png")) ==
            baseDir / "tex.png");
    }
}

TEST_CASE("Texture image load and save helpers", "[io][image]")
{
    TempDirGuard tmpDir("vclib_test_texture_image_io");
    const auto   img = makeTestImage();

    const std::filesystem::path meshDir = tmpDir.path / "mesh_dir";
    const std::filesystem::path absDir  = tmpDir.path / "abs_dir";
    std::filesystem::create_directories(meshDir);
    std::filesystem::create_directories(absDir);

    const std::filesystem::path relBmpPath  = meshDir / "rel.bmp";
    const std::filesystem::path absBmpPath  = absDir / "abs.bmp";
    const std::filesystem::path specBmpPath = meshDir / "spec_color.bmp";
    vcl::saveImage(img, relBmpPath.string());
    vcl::saveImage(img, absBmpPath.string());
    vcl::saveImage(img, specBmpPath.string());

    SECTION(
        "loadTextureImage handles empty and unsupported paths without throwing")
    {
        REQUIRE(vcl::loadTextureImage("", meshDir.string()).isNull());
        REQUIRE(
            vcl::loadTextureImage("missing.unknown", meshDir.string())
                .isNull());
    }

    SECTION(
        "loadTextureImages handles absolute, relative without slash, and "
        "BitSet16 slots")
    {
        if (vcl::loadImageFormats().contains(vcl::FileFormat("bmp"))) {
            vcl::TriMesh mesh;
            // intentionally omit trailing separator on meshBasePath
            mesh.meshBasePath() = meshDir.string();

            vcl::Material mat;
            mat.textureDescriptor(vcl::Material::TextureType::BASE_COLOR)
                .path() = "rel.bmp";
            mat.textureDescriptor(vcl::Material::TextureType::NORMAL).path() =
                absBmpPath.string();
            // index 10 (> 7) verifies BitSet16 covers all TextureTypes
            mat.textureDescriptor(vcl::Material::TextureType::SPECULAR_COLOR)
                .path() = "spec_color.bmp";
            // unsupported extension must not throw
            mat.textureDescriptor(vcl::Material::TextureType::EMISSIVE).path() =
                "texture_0";
            mesh.pushMaterial(mat);

            REQUIRE_NOTHROW(vcl::loadTextureImages(mesh));

            const auto& baseImg = mesh.textureImage("rel.bmp");
            REQUIRE_FALSE(baseImg.isNull());
            REQUIRE(baseImg.colorSpace() == vcl::Image::ColorSpace::SRGB);
            REQUIRE(baseImg.isAlmostEqual(img, 0, 0.0f));

            const auto& normImg = mesh.textureImage(absBmpPath.string());
            REQUIRE_FALSE(normImg.isNull());
            REQUIRE(normImg.colorSpace() == vcl::Image::ColorSpace::LINEAR);
            REQUIRE(normImg.isAlmostEqual(img, 0, 0.0f));

            const auto& specImg = mesh.textureImage("spec_color.bmp");
            REQUIRE_FALSE(specImg.isNull());
            REQUIRE(specImg.colorSpace() == vcl::Image::ColorSpace::SRGB);
            REQUIRE(specImg.isAlmostEqual(img, 0, 0.0f));

            REQUIRE(mesh.textureImage("texture_0").isNull());
        }
    }

    SECTION(
        "saveTextureImages creates subdirectories and covers BitSet16 slots")
    {
        vcl::TriMesh  mesh;
        vcl::Material mat;
        mat.textureDescriptor(vcl::Material::TextureType::BASE_COLOR).path() =
            "nested/base.bmp";
        mat.textureDescriptor(vcl::Material::TextureType::SPECULAR_COLOR)
            .path() = "nested/spec.bmp";
        mesh.pushMaterial(mat);
        mesh.pushTextureImage("nested/base.bmp", img);
        mesh.pushTextureImage("nested/spec.bmp", img);

        const std::filesystem::path outDir = tmpDir.path / "out_dir";
        REQUIRE_NOTHROW(vcl::saveTextureImages(mesh, outDir.string()));
        REQUIRE(std::filesystem::exists(outDir / "nested" / "base.bmp"));
        REQUIRE(std::filesystem::exists(outDir / "nested" / "spec.bmp"));
    }
}
