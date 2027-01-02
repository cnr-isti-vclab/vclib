// VCLib - Visual Computing Library
// Copyright (C) 2021-2027 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IO_MESH_PLY_DETAIL_EXTRA_H
#define VCL_IO_MESH_PLY_DETAIL_EXTRA_H

#include "header.h"

#include <vclib/io/image.h>
#include <vclib/io/mesh/settings.h>
#include <vclib/io/read.h>

#include <vclib/mesh.h>
#include <vclib/space/core.h>

#include <map>

namespace vcl::detail {

template<MeshConcept MeshType, LoggerConcept LogType = NullLogger>
void addMaterialsFromHeaderTextures(
    const PlyHeader& header,
    MeshType&        mesh,
    LogType&         log = nullLogger)
{
    if constexpr (HasMaterials<MeshType>) {
        for (const std::string& str : header.textureFileNames()) {
            Material mat;
            mat.name() = FileInfo::fileNameWithExtension(str);
            mat.baseColorTextureDescriptor().path() = str;
            mesh.pushMaterial(mat);
        }
    }
}

template<MeshConcept MeshType>
void addTexturesToHeader(
    PlyHeader&                                header,
    const MeshType&                           mesh,
    bool                                      saveTextureImages = false,
    const std::map<std::string, std::string>& savedTexturePaths = {})
{
    if constexpr (HasMaterials<MeshType>) {
        for (const Material& mat : mesh.materials()) {
            header.pushTextureFileName(resolveTexturePathForExport(
                mat.baseColorTextureDescriptor(),
                saveTextureImages,
                savedTexturePaths));
        }
    }
}

template<LoggerConcept LogType>
void readPlyUnknownElement(
    std::istream&    file,
    const PlyHeader& header,
    PlyElement       el,
    LogType&         log)
{
    log.startProgress("Reading unknown elements", el.elementCount);

    if (header.format() == ply::ASCII) {
        for (uint i = 0; i < el.elementCount; ++i) {
            readAndTokenizeNextNonEmptyLine(file);
            log.progress(i);
        }
    }
    else {
        for (uint i = 0; i < el.elementCount; ++i) {
            for (const PlyProperty& p : el.properties) {
                if (p.list) {
                    uint s = io::readPrimitiveType<int>(file, p.listSizeType);
                    for (uint i = 0; i < s; ++i)
                        io::readPrimitiveType<int>(file, p.type);
                }
                else {
                    io::readPrimitiveType<int>(file, p.type);
                }
            }
            log.progress(i);
        }
    }

    log.endProgress();
}

template<MeshConcept MeshType, LoggerConcept LogType = NullLogger>
void readPlyMaterialIndexPostProcessing(
    MeshType&           mesh,
    MeshInfo&           loadedInfo,
    const LoadSettings& settings)
{
    if constexpr (HasMaterials<MeshType>) {
        if (mesh.materialCount() > 0) {
            if (loadedInfo.hasVertexTexCoord() &&
                !loadedInfo.hasVertexMaterialIndex()) {
                if constexpr (HasVertexMaterialIndex<MeshType>) {
                    if (settings.enableOptionalComponents) {
                        enableIfVertexMaterialIndexOptional(mesh);
                        loadedInfo.setVertexMaterialIndex();
                    }
                    if (loadedInfo.hasVertexMaterialIndex()) {
                        for (auto v : mesh.vertices()) {
                            v.materialIndex() = 0;
                        }
                    }
                }
            }
            if (loadedInfo.hasFaceWedgeTexCoords() &&
                !loadedInfo.hasFaceMaterialIndex()) {
                if constexpr (HasFaceMaterialIndex<MeshType>) {
                    if (settings.enableOptionalComponents) {
                        enableIfFaceMaterialIndexOptional(mesh);
                        loadedInfo.setFaceMaterialIndex();
                    }
                    if (loadedInfo.hasFaceMaterialIndex()) {
                        for (auto f : mesh.faces()) {
                            f.materialIndex() = 0;
                        }
                    }
                }
            }
        }
    }
}

} // namespace vcl::detail

#endif // VCL_IO_MESH_PLY_DETAIL_EXTRA_H
