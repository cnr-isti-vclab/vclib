// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include "common.h"

#include <vclib/io.h>
#include <vclib/space.h>

#include <catch2/catch_approx.hpp>
#include <catch2/catch_template_test_macros.hpp>
#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <filesystem>
#include <fstream>
#include <numbers>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

template<typename CameraType>
void checkCameraEqual(
    const CameraType& actual,
    const CameraType& expected,
    double            tol = 1e-4)
{
    using PointType = typename CameraType::PointType;

    REQUIRE(actual.projectionMode() == expected.projectionMode());

    if (expected.projectionMode() ==
        CameraType::ProjectionMode::PERSPECTIVE) {
        REQUIRE(
            actual.fieldOfView() ==
            Catch::Approx(expected.fieldOfView()).margin(tol));
    }
    else {
        REQUIRE(
            actual.verticalHeight() ==
            Catch::Approx(expected.verticalHeight()).margin(tol));
    }

    REQUIRE(
        actual.aspectRatio() ==
        Catch::Approx(expected.aspectRatio()).margin(tol));
    REQUIRE(
        actual.nearPlane() == Catch::Approx(expected.nearPlane()).margin(tol));
    REQUIRE(
        actual.farPlane() == Catch::Approx(expected.farPlane()).margin(tol));

    REQUIRE(actual.eye().isApprox(expected.eye(), tol));

    PointType actualForward = (actual.center() - actual.eye()).normalized();
    PointType expectedForward =
        (expected.center() - expected.eye()).normalized();
    REQUIRE(actualForward.isApprox(expectedForward, tol));
    REQUIRE(actual.up().normalized().isApprox(expected.up().normalized(), tol));
}

template<typename CameraType>
CameraType makeOrthonormalCamera(
    typename CameraType::ProjectionMode mode,
    const typename CameraType::PointType& eye,
    const typename CameraType::PointType& center,
    const typename CameraType::PointType& approxUp)
{
    using PointType = typename CameraType::PointType;

    PointType forward = (center - eye).normalized();
    PointType right   = forward.cross(approxUp).normalized();
    PointType up      = right.cross(forward).normalized();

    CameraType cam;
    cam.projectionMode() = mode;
    cam.eye()            = eye;
    cam.center()         = center;
    cam.up()             = up;
    return cam;
}

} // namespace

