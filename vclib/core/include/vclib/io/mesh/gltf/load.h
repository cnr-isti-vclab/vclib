// VCLib - Visual Computing Library
// Copyright (C) 2021-2027 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IO_MESH_GLTF_LOAD_H
#define VCL_IO_MESH_GLTF_LOAD_H

#include <vclib/io/exceptions.h>
#include <vclib/io/file_info.h>
#include <vclib/io/mesh/settings.h>

#include "detail/info.h"
#include "detail/load_mesh.h"

#include <cstddef>
#include <filesystem>
#include <string>

namespace vcl {

namespace detail {

template<Matrix44Concept MatrixType, LoggerConcept LogType>
void loadGltfMeshesWhileTraversingNodes(
    const fastgltf::Asset&       asset,
    const std::filesystem::path& basePath,
    auto&                        currentMeshIt,
    auto&                        currentInfoIt,
    MatrixType                   currentMatrix,
    std::size_t                  currentNode,
    const LoadSettings&          settings,
    LogType&                     log)
{
    currentMatrix =
        currentMatrix * gltfCurrentNodeMatrix<MatrixType>(asset, currentNode);

    if (asset.nodes[currentNode].meshIndex.has_value()) {
        const std::size_t meshid = *asset.nodes[currentNode].meshIndex;
        gltfLoadMesh(
            *currentMeshIt,
            *currentInfoIt,
            asset.meshes[meshid],
            asset,
            basePath,
            currentMatrix,
            settings,
            log);

        ++currentMeshIt;
        ++currentInfoIt;
    }
    // for each child
    for (std::size_t c : asset.nodes[currentNode].children) {
        // visit child
        loadGltfMeshesWhileTraversingNodes(
            asset,
            basePath,
            currentMeshIt,
            currentInfoIt,
            currentMatrix,
            c,
            settings,
            log);
    }
}

template<MeshConcept MeshType, LoggerConcept LogType>
void loadGltf(
    const fastgltf::Asset&       asset,
    std::vector<MeshType>&       meshes,
    std::vector<MeshInfo>&       infos,
    const std::filesystem::path& basePath = {},
    const LoadSettings&          settings = LoadSettings(),
    LogType&                     log      = nullLogger)
{
    uint nMeshes = gltfMeshCount(asset);

    const auto identityMatrix = [] {
        if constexpr (HasTransformMatrix<MeshType>) {
            using M = typename MeshType::TransformMatrixType;
            return M(M::Identity());
        }
        else {
            using M = Matrix44<ScalarType<MeshType>>;
            return M(M::Identity());
        }
    }();

    meshes.resize(nMeshes);
    infos.resize(nMeshes);

    log.startProgress("Reading meshes", nMeshes);

    auto mit = meshes.begin();
    auto iit = infos.begin();

    for (std::size_t s = 0; s < asset.scenes.size(); ++s) {
        const fastgltf::Scene& scene = asset.scenes[s];
        for (std::size_t n = 0; n < scene.nodeIndices.size(); ++n) {
            loadGltfMeshesWhileTraversingNodes(
                asset,
                basePath,
                mit,
                iit,
                identityMatrix,
                scene.nodeIndices[n],
                settings,
                log);

            log.progress(static_cast<uint>(s * scene.nodeIndices.size() + n));
        }
    }

    log.endProgress();
}

} // namespace detail

template<MeshConcept MeshType, LoggerConcept LogType = NullLogger>
void loadGltf(
    std::vector<MeshType>& m,
    const std::string&     filename,
    std::vector<MeshInfo>& loadedInfo,
    const LoadSettings&    settings = LoadSettings(),
    LogType&               log      = nullLogger)
{
    // Determine the file format from the filename extension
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
        throw CannotOpenFileException(
            "Failed to load glTF file: " + filename + "\n" +
            std::string(fastgltf::getErrorMessage(data.error())));
    }

    constexpr auto supportedExtensions =
        fastgltf::Extensions::KHR_materials_anisotropy |
        fastgltf::Extensions::KHR_materials_clearcoat |
        fastgltf::Extensions::KHR_materials_emissive_strength |
        fastgltf::Extensions::KHR_materials_specular;

    fastgltf::Parser parser(supportedExtensions);
    auto             asset = parser.loadGltf(
        data.get(), basePath, fastgltf::Options::LoadExternalBuffers);
    if (asset.error() != fastgltf::Error::None) {
        throw CannotOpenFileException(
            "Failed to parse glTF file: " + filename + "\n" +
            std::string(fastgltf::getErrorMessage(asset.error())));
    }

    detail::loadGltf(asset.get(), m, loadedInfo, basePath, settings, log);
}

template<MeshConcept MeshType, LoggerConcept LogType = NullLogger>
void loadGltf(
    MeshType&           m,
    const std::string&  filename,
    MeshInfo&           loadedInfo,
    const LoadSettings& settings = LoadSettings(),
    LogType&            log      = nullLogger)
{
    std::vector<MeshType> meshes;
    std::vector<MeshInfo> infos;
    loadGltf(meshes, filename, infos, settings, log);

    if (!meshes.empty()) {
        m          = std::move(meshes.front());
        loadedInfo = std::move(infos.front());
        for (std::size_t i = 1; i < meshes.size(); ++i) {
            m.append(std::move(meshes[i]));
            // todo manage infos
        }
    }
}

} // namespace vcl

#endif // VCL_IO_MESH_GLTF_LOAD_H
