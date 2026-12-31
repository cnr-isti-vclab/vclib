// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IO_GLTF_DETAIL_SAVE_ASSET_H
#define VCL_IO_GLTF_DETAIL_SAVE_ASSET_H

#include <vclib/io/exceptions.h>

#include <fastgltf/core.hpp>
#include <fastgltf/exporter.hpp>
#include <fastgltf/types.hpp>

#include <filesystem>
#include <string>

// The parts of a glTF file written the same way by every VCLib glTF writer
// (meshes, cameras).

namespace vcl::detail {

inline static const std::string VCL_GLTF_GENERATOR_NAME =
    "vclib-fastgltf-exporter";

// A glTF 2.0 asset with one default scene, which the writers fill.
inline fastgltf::Asset initFastGltfAsset()
{
    fastgltf::Asset asset;
    asset.assetInfo.version.major = 2;
    asset.assetInfo.version.minor = 0;
    asset.assetInfo.generator     = VCL_GLTF_GENERATOR_NAME;
    asset.scenes.emplace_back();
    asset.defaultScene = 0;
    return asset;
}

// Writes the asset as a binary (.glb) or JSON (.gltf) file.
// Throws CannotOpenFileException if fastgltf cannot write it.
inline void writeFastGltfAsset(
    const fastgltf::Asset& asset,
    const std::string&     filename,
    bool                   isBinary)
{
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
        throw CannotOpenFileException(
            "Failed to save the glTF file " + filename + ": " +
            std::string(fastgltf::getErrorMessage(err)));
    }
}

} // namespace vcl::detail

#endif // VCL_IO_GLTF_DETAIL_SAVE_ASSET_H
