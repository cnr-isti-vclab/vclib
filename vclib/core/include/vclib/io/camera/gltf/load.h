// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IO_CAMERA_GLTF_LOAD_H
#define VCL_IO_CAMERA_GLTF_LOAD_H

#include <vclib/io/exceptions.h>
#include <vclib/io/file_info.h>

#include <vclib/space/core.h>

#include <fastgltf/core.hpp>
#include <fastgltf/tools.hpp>
#include <fastgltf/types.hpp>

#include <cassert>
#include <filesystem>
#include <numbers>
#include <stdexcept>
#include <string>
#include <variant>
#include <vector>

namespace vcl {

// Internal helper to load the glTF asset once (no duplication).
namespace detail {

inline fastgltf::Asset loadFastGltfCameraAsset(const std::string& filename)
{
    const std::string ext = toLower(FileInfo::extension(filename));
    if (ext != ".gltf" && ext != ".glb") {
        throw UnknownFileFormatException(ext);
    }

    const std::filesystem::path filePath(filename);
    const std::filesystem::path basePath = filePath.has_parent_path() ?
                                               filePath.parent_path() :
                                               std::filesystem::path(".");

    auto data = fastgltf::GltfDataBuffer::FromPath(filePath);
    if (data.error() != fastgltf::Error::None) {
        throw std::runtime_error(
            "Failed to load glTF cameras (" + filename +
            "): " + std::string(fastgltf::getErrorMessage(data.error())));
    }

    fastgltf::Parser parser;
    auto asset = parser.loadGltf(data.get(), basePath, fastgltf::Options::None);
    if (asset.error() != fastgltf::Error::None) {
        throw std::runtime_error(
            "Failed to parse glTF cameras (" + filename +
            "): " + std::string(fastgltf::getErrorMessage(asset.error())));
    }

    return std::move(asset.get());
}

} // namespace detail

// Load all cameras from a glTF file.
template<CameraConcept CameraType = Camera<float>>
inline std::vector<CameraType> loadCamerasGltf(const std::string& filename)
{
    using Scalar          = typename CameraType::ScalarType;
    fastgltf::Asset asset = detail::loadFastGltfCameraAsset(filename);

    std::vector<CameraType> cams;
    cams.reserve(asset.cameras.size());

    for (std::size_t cameraIdx = 0; cameraIdx < asset.cameras.size();
         ++cameraIdx) {
        const fastgltf::Camera& gltfCamera = asset.cameras[cameraIdx];
        CameraType              camera;

        if (const auto* persp = std::get_if<fastgltf::Camera::Perspective>(
                &gltfCamera.camera)) {
            camera.projectionMode() = CameraType::ProjectionMode::PERSPECTIVE;
            camera.fieldOfView() =
                static_cast<Scalar>(persp->yfov * 180.0 / std::numbers::pi);
            if (persp->aspectRatio.has_value()) {
                camera.aspectRatio() = static_cast<Scalar>(*persp->aspectRatio);
            }
            camera.nearPlane() = static_cast<Scalar>(persp->znear);
            if (persp->zfar.has_value()) {
                camera.farPlane() = static_cast<Scalar>(*persp->zfar);
            }
        }
        else if (
            const auto* ortho = std::get_if<fastgltf::Camera::Orthographic>(
                &gltfCamera.camera)) {
            camera.projectionMode() = CameraType::ProjectionMode::ORTHO;
            camera.verticalHeight() = static_cast<Scalar>(ortho->ymag * 2.0);
            camera.aspectRatio() =
                static_cast<Scalar>(ortho->xmag / ortho->ymag);
            camera.nearPlane() = static_cast<Scalar>(ortho->znear);
            camera.farPlane()  = static_cast<Scalar>(ortho->zfar);
        }

        bool foundNode = false;
        for (const auto& node : asset.nodes) {
            if (node.cameraIndex.has_value() &&
                *node.cameraIndex == cameraIdx) {
                const fastgltf::math::nmat4x4 fmat =
                    fastgltf::getTransformMatrix(node);

                vcl::Matrix44d mat;
                for (uint c = 0; c < 4; ++c) {
                    for (uint r = 0; r < 4; ++r) {
                        mat(r, c) = static_cast<double>(fmat.col(c)[r]);
                    }
                }

                typename CameraType::PointType eye(
                    mat(0, 3), mat(1, 3), mat(2, 3));
                camera.eye() = eye;

                typename CameraType::PointType forward(
                    -mat(0, 2), -mat(1, 2), -mat(2, 2));
                forward = forward.normalized();

                typename CameraType::PointType up(
                    mat(0, 1), mat(1, 1), mat(2, 1));
                camera.up() = up.normalized();

                Scalar distance = 1.0;
                camera.center() = eye + forward * distance;
                foundNode       = true;
                break;
            }
        }

        if (!foundNode) {
            // Invalid gltf camera: no node references it.
            throw std::runtime_error(
                "Invalid glTF camera: no node references camera index " +
                std::to_string(cameraIdx));
        }

        cams.push_back(camera);
    }

    assert(cams.size() == asset.cameras.size());
    return cams;
}

// Single camera loader now delegates to the vector version.
template<CameraConcept CameraType = Camera<float>>
inline CameraType loadCameraGltf(
    const std::string& filename,
    uint               cameraIdx = 0)
{
    auto cams = loadCamerasGltf<CameraType>(filename);
    if (cameraIdx >= cams.size())
        throw std::out_of_range(
            "Camera index " + std::to_string(cameraIdx) +
            " is out of range. Total cameras: " + std::to_string(cams.size()));
    return cams[cameraIdx];
}

} // namespace vcl

#endif // VCL_IO_CAMERA_GLTF_LOAD_H
