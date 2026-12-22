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

#ifdef VCLIB_WITH_MINIZ
#include <miniz.h>
#endif

#include <cmath>
#include <filesystem>
#include <fstream>
#include <numbers>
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

        bool hasSkirt = false;
        bool hasOuter = false;
        bool hasInner = false;
        bool hasInfill = false;
        for (const auto& seg : benchy.segments()) {
            using FT = vcl::Toolpathf::FeatureType;
            if (seg.feature == FT::SKIRT)
                hasSkirt = true;
            else if (seg.feature == FT::OUTER_WALL)
                hasOuter = true;
            else if (seg.feature == FT::INNER_WALL)
                hasInner = true;
            else if (seg.feature == FT::SPARSE_INFILL)
                hasInfill = true;
        }
        REQUIRE(hasSkirt);
        REQUIRE(hasOuter);
        REQUIRE(hasInner);
        REQUIRE(hasInfill);
        REQUIRE(benchy.segment(0).width == Catch::Approx(0.6f));
        REQUIRE(benchy.segment(0).height == Catch::Approx(0.3f));
    }
#endif
}

TEST_CASE("Load Bambu Studio / PrusaSlicer metadata and multi-filament", "[io][gcode]")
{
    SECTION("Bambu Studio header/config, features, wipe, start/end blocks, AMS")
    {
        const std::string bambuGCode =
            "; HEADER_BLOCK_START\n"
            "; BambuStudio 02.09.02.65\n"
            "; HEADER_BLOCK_END\n"
            "; CONFIG_BLOCK_START\n"
            "; filament_colour = #0056B8;#FF0000;#00FF00\n"
            "; filament_type = PLA;PETG;TPU\n"
            "; CONFIG_BLOCK_END\n"
            "; EXECUTABLE_BLOCK_START\n"
            "G90\n"
            "M83\n"
            "; FEATURE: Custom\n"
            "G0 X0 Y0 Z0.2\n"
            "G1 X50 Y0 E2.0 ; purge line in start block\n"
            "M620.10 A0 F74.8 S1 ; subcode must NOT change filament\n"
            "; MACHINE_START_GCODE_END\n"
            "; CHANGE_LAYER\n"
            "; Z_HEIGHT: 0.2\n"
            "; LAYER_HEIGHT: 0.2\n"
            "; LINE_WIDTH: 0.45\n"
            "G0 X10 Y10 Z0.2 F6000\n"
            "; FEATURE: Outer wall\n"
            "G1 X20 Y10 E0.5 F1800\n"
            "; WIPE_START\n"
            "G1 X21 Y10 E0.01\n"
            "; WIPE_END\n"
            "M620 S1A\n"
            "; FEATURE: Sparse infill\n"
            "G1 X21 Y20 E0.4\n"
            "M620 S255 ; unload sentinel must NOT overwrite filament\n"
            "; CHANGE_LAYER\n"
            "; Z_HEIGHT: 0.36\n"
            "; LAYER_HEIGHT: 0.16\n"
            "; LINE_WIDTH: 0.40\n"
            "T2\n"
            "G0 X10 Y10 Z0.36\n"
            "; FEATURE: Top surface\n"
            "G1 X20 Y10 E0.3\n"
            "; FEATURE: Custom\n"
            "; MACHINE_END_GCODE_START\n"
            "G1 X0 Y0 E0.5 ; end block move\n"
            "; EXECUTABLE_BLOCK_END\n";

        // Default: exclude start/end machine blocks
        {
            std::istringstream ss(bambuGCode);
            vcl::Toolpathf     tp = vcl::loadGCode(ss);

            REQUIRE(tp.filamentCount() == 3);
            REQUIRE(tp.filament(0).color == vcl::Color(0x00, 0x56, 0xB8, 255));
            REQUIRE(tp.filament(0).type == "PLA");
            REQUIRE(tp.filament(1).color == vcl::Color(0xFF, 0x00, 0x00, 255));
            REQUIRE(tp.filament(1).type == "PETG");
            REQUIRE(tp.filament(2).color == vcl::Color(0x00, 0xFF, 0x00, 255));
            REQUIRE(tp.filament(2).type == "TPU");

            REQUIRE(tp.layerCount() == 2);
            REQUIRE(tp.segmentCount() == 4);

            REQUIRE(tp.layer(0).z == Catch::Approx(0.2f));
            REQUIRE(tp.layer(0).height == Catch::Approx(0.2f));
            REQUIRE(tp.layer(0).segmentCount == 3);

            REQUIRE(tp.layer(1).z == Catch::Approx(0.36f));
            REQUIRE(tp.layer(1).height == Catch::Approx(0.16f));
            REQUIRE(tp.layer(1).firstSegment == 3);
            REQUIRE(tp.layer(1).segmentCount == 1);

            using FT = vcl::Toolpathf::FeatureType;
            REQUIRE(tp.segment(0).feature == FT::OUTER_WALL);
            REQUIRE(tp.segment(0).width == Catch::Approx(0.45f));
            REQUIRE(tp.segment(0).height == Catch::Approx(0.20f));
            REQUIRE(tp.segment(0).filamentId == 0);
            REQUIRE_FALSE(tp.segment(0).isWipe);

            REQUIRE(tp.segment(1).isWipe);
            REQUIRE(tp.segment(1).filamentId == 0);

            REQUIRE(tp.segment(2).feature == FT::SPARSE_INFILL);
            REQUIRE(tp.segment(2).filamentId == 1);
            REQUIRE_FALSE(tp.segment(2).isWipe);

            REQUIRE(tp.segment(3).feature == FT::TOP_SURFACE);
            REQUIRE(tp.segment(3).width == Catch::Approx(0.40f));
            REQUIRE(tp.segment(3).height == Catch::Approx(0.16f));
            REQUIRE(tp.segment(3).filamentId == 2);
        }

        // Including start/end blocks + travel must not create duplicate layers
        {
            std::istringstream     ss(bambuGCode);
            vcl::GCodeLoadSettings settings;
            settings.includeStartEndBlocks = true;
            settings.includeTravel         = true;

            vcl::Toolpathf tp = vcl::loadGCode(ss, settings);
            // start(travel + purge) + layer0(travel + 3 extrusions) +
            // layer1(travel + 1 extrusion + end move) = 9 segments, 3 layers
            REQUIRE(tp.segmentCount() == 9);
            REQUIRE(tp.layerCount() == 3);
            REQUIRE(tp.segment(0).isTravel());
            REQUIRE(
                tp.segment(1).feature == vcl::Toolpathf::FeatureType::CUSTOM);
            REQUIRE(
                tp.segment(8).feature == vcl::Toolpathf::FeatureType::CUSTOM);
        }
    }

    SECTION("PrusaSlicer tags (;LAYER_CHANGE, ;Z:, ;HEIGHT:, ;WIDTH:, ;TYPE:)")
    {
        std::istringstream ss(
            "G90\n"
            "M83\n"
            ";LAYER_CHANGE\n"
            ";Z:0.25\n"
            ";HEIGHT:0.25\n"
            ";WIDTH:0.44\n"
            "G0 X0 Y0 Z0.25\n"
            ";TYPE:External perimeter\n"
            "G1 X10 Y0 E0.5\n"
            ";TYPE:Bridge infill\n"
            "G1 X10 Y10 E0.5\n"
            "; filament_colour = #112233\n");

        vcl::Toolpathf tp = vcl::loadGCode(ss);

        REQUIRE(tp.layerCount() == 1);
        REQUIRE(tp.layer(0).z == Catch::Approx(0.25f));
        REQUIRE(tp.layer(0).height == Catch::Approx(0.25f));
        REQUIRE(tp.segmentCount() == 2);
        REQUIRE(
            tp.segment(0).feature == vcl::Toolpathf::FeatureType::OUTER_WALL);
        REQUIRE(tp.segment(0).width == Catch::Approx(0.44f));
        REQUIRE(tp.segment(1).feature == vcl::Toolpathf::FeatureType::BRIDGE);
        REQUIRE(tp.filamentCount() == 1);
        REQUIRE(tp.filament(0).color == vcl::Color(0x11, 0x22, 0x33, 255));
    }
}

