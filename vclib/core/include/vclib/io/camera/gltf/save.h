// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IO_CAMERA_GLTF_SAVE_H
#define VCL_IO_CAMERA_GLTF_SAVE_H

#include <vclib/io/exceptions.h>
#include <vclib/io/file_info.h>

#include <vclib/space/core.h>

#include <fastgltf/core.hpp>
#include <fastgltf/exporter.hpp>
#include <fastgltf/types.hpp>

#include <filesystem>
#include <numbers>
#include <stdexcept>
#include <string>
#include <vector>

namespace vcl {

// Save all cameras to a glTF file.
template<CameraConcept CameraType = Camera<float>>
inline void saveCamerasGltf(
    const std::vector<CameraType>& cameras,
    const std::string&             filename)
{
    const std::string ext = toLower(FileInfo::extension(filename));
    if (ext != ".gltf" && ext != ".glb") {
        throw UnknownFileFormatException(ext);
    }
    const bool isBinary = (ext == ".glb");

    fastgltf::Asset asset;
    asset.assetInfo.version.major = 2;
    asset.assetInfo.version.minor = 0;
    asset.assetInfo.generator     = "vclib-fastgltf-exporter";

    for (std::size_t i = 0; i < cameras.size(); ++i) {
        const auto& cam = cameras[i];

        fastgltf::Camera gltfCam;
        if (cam.projectionMode() == CameraType::ProjectionMode::PERSPECTIVE) {
            fastgltf::Camera::Perspective persp;
            persp.yfov = static_cast<fastgltf::num>(
                cam.fieldOfView() * std::numbers::pi / 180.0);
            persp.aspectRatio = static_cast<fastgltf::num>(cam.aspectRatio());
            persp.znear       = static_cast<fastgltf::num>(cam.nearPlane());
            persp.zfar        = static_cast<fastgltf::num>(cam.farPlane());
            gltfCam.camera    = persp;
        }
        else {
            fastgltf::Camera::Orthographic ortho;
            // ymag is half the vertical height
            ortho.ymag = static_cast<fastgltf::num>(cam.verticalHeight() / 2.0);
            ortho.xmag = static_cast<fastgltf::num>(
                cam.verticalHeight() / 2.0 * cam.aspectRatio());
            ortho.znear    = static_cast<fastgltf::num>(cam.nearPlane());
            ortho.zfar     = static_cast<fastgltf::num>(cam.farPlane());
            gltfCam.camera = ortho;
        }
        asset.cameras.push_back(std::move(gltfCam));

        fastgltf::Node node;
        node.cameraIndex = i;

        // Calculate transformation matrix
        // The camera view is defined by eye, forward, up.
        // For glTF, camera points to -Z, Y is up, X is right in local space.
        // So the node matrix is a transformation from the camera's local space
        // to the world space. Local X maps to Right vector Local Y maps to Up
        // vector Local Z maps to Backward (-Forward) vector Translation is the
        // Eye position.

        auto forward = (cam.center() - cam.eye()).normalized();
        auto up      = cam.up().normalized();
        auto right   = forward.cross(up).normalized();

        fastgltf::math::nmat4x4 mat(1.0f);
        mat.col(0) = {
            static_cast<fastgltf::num>(right.x()),
            static_cast<fastgltf::num>(right.y()),
            static_cast<fastgltf::num>(right.z()),
            static_cast<fastgltf::num>(0)};
        mat.col(1) = {
            static_cast<fastgltf::num>(up.x()),
            static_cast<fastgltf::num>(up.y()),
            static_cast<fastgltf::num>(up.z()),
            static_cast<fastgltf::num>(0)};
        mat.col(2) = {
            static_cast<fastgltf::num>(-forward.x()),
            static_cast<fastgltf::num>(-forward.y()),
            static_cast<fastgltf::num>(-forward.z()),
            static_cast<fastgltf::num>(0)};
        mat.col(3) = {
            static_cast<fastgltf::num>(cam.eye().x()),
            static_cast<fastgltf::num>(cam.eye().y()),
            static_cast<fastgltf::num>(cam.eye().z()),
            static_cast<fastgltf::num>(1)};
        node.transform = mat;

        asset.nodes.push_back(std::move(node));

        if (asset.scenes.empty()) {
            asset.scenes.emplace_back();
            asset.defaultScene = 0;
        }
        asset.scenes[0].nodeIndices.push_back(i);
    }

    fastgltf::FileExporter exporter;
    fastgltf::Error        err = fastgltf::Error::None;
    if (isBinary) {
        err = exporter.writeGltfBinary(asset, std::filesystem::path(filename));
    }
    else {
        err = exporter.writeGltfJson(
            asset,
            std::filesystem::path(filename),
            fastgltf::ExportOptions::PrettyPrintJson);
    }

    if (err != fastgltf::Error::None) {
        throw std::runtime_error(
            "Failed to save glTF cameras to " + filename + ": " +
            std::string(fastgltf::getErrorMessage(err)));
    }
}

template<CameraConcept CameraType = Camera<float>>
inline void saveCameraGltf(
    const CameraType&  camera,
    const std::string& filename)
{
    saveCamerasGltf<CameraType>({camera}, filename);
}

} // namespace vcl

#endif // VCL_IO_CAMERA_GLTF_SAVE_H
