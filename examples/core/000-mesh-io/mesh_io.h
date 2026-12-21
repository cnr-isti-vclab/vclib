// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef MESH_IO_H
#define MESH_IO_H

#include <vclib/io.h>
#include <vclib/meshes.h>

// This example shows how to load and save meshes using the VCLib IO module.
// VCLib supports loading and saving the following mesh formats:
// - OBJ
// - PLY
// - OFF
// - STL

inline auto loadMeshes()
{
    std::println("=== VCLib Example 000: Mesh I/O ===\n");

    /****** Load ******/

    // To load a mesh you can both declare the mesh object and pass it to the
    // load function, or you can create the mesh object using the load function.

    // declare and load:
    vcl::TriMesh mesh0;
    vcl::loadMesh(mesh0, VCLIB_EXAMPLE_MESHES_PATH "/bunny.obj");

    // create and load:
    auto mesh1 =
        vcl::loadMesh<vcl::TriMesh>(VCLIB_EXAMPLE_MESHES_PATH "/bunny.obj");

    // The loaded mesh is adapted to the type of mesh you want to use (e.g.
    // loading a file that contains a polygonal mesh in a TriMesh object).

    // To know what data was loaded, you can use loadMeshWithInfo, which returns
    // a MeshInfo object describing the loaded data.

    vcl::MeshInfo info =
        vcl::loadMeshWithInfo(mesh0, VCLIB_EXAMPLE_MESHES_PATH "/bunny.obj");

    std::println("Mesh has per face color: {}", info.hasFaceColor());

    // You can control settings for loading a mesh using the LoadSettings object
    // It allows to choose whether to enable optional components and whether to
    // load texture images or not.

    vcl::LoadSettings loadSettings;
    loadSettings.loadTextureImages =
        vcl::LoadSettings::TextureLoadingMode::ALL;
    vcl::loadMesh(
        mesh1, VCLIB_EXAMPLE_MESHES_PATH "/bunny_textured.ply", loadSettings);

    return std::make_tuple(mesh0, mesh1);
}

inline void saveMeshes(const vcl::TriMesh& mesh0, const vcl::TriMesh& mesh1)
{
    std::string resultsPath = VCLIB_CORE_RESULTS_PATH;

    /****** Save ******/

    // To save a mesh you can use the save function. The function will
    // automatically detect the file format based on the file extension.
    vcl::saveMesh(mesh0, resultsPath + "/000_mesh-io_bunny.obj");

    // You can also specify what kind of data you want to save in the file,
    // using a MeshInfo object in the SaveSettings parameter
    vcl::MeshInfo saveInfo;
    saveInfo.setVertexPosition();
    saveInfo.setFaces(false); // do not save faces - only point cloud

    vcl::SaveSettings saveSettings;
    saveSettings.info = saveInfo;
    vcl::saveMesh(
        mesh0, resultsPath + "/000_mesh-io_bunny-cloud.obj", saveSettings);

    // You can also specify other save settings trough the SaveSettings object.
    saveInfo.setFaces(true);
    saveInfo.setFaceVertexReferences(true);
    saveSettings.info   = saveInfo;
    saveSettings.binary = false; // save in ASCII format

    vcl::saveMesh(
        mesh0, resultsPath + "/000_mesh-io_bunny-ascii.ply", saveSettings);
}

#endif // MESH_IO_H