TEST_CASE("Load G-code G2/G3 circular arcs", "[io][gcode]")
{
    SECTION("Quarter circle CCW (G3) and CW (G2) with I/J")
    {
        std::istringstream ss(
            "G90\n"
            "M83\n"
            "; FEATURE: Outer wall\n"
            "G0 X10 Y0 Z0.2\n"
            "G3 X0 Y10 I-10 J0 E1.0 F1800\n"
            "G2 X10 Y0 I0 J-10 E1.0\n");

        vcl::GCodeLoadSettings settings;
        settings.arcTessellationLength = 0.5f;

        vcl::Toolpathd tp = vcl::loadGCode<vcl::Toolpathd>(ss, settings);

        REQUIRE(tp.layerCount() == 1);
        REQUIRE(tp.segmentCount() > 10);

        // First half: CCW from (10, 0) to (0, 10) around (0, 0)
        // Second half: CW from (0, 10) back to (10, 0) around (0, 0)
        REQUIRE(tp.segment(0).p0 == vcl::Point3d(10.0, 0.0, 0.2));
        REQUIRE(
            tp.segment(tp.segmentCount() - 1).p1 ==
            vcl::Point3d(10.0, 0.0, 0.2));

        double totalLen = 0.0;
        for (const auto& seg : tp.segments()) {
            REQUIRE(seg.feature == vcl::Toolpathd::FeatureType::OUTER_WALL);
            REQUIRE(seg.p0.z() == Catch::Approx(0.2));
            REQUIRE(seg.p1.z() == Catch::Approx(0.2));
            // Every endpoint must lie on the circle of radius 10 centered at (0,0)
            REQUIRE(std::hypot(seg.p0.x(), seg.p0.y()) == Catch::Approx(10.0).margin(1e-6));
            REQUIRE(std::hypot(seg.p1.x(), seg.p1.y()) == Catch::Approx(10.0).margin(1e-6));
            // Both arcs stay in the first quadrant (x >= 0, y >= 0)
            REQUIRE(seg.p1.x() >= -1e-6);
            REQUIRE(seg.p1.y() >= -1e-6);
            totalLen += seg.length();
        }
        // Total length of two quarter-circles of radius 10 is pi * 10
        REQUIRE(totalLen == Catch::Approx(std::numbers::pi * 10.0).epsilon(0.01));
    }

    SECTION("Full circle (p0 == p1) and helical multi-turn spiral (P parameter)")
    {
        std::istringstream ss(
            "G90\n"
            "M83\n"
            "G0 X5 Y0 Z0.2\n"
            "G3 I-5 J0 E2.0\n"
            "G91\n"
            "G3 Z0.4 I1.217 J0 P2 F60000\n"
            "G90\n"
            "G1 X10 Y0 E0.5\n");

        vcl::GCodeLoadSettings settings;
        settings.arcTessellationLength = 0.25f;
        settings.includeTravel         = true;

        vcl::Toolpathd tp = vcl::loadGCode<vcl::Toolpathd>(ss, settings);

        double circleLen = 0.0;
        double spiralXY  = 0.0;
        double maxSpiralZ = 0.0;
        for (const auto& seg : tp.segments()) {
            if (seg.isExtrusion() && seg.p0.z() == Catch::Approx(0.2)) {
                REQUIRE(
                    std::hypot(seg.p1.x(), seg.p1.y()) ==
                    Catch::Approx(5.0).margin(1e-6));
                circleLen += seg.length();
            }
            else if (seg.isTravel() && seg.p0.z() >= 0.2 - 1e-6 &&
                     seg.p1.z() > seg.p0.z()) {
                spiralXY += std::hypot(
                    seg.p1.x() - seg.p0.x(), seg.p1.y() - seg.p0.y());
                maxSpiralZ = std::max(maxSpiralZ, seg.p1.z());
            }
        }

        // Full circle of radius 5 has circumference 2*pi*5
        REQUIRE(
            circleLen ==
            Catch::Approx(2.0 * std::numbers::pi * 5.0).epsilon(0.01));
        // 2-turn spiral of radius 1.217 has XY length 2 * 2*pi * 1.217
        REQUIRE(
            spiralXY ==
            Catch::Approx(4.0 * std::numbers::pi * 1.217).epsilon(0.02));
        REQUIRE(maxSpiralZ == Catch::Approx(0.6));

        // Final G1 starts at (5, 0, 0.6) and ends at (10, 0, 0.6)
        const auto& lastSeg = tp.segment(tp.segmentCount() - 1);
        REQUIRE(lastSeg.p0.x() == Catch::Approx(5.0));
        REQUIRE(lastSeg.p0.y() == Catch::Approx(0.0));
        REQUIRE(lastSeg.p0.z() == Catch::Approx(0.6));
        REQUIRE(lastSeg.p1.x() == Catch::Approx(10.0));
        REQUIRE(lastSeg.p1.y() == Catch::Approx(0.0));
        REQUIRE(lastSeg.p1.z() == Catch::Approx(0.6));
    }

    SECTION("R-mode arcs (positive minor arc and negative major arc)")
    {
        std::istringstream ss(
            "G90\n"
            "M83\n"
            "G0 X10 Y0 Z0.2\n"
            "G3 X0 Y10 R10 E1.0\n"
            "G0 X10 Y0 Z0.4\n"
            "G3 X0 Y10 R-10 E3.0\n");

        vcl::GCodeLoadSettings settings;
        settings.arcTessellationLength = 0.5f;

        vcl::Toolpathd tp = vcl::loadGCode<vcl::Toolpathd>(ss, settings);
        REQUIRE(tp.layerCount() == 2);

        double minorLen = 0.0;
        for (const auto& seg : tp.layerSegments(0)) {
            REQUIRE(
                std::hypot(seg.p1.x(), seg.p1.y()) ==
                Catch::Approx(10.0).margin(1e-6));
            minorLen += seg.length();
        }
        REQUIRE(
            minorLen ==
            Catch::Approx(0.5 * std::numbers::pi * 10.0).epsilon(0.01));

        double majorLen = 0.0;
        for (const auto& seg : tp.layerSegments(1)) {
            // Center of major CCW arc from (10,0) to (0,10) with R=-10 is (10,10)
            REQUIRE(
                std::hypot(seg.p1.x() - 10.0, seg.p1.y() - 10.0) ==
                Catch::Approx(10.0).margin(1e-6));
            majorLen += seg.length();
        }
        REQUIRE(
            majorLen ==
            Catch::Approx(1.5 * std::numbers::pi * 10.0).epsilon(0.01));
    }
}

