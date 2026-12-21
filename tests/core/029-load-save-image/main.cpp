// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include <vclib/io.h>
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
