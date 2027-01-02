// VCLib - Visual Computing Library
// Copyright (C) 2021-2027 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IO_MESH_GLTF_CAPABILITY_H
#define VCL_IO_MESH_GLTF_CAPABILITY_H

#include <vclib/io/file_format.h>

#include <vclib/space/complex.h>

namespace vcl {

constexpr FileFormat gltfFileFormat()
{
    return FileFormat(
        std::vector<std::string> {"gltf", "glb"}, "GL Transmission Format");
}

inline MeshInfo gltfFormatCapability()
{
    MeshInfo info;

    info.setPolygonMesh();

    info.setVertices();
    info.setFaces();

    info.setMaterials();

    info.setVertexPosition();
    info.setVertexNormal();
    info.setVertexColor();
    info.setVertexTexCoord();
    info.setVertexMaterialIndex();

    info.setFaceVertexReferences();
    info.setFaceMaterialIndex();

    return info;
}

} // namespace vcl

#endif // VCL_IO_MESH_GLTF_CAPABILITY_H
