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

        // The node transform maps the camera local space (looking down -Z,
        // with Y up and X right) to world space: the inverse of the view
        // matrix, whose frame is orthonormal also when the up vector is not
        // perpendicular to the view direction.
        const Matrix44d camToWorld =
            cam.viewMatrix().template cast<double>().inverse();
        fastgltf::math::nmat4x4 mat;
        for (uint c = 0; c < 4; ++c) {
            for (uint r = 0; r < 4; ++r) {
                mat.col(c)[r] = static_cast<fastgltf::num>(camToWorld(r, c));
            }
        }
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
