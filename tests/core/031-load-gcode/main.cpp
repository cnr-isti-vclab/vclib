// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include <vclib/io.h>
#include <vclib/space.h>

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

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

} // namespace

TEST_CASE("Load G-code linear moves (G0/G1, G90/G91, M82/M83, G92)", "[io][gcode]")
{
    SECTION("Absolute XYZ (G90) and relative E (M83)")
    {
        std::istringstream ss(
            "G90\r\n"
            "M83\r\n"
            "G0 X0 Y0 Z0.2 F6000\r\n"
            "G1 X10 Y0 E.5 F1800 ; inline comment\r\n"
            "G1 X10 Y10 E0.5\r\n"
            "G1 E-.8 F2400 ; pure retraction\r\n"
            "G0 X0 Y0 Z0.6 ; travel with Z-hop\r\n"
            "G0 Z0.2 ; back to layer 0\r\n"
            "G1 E0.8 ; un-retraction\r\n"
            "G1 X5 Y5 E0.3\r\n");

        vcl::Toolpathf tp = vcl::loadGCode(ss);

        REQUIRE(tp.segmentCount() == 3);
        REQUIRE(tp.layerCount() == 1);
        REQUIRE(tp.layer(0).firstSegment == 0);
        REQUIRE(tp.layer(0).segmentCount == 3);
        REQUIRE(tp.layer(0).z == Catch::Approx(0.2f));

        REQUIRE(tp.segment(0).p0 == vcl::Point3f(0.0f, 0.0f, 0.2f));
        REQUIRE(tp.segment(0).p1 == vcl::Point3f(10.0f, 0.0f, 0.2f));
        REQUIRE(tp.segment(0).feedrate == Catch::Approx(1800.0f));
        REQUIRE(tp.segment(0).isExtrusion());

        REQUIRE(tp.segment(1).p0 == vcl::Point3f(10.0f, 0.0f, 0.2f));
        REQUIRE(tp.segment(1).p1 == vcl::Point3f(10.0f, 10.0f, 0.2f));

        REQUIRE(tp.segment(2).p0 == vcl::Point3f(0.0f, 0.0f, 0.2f));
        REQUIRE(tp.segment(2).p1 == vcl::Point3f(5.0f, 5.0f, 0.2f));

        REQUIRE(tp.boundingBox().min() == vcl::Point3f(0.0f, 0.0f, 0.2f));
        REQUIRE(tp.boundingBox().max() == vcl::Point3f(10.0f, 10.0f, 0.2f));
    }

    SECTION("Include travel moves")
    {
        std::istringstream ss(
            "G90\n"
            "M83\n"
            "G0 X1 Y0 Z0.2 F6000\n"
            "G1 X5 Y0 E0.2 F1200\n"
            "G0 X8 Y0\n");

        vcl::GCodeLoadSettings settings;
        settings.includeTravel = true;

        vcl::Toolpathf tp = vcl::loadGCode(ss, settings);

        REQUIRE(tp.segmentCount() == 3);
        REQUIRE(tp.segment(0).isTravel());
        REQUIRE(tp.segment(0).p0 == vcl::Point3f(0.0f, 0.0f, 0.0f));
        REQUIRE(tp.segment(0).p1 == vcl::Point3f(1.0f, 0.0f, 0.2f));
        REQUIRE(tp.segment(1).isExtrusion());
        REQUIRE(tp.segment(2).isTravel());
        REQUIRE(tp.segment(2).p0 == vcl::Point3f(5.0f, 0.0f, 0.2f));
        REQUIRE(tp.segment(2).p1 == vcl::Point3f(8.0f, 0.0f, 0.2f));
    }

    SECTION("Absolute E (M82), G92 reset, relative XYZ (G91), G28 home, N/checksum")
    {
        std::istringstream ss(
            "N10 G90*00\n"
            "N20 M82*00\n"
            "G0 X5 Y5 Z0.2\n"
            "G28 X Y\n"
            "G1 X10 Y0 E1.0 F1500\n"
            "G1 X20 Y0 E1.0 ; no extrusion (delta E == 0)\n"
            "G92 E0\n"
            "G91\n"
            "G1 X0 Y5 Z0.2 E0.5\n"
            "G90\n"
            "G1 X10 Y5 E1.2\n");

        vcl::Toolpathd tp = vcl::loadGCode<vcl::Toolpathd>(ss);

        REQUIRE(tp.segmentCount() == 3);
        REQUIRE(tp.layerCount() == 2);

        // First segment starts at (0, 0, 0.2) due to G28 X Y
        REQUIRE(tp.segment(0).p0 == vcl::Point3d(0.0, 0.0, 0.2));
        REQUIRE(tp.segment(0).p1 == vcl::Point3d(10.0, 0.0, 0.2));
        REQUIRE(tp.segment(0).layerIndex == 0);

        // Second segment is relative move (+0, +5, +0.2) from (20, 0, 0.2)
        REQUIRE(tp.segment(1).p0 == vcl::Point3d(20.0, 0.0, 0.2));
        REQUIRE(tp.segment(1).p1 == vcl::Point3d(20.0, 5.0, 0.4));
        REQUIRE(tp.segment(1).layerIndex == 1);

        // Third segment stays on layer 1 (z == 0.4)
        REQUIRE(tp.segment(2).p0 == vcl::Point3d(20.0, 5.0, 0.4));
        REQUIRE(tp.segment(2).p1 == vcl::Point3d(10.0, 5.0, 0.4));
        REQUIRE(tp.segment(2).layerIndex == 1);

        REQUIRE(tp.layer(0).segmentCount == 1);
        REQUIRE(tp.layer(1).firstSegment == 1);
        REQUIRE(tp.layer(1).segmentCount == 2);
    }
}

TEST_CASE("Load G-code from files and error handling", "[io][gcode]")
{
    REQUIRE(vcl::loadGCodeFormats().contains(vcl::FileFormat("gcode")));
    REQUIRE(vcl::loadGCodeFormats().contains(vcl::FileFormat("gco")));
    REQUIRE(vcl::loadGCodeFormats().contains(vcl::FileFormat("g")));

    TempDirGuard tmpDir("vclib_test_gcode_io");

    const std::string gcodePath = (tmpDir.path / "sample.gcode").string();
    {
        std::ofstream out(gcodePath);
        out << "G90\nM83\nG0 X0 Y0 Z0.2\nG1 X4 Y0 E0.2\n";
    }

    vcl::Toolpathf tp = vcl::loadGCode(gcodePath);
    REQUIRE(tp.segmentCount() == 1);
    REQUIRE(tp.segment(0).p1 == vcl::Point3f(4.0f, 0.0f, 0.2f));

    REQUIRE_THROWS_AS(
        vcl::loadGCode((tmpDir.path / "missing.gcode").string()),
        vcl::CannotOpenFileException);

    REQUIRE_THROWS_AS(
        vcl::loadGCode((tmpDir.path / "invalid.txt").string()),
        vcl::UnknownFileFormatException);

#ifdef VCLIB_ASSETS_PATH
    const std::string benchyPath =
        std::string(VCLIB_ASSETS_PATH) + "/gcode/3DBenchy.gcode";
    if (std::filesystem::exists(benchyPath)) {
        vcl::Toolpathf benchy = vcl::loadGCode(benchyPath);
        REQUIRE(benchy.segmentCount() > 10000);
        REQUIRE(benchy.layerCount() > 100);
        REQUIRE_FALSE(benchy.boundingBox().isNull());
    }
#endif
}
