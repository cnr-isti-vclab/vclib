// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef MESH_TEXTURE_AND_TEXCOORDS_H
#define MESH_TEXTURE_AND_TEXCOORDS_H

#include <vclib/algorithms.h>
#include <vclib/io.h>
#include <vclib/meshes.h>

// This example demonstrates how to work with textures and texture coordinates:
// 1. Loading meshes with vertex texture coordinates
// 2. Loading meshes with wedge texture coordinates
// 3. Accessing and manipulating texture coordinates
// 4. Working with texture images and paths
// 5. Enabling texture coordinate components dynamically

inline auto meshTextureAndTexCoords()
{
    std::cout << "=== VCLib - Texture and TexCoords Example ===" << std::endl;

    // Example 1: Load mesh with vertex texture coordinates
    std::cout << "\n1. Loading mesh with vertex texture coordinates..."
              << std::endl;
    vcl::TriMesh meshVertexTexCoords;

    // note: by default (EMBEDDED_ONLY), external texture images are not loaded
    // when loading a mesh: only the texture paths will be available.
    // To load external texture images too, set 'loadTextureImages' in
    // LoadSettings to TextureLoadingMode::ALL.
    // example of loading also the textures shown below (wedges)
    vcl::loadMesh(
        meshVertexTexCoords,
        VCLIB_EXAMPLE_MESHES_PATH "/bunny_verttexcoords.ply");

    std::cout << "   Loaded " << meshVertexTexCoords.vertexCount()
              << " vertices, " << meshVertexTexCoords.faceCount() << " faces"
              << std::endl;

    // Check if mesh has vertex texture coordinates
    if (meshVertexTexCoords.isVertexTexCoordAvailable()) {
        std::cout << "   ✓ Mesh has vertex texture coordinates" << std::endl;

        // Access first few vertex texture coordinates
        std::cout << "   First 3 vertex texture coordinates:" << std::endl;
        for (vcl::uint i = 0;
             i < std::min(3uz, meshVertexTexCoords.vertexCount());
             ++i) {
            auto& texCoord = meshVertexTexCoords.vertex(i).texCoord();
            std::cout << "     Vertex " << i << ": (" << texCoord.u() << ", "
                      << texCoord.v() << ") ";
            if (meshVertexTexCoords.isVertexMaterialIndexAvailable()) {
                std::cout << "material_id "
                          << meshVertexTexCoords.vertex(i).materialIndex();
            }
            std::cout << std::endl;
        }
    }
    else {
        std::cout << "   ✗ Mesh does not have vertex texture coordinates"
                  << std::endl;
    }

    // Example 2: Load mesh with wedge texture coordinates
    std::cout << "\n2. Loading mesh with wedge texture coordinates..."
              << std::endl;
    vcl::TriMesh meshWedgeTexCoords;

    vcl::LoadSettings settings;
    settings.loadTextureImages =
        vcl::LoadSettings::TextureLoadingMode::ALL; // load texture images
    vcl::loadMesh(
        meshWedgeTexCoords,
        VCLIB_EXAMPLE_MESHES_PATH "/bunny_textured.ply",
        settings);
    std::cout << "   Loaded " << meshWedgeTexCoords.vertexCount()
              << " vertices, " << meshWedgeTexCoords.faceCount() << " faces"
              << std::endl;

    // Check if mesh has wedge texture coordinates
    if (meshWedgeTexCoords.isFaceWedgeTexCoordsAvailable()) {
        std::cout << "   ✓ Mesh has wedge texture coordinates" << std::endl;

        // Access first few face wedge texture coordinates
        std::cout << "   First face wedge texture coordinates:" << std::endl;
        if (meshWedgeTexCoords.faceCount() > 0) {
            auto face = meshWedgeTexCoords.face(0);
            if (meshWedgeTexCoords.isFaceMaterialIndexAvailable()) {
                std::cout << "     material_id " << face.materialIndex();
            }
            for (vcl::uint i = 0; i < face.vertexCount(); ++i) {
                auto& texCoord = face.wedge(i).texCoord();
                std::cout << "     Wedge " << i << ": (" << texCoord.u() << ", "
                          << texCoord.v() << ") ";
                std::cout << std::endl;
            }
        }
    }
    else {
        std::cout << "   ✗ Mesh does not have wedge texture coordinates"
                  << std::endl;
    }

    // Example 3: Working with materials and texture images
    std::cout << "\n3. Working with materials and texture images..."
              << std::endl;
    std::cout << "   ✓ Mesh has " << meshWedgeTexCoords.materialCount()
              << " materials" << std::endl;

    for (vcl::ushort i = 0; i < meshWedgeTexCoords.materialCount(); ++i) {
        // access to the baseColor texture descriptor
        const auto& texture =
            meshWedgeTexCoords.material(i).baseColorTextureDescriptor();
        std::cout << "     Base Color Texture " << i << ": " << texture.path()
                  << std::endl;
        // the images embedded in the mesh file (e.g. in a glb) have no file on
        // disk: their path is a name that starts with a prefix
        std::cout << "       Embedded (path starts with '"
                  << vcl::TextureDescriptor::EMBEDDED_PREFIX
                  << "'): " << texture.embedded() << std::endl;
        // if the images are not loaded, they will be empty
        // (width and height will be 0)
        const auto& image = meshWedgeTexCoords.textureImage(texture.path());
        std::cout << "       Size: " << image.width() << "x" << image.height()
                  << std::endl;
    }

    // Example 4: Creating mesh with texture coordinates
    std::cout << "\n4. Creating mesh with texture coordinates..." << std::endl;
    vcl::TriMesh customMesh;
    customMesh.name() = "Custom Textured Mesh";

    // Enable texture coordinate components
    customMesh.enableVertexTexCoord();
    customMesh.enableFaceWedgeTexCoords();

    // Add vertices with texture coordinates
    customMesh.addVertices(4);
    customMesh.vertex(0).position() = vcl::Point3d(0, 0, 0);
    customMesh.vertex(0).texCoord() = vcl::Point2d(0, 0);
    customMesh.vertex(1).position() = vcl::Point3d(1, 0, 0);
    customMesh.vertex(1).texCoord() = vcl::Point2d(1, 0);
    customMesh.vertex(2).position() = vcl::Point3d(1, 1, 0);
    customMesh.vertex(2).texCoord() = vcl::Point2d(1, 1);
    customMesh.vertex(3).position() = vcl::Point3d(0, 1, 0);
    customMesh.vertex(3).texCoord() = vcl::Point2d(0, 1);

    // Add faces with wedge texture coordinates
    customMesh.addFaces(2);
    customMesh.face(0).setVertices(0, 1, 2);
    customMesh.face(0).wedge(0).texCoord() = vcl::Point2d(0, 0);
    customMesh.face(0).wedge(1).texCoord() = vcl::Point2d(1, 0);
    customMesh.face(0).wedge(2).texCoord() = vcl::Point2d(1, 1);

    customMesh.face(1).setVertices(0, 2, 3);
    customMesh.face(1).wedge(0).texCoord() = vcl::Point2d(0, 0);
    customMesh.face(1).wedge(1).texCoord() = vcl::Point2d(1, 1);
    customMesh.face(1).wedge(2).texCoord() = vcl::Point2d(0, 1);

    // Add material from the previously loaded mesh
    customMesh.pushMaterial(meshWedgeTexCoords.material(0));

    // change the path of the texture to a custom one (will be relative to the
    // mesh file path when saving)
    customMesh.material(0).baseColorTextureDescriptor().path() =
        "custom_texture_path.png"; // just an example path

    // add also the image of the texture to the mesh
    const auto& image = meshWedgeTexCoords.textureImage(
        meshWedgeTexCoords.material(0).baseColorTextureDescriptor().path());

    customMesh.pushTextureImage("custom_texture_path.png", image);

    std::cout << "   Created custom mesh with " << customMesh.vertexCount()
              << " vertices and " << customMesh.faceCount() << " faces"
              << std::endl;
    std::cout << "   ✓ Has vertex texture coordinates: "
              << customMesh.isVertexTexCoordAvailable() << std::endl;
    std::cout << "   ✓ Has wedge texture coordinates: "
              << customMesh.isFaceWedgeTexCoordsAvailable() << std::endl;

    // Example 5: Iterating through texture coordinates using views
    std::cout << "\n5. Iterating through texture coordinates..." << std::endl;
    if (meshVertexTexCoords.isVertexTexCoordAvailable()) {
        std::cout << "   Vertex texture coordinates range:" << std::endl;
        vcl::Point2d minTexCoord(
            std::numeric_limits<double>::max(),
            std::numeric_limits<double>::max());
        vcl::Point2d maxTexCoord(
            std::numeric_limits<double>::lowest(),
            std::numeric_limits<double>::lowest());

        for (const auto& tc :
             meshVertexTexCoords.vertices() | vcl::views::texCoords) {
            minTexCoord = vcl::Point2d(
                std::min(minTexCoord.x(), tc.u()),
                std::min(minTexCoord.y(), tc.v()));
            maxTexCoord = vcl::Point2d(
                std::max(maxTexCoord.x(), tc.u()),
                std::max(maxTexCoord.y(), tc.v()));
        }

        std::cout << "     Min: (" << minTexCoord.x() << ", " << minTexCoord.y()
                  << ")" << std::endl;
        std::cout << "     Max: (" << maxTexCoord.x() << ", " << maxTexCoord.y()
                  << ")" << std::endl;
    }

    std::cout << "\n=== Example completed ===" << std::endl;
    return std::make_tuple(customMesh);
}

#endif // MESH_TEXTURE_AND_TEXCOORDS_H