#ifdef VCLIB_WITH_MINIZ
TEST_CASE("Load G-code from .gcode.3mf archives via miniz", "[io][gcode][3mf]")
{
    REQUIRE(vcl::loadGCodeFormats().contains(vcl::FileFormat("3mf")));

    TempDirGuard tmpDir("vclib_test_gcode_3mf");

    SECTION("Synthetic multi-plate .gcode.3mf archive and error handling")
    {
        const std::string plate1 =
            "G90\n"
            "M83\n"
            "; filament_colour = #FF0000\n"
            "; CHANGE_LAYER\n"
            "; Z_HEIGHT: 0.2\n"
            "; FEATURE: Outer wall\n"
            "G0 X0 Y0 Z0.2\n"
            "G1 X10 Y0 E0.5\n";

        const std::string plate2 =
            "G90\n"
            "M83\n"
            "; CHANGE_LAYER\n"
            "; Z_HEIGHT: 0.3\n"
            "; FEATURE: Sparse infill\n"
            "G0 X0 Y0 Z0.3\n"
            "G1 X0 Y20 E1.0\n";

        const std::string archivePath =
            (tmpDir.path / "synthetic.gcode.3mf").string();

        mz_zip_archive zip {};
        REQUIRE(mz_zip_writer_init_file(&zip, archivePath.c_str(), 0));
        REQUIRE(mz_zip_writer_add_mem(
            &zip,
            "Metadata/plate_1.gcode",
            plate1.data(),
            plate1.size(),
            MZ_DEFAULT_COMPRESSION));
        REQUIRE(mz_zip_writer_add_mem(
            &zip,
            "Metadata/plate_2.gcode",
            plate2.data(),
            plate2.size(),
            MZ_DEFAULT_COMPRESSION));
        REQUIRE(mz_zip_writer_finalize_archive(&zip));
        REQUIRE(mz_zip_writer_end(&zip));

        // Default plateIndex == 1
        vcl::Toolpathf tp1 = vcl::loadGCode(archivePath);
        REQUIRE(tp1.segmentCount() == 1);
        REQUIRE(tp1.segment(0).p1 == vcl::Point3f(10.0f, 0.0f, 0.2f));
        REQUIRE(
            tp1.segment(0).feature == vcl::Toolpathf::FeatureType::OUTER_WALL);
        REQUIRE(tp1.filamentCount() == 1);
        REQUIRE(tp1.filament(0).color == vcl::Color::Red);

        // Explicit plateIndex == 2
        vcl::GCodeLoadSettings s2;
        s2.plateIndex      = 2;
        vcl::Toolpathf tp2 = vcl::loadGCode(archivePath, s2);
        REQUIRE(tp2.segmentCount() == 1);
        REQUIRE(tp2.segment(0).p1 == vcl::Point3f(0.0f, 20.0f, 0.3f));
        REQUIRE(
            tp2.segment(0).feature ==
            vcl::Toolpathf::FeatureType::SPARSE_INFILL);

        // Missing plateIndex == 3
        vcl::GCodeLoadSettings s3;
        s3.plateIndex = 3;
        REQUIRE_THROWS_AS(
            vcl::loadGCode(archivePath, s3), vcl::MalformedFileException);

        // Nonexistent .3mf file
        REQUIRE_THROWS_AS(
            vcl::loadGCode((tmpDir.path / "missing.gcode.3mf").string()),
            vcl::CannotOpenFileException);

        // Corrupted .3mf file
        const std::string badPath = (tmpDir.path / "corrupt.3mf").string();
        {
            std::ofstream out(badPath, std::ios::binary);
            out << "not a valid zip archive";
        }
        REQUIRE_THROWS_AS(
            vcl::loadGCode(badPath), vcl::MalformedFileException);
    }

#ifdef VCLIB_ASSETS_PATH
    SECTION("Mesh-only 3MF throws MalformedFileException")
    {
        const std::string meshOnly3mf =
            std::string(VCLIB_ASSETS_PATH) + "/example_meshes/box.3mf";
        if (std::filesystem::exists(meshOnly3mf)) {
            REQUIRE_THROWS_AS(
                vcl::loadGCode(meshOnly3mf), vcl::MalformedFileException);
        }
    }

    SECTION("Real Bambu Studio asset (bunny.gcode.3mf)")
    {
        const std::string bunnyPath =
            std::string(VCLIB_ASSETS_PATH) + "/gcode/bunny.gcode.3mf";
        if (std::filesystem::exists(bunnyPath)) {
            vcl::Toolpathf tp = vcl::loadGCode(bunnyPath);

            REQUIRE(tp.filamentCount() == 6);
            REQUIRE(tp.filament(0).color == vcl::Color(0x00, 0x56, 0xB8, 255));
            REQUIRE(tp.filament(0).type == "PLA");
            REQUIRE(tp.filament(1).color == vcl::Color(0x00, 0x00, 0x00, 255));
            REQUIRE(tp.filament(2).color == vcl::Color(0xFF, 0xFF, 0xFF, 255));

            REQUIRE(tp.layerCount() >= 560);
            REQUIRE(tp.layerCount() <= 575);
            REQUIRE(tp.segmentCount() > 100000);
            REQUIRE_FALSE(tp.boundingBox().isNull());
            REQUIRE(
                tp.boundingBox().max().z() == Catch::Approx(45.62f).margin(0.5f));

            bool hasOuterWall = false;
            bool hasInnerWall = false;
            bool hasInfill    = false;
            bool hasBrim      = false;
            bool hasSupport   = false;
            bool hasTop       = false;
            bool hasBottom    = false;
            bool hasBridge    = false;
            for (const auto& seg : tp.segments()) {
                using FT = vcl::Toolpathf::FeatureType;
                switch (seg.feature) {
                case FT::OUTER_WALL: hasOuterWall = true; break;
                case FT::INNER_WALL: hasInnerWall = true; break;
                case FT::SPARSE_INFILL: hasInfill = true; break;
                case FT::BRIM: hasBrim = true; break;
                case FT::SUPPORT: hasSupport = true; break;
                case FT::TOP_SURFACE: hasTop = true; break;
                case FT::BOTTOM_SURFACE: hasBottom = true; break;
                case FT::BRIDGE: hasBridge = true; break;
                default: break;
                }
            }
            REQUIRE(hasOuterWall);
            REQUIRE(hasInnerWall);
            REQUIRE(hasInfill);
            REQUIRE(hasBrim);
            REQUIRE(hasSupport);
            REQUIRE(hasTop);
            REQUIRE(hasBottom);
            REQUIRE(hasBridge);
        }
    }
#endif
}
#endif // VCLIB_WITH_MINIZ