TEMPLATE_TEST_CASE(
    "Load and save glTF cameras",
    "[io][camera][gltf]",
    vcl::Camera<float>,
    vcl::Camera<double>)
{
    using CameraType = TestType;
    using Scalar     = typename CameraType::ScalarType;
    using PointType  = typename CameraType::PointType;

    const double tol = 1e-4;

    SECTION("Load Cameras.gltf (perspective and orthographic)")
    {
        const std::string filename =
            VCLIB_EXAMPLE_MESHES_PATH "/gltf/Cameras/Cameras.gltf";

        auto cams = vcl::loadCameras<CameraType>(filename);
        REQUIRE(cams.size() == 2);

        // Camera 0: perspective
        {
            const auto& c = cams[0];
            REQUIRE(
                c.projectionMode() ==
                CameraType::ProjectionMode::PERSPECTIVE);
            REQUIRE(
                c.fieldOfView() ==
                Catch::Approx(0.7 * 180.0 / std::numbers::pi).margin(tol));
            REQUIRE(c.aspectRatio() == Catch::Approx(1.0).margin(tol));
            REQUIRE(c.nearPlane() == Catch::Approx(0.01).margin(tol));
            REQUIRE(c.farPlane() == Catch::Approx(100.0).margin(tol));
            REQUIRE(c.eye().isApprox(PointType(0.5, 0.5, 3.0), tol));
            REQUIRE((c.center() - c.eye())
                        .normalized()
                        .isApprox(PointType(0.0, 0.0, -1.0), tol));
            REQUIRE(c.up().isApprox(PointType(0.0, 1.0, 0.0), tol));
        }

        // Camera 1: orthographic
        {
            const auto& c = cams[1];
            REQUIRE(c.projectionMode() == CameraType::ProjectionMode::ORTHO);
            REQUIRE(c.verticalHeight() == Catch::Approx(4.0).margin(tol));
            REQUIRE(c.aspectRatio() == Catch::Approx(1.0).margin(tol));
            REQUIRE(c.nearPlane() == Catch::Approx(0.01).margin(tol));
            REQUIRE(c.farPlane() == Catch::Approx(100.0).margin(tol));
            REQUIRE(c.eye().isApprox(PointType(0.1, 0.5, 3.0), tol));
            REQUIRE((c.center() - c.eye())
                        .normalized()
                        .isApprox(PointType(0.0, 0.0, -1.0), tol));
            REQUIRE(c.up().isApprox(PointType(0.0, 1.0, 0.0), tol));
        }

        auto firstCam = vcl::loadCamera<CameraType>(filename);
        checkCameraEqual(firstCam, cams[0], tol);

        auto secondCam = vcl::loadCameraGltf<CameraType>(filename, 1);
        checkCameraEqual(secondCam, cams[1], tol);

        REQUIRE_THROWS_AS(
            vcl::loadCameraGltf<CameraType>(filename, 2), std::out_of_range);
    }

    SECTION("Load camera.gltf (4x4 matrix node)")
    {
        const std::string filename =
            VCLIB_EXAMPLE_MESHES_PATH "/gltf/camera.gltf";

        auto cam = vcl::loadCamera<CameraType>(filename);

        REQUIRE(
            cam.projectionMode() == CameraType::ProjectionMode::PERSPECTIVE);
        REQUIRE(
            cam.fieldOfView() ==
            Catch::Approx(0.7853981633974483 * 180.0 / std::numbers::pi)
                .margin(tol));
        REQUIRE(
            cam.aspectRatio() ==
            Catch::Approx(1.6289592760180995).margin(tol));
        REQUIRE(
            cam.nearPlane() == Catch::Approx(0.003815311004049344).margin(tol));
        REQUIRE(
            cam.farPlane() == Catch::Approx(38.15311004049344).margin(tol));

        REQUIRE(cam.eye().isApprox(
            PointType(
                Scalar(-3.0640711784362793),
                Scalar(0.46217966079711914),
                Scalar(2.2983086109161377)),
            tol));

        // Node Z column is (-0.771094..., 0.116402..., 0.625990...),
        // camera forward is -Z
        REQUIRE((cam.center() - cam.eye())
                    .normalized()
                    .isApprox(
                        PointType(
                            Scalar(0.7710942625999451),
                            Scalar(-0.11640218645334244),
                            Scalar(-0.6259905695915222)),
                        tol));
        REQUIRE(cam.up().isApprox(
            PointType(
                Scalar(0.09037138521671295),
                Scalar(0.9932021498680115),
                Scalar(-0.07336539775133133)),
            tol));
    }

    SECTION("Load camera with TRS rotation")
    {
        GltfTestTempDirGuard tmpDir("vclib_test_camera_trs");
        const auto   gltfPath = tmpDir.path / "trs_camera.gltf";

        // +90 deg around Y rotates local forward (0, 0, -1) to (-1, 0, 0)
        const double s = std::sin(std::numbers::pi / 4.0);
        const double c = std::cos(std::numbers::pi / 4.0);

        {
            std::ofstream os(gltfPath);
            os << "{\n"
                  "  \"asset\": { \"version\": \"2.0\" },\n"
                  "  \"scene\": 0,\n"
                  "  \"scenes\": [ { \"nodes\": [ 0 ] } ],\n"
                  "  \"cameras\": [ {\n"
                  "    \"type\": \"perspective\",\n"
                  "    \"perspective\": {\n"
                  "      \"aspectRatio\": 1.5,\n"
                  "      \"yfov\": 0.8,\n"
                  "      \"znear\": 0.1,\n"
                  "      \"zfar\": 50.0\n"
                  "    }\n"
                  "  } ],\n"
                  "  \"nodes\": [ {\n"
                  "    \"camera\": 0,\n"
                  "    \"translation\": [ 1.0, 2.0, 3.0 ],\n"
                  "    \"rotation\": [ 0.0, "
               << s << ", 0.0, " << c
               << " ],\n"
                  "    \"scale\": [ 1.0, 1.0, 1.0 ]\n"
                  "  } ]\n"
                  "}\n";
        }

        auto cam = vcl::loadCamera<CameraType>(gltfPath.string());
        REQUIRE(cam.eye().isApprox(PointType(1.0, 2.0, 3.0), tol));
        REQUIRE((cam.center() - cam.eye())
                    .normalized()
                    .isApprox(PointType(-1.0, 0.0, 0.0), tol));
        REQUIRE(cam.up().isApprox(PointType(0.0, 1.0, 0.0), tol));
        REQUIRE(cam.aspectRatio() == Catch::Approx(1.5).margin(tol));
    }

    SECTION("Save and reload single and multiple cameras (.gltf and .glb)")
    {
        GltfTestTempDirGuard tmpDir("vclib_test_camera_roundtrip");

        auto perspCam = makeOrthonormalCamera<CameraType>(
            CameraType::ProjectionMode::PERSPECTIVE,
            PointType(2.0, 1.0, 4.0),
            PointType(0.0, 0.5, 0.0),
            PointType(0.0, 1.0, 0.0));
        perspCam.fieldOfView() = Scalar(42.5);
        perspCam.aspectRatio() = Scalar(16.0 / 9.0);
        perspCam.nearPlane()   = Scalar(0.05);
        perspCam.farPlane()    = Scalar(250.0);

        auto orthoCam = makeOrthonormalCamera<CameraType>(
            CameraType::ProjectionMode::ORTHO,
            PointType(-1.0, 3.0, 2.0),
            PointType(0.0, 0.0, 0.0),
            PointType(0.0, 1.0, 0.0));
        orthoCam.verticalHeight() = Scalar(6.5);
        orthoCam.aspectRatio()    = Scalar(4.0 / 3.0);
        orthoCam.nearPlane()      = Scalar(0.1);
        orthoCam.farPlane()       = Scalar(150.0);

        for (const std::string& ext : {".gltf", ".glb"}) {
            const std::string singleFile =
                (tmpDir.path / ("single" + ext)).string();
            vcl::saveCamera(perspCam, singleFile);
            auto reloadedSingle = vcl::loadCamera<CameraType>(singleFile);
            checkCameraEqual(reloadedSingle, perspCam, tol);

            const std::string multiFile =
                (tmpDir.path / ("multi" + ext)).string();
            std::vector<CameraType> cameras = {perspCam, orthoCam};
            vcl::saveCameras(cameras, multiFile);
            auto reloadedMulti = vcl::loadCameras<CameraType>(multiFile);
            REQUIRE(reloadedMulti.size() == 2);
            checkCameraEqual(reloadedMulti[0], perspCam, tol);
            checkCameraEqual(reloadedMulti[1], orthoCam, tol);
        }
    }

    SECTION("Unsupported format throws UnknownFileFormatException")
    {
        REQUIRE_THROWS_AS(
            vcl::loadCamera<CameraType>("unsupported.txt"),
            vcl::UnknownFileFormatException);
        REQUIRE_THROWS_AS(
            vcl::saveCamera(CameraType(), "unsupported.txt"),
            vcl::UnknownFileFormatException);
    }
}
