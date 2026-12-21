// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_TESTS_RENDER_COMMON_OPENGL2_TEXTURES_H
#define VCL_TESTS_RENDER_COMMON_OPENGL2_TEXTURES_H

// helpers for the tests of the OpenGL 2 resources shared by several windows

#include <vclib/meshes.h>
#include <vclib/render/drawable/drawable_mesh.h>

#ifdef _WIN32
#include <windows.h>
#endif
#ifdef __APPLE__
#ifndef GL_SILENCE_DEPRECATION
#define GL_SILENCE_DEPRECATION
#endif
#include <OpenGL/gl.h>
#else
#include <GL/gl.h>
#endif

#include <cstdint>
#include <utility>
#include <vector>

using TextureSize = std::pair<GLint, GLint>;

// size of a texture in the current context, {0, 0} if there is no texture
// with that name
inline TextureSize textureSize(GLuint texture)
{
    GLint width = 0, height = 0;
    if (texture != 0 && glIsTexture(texture)) {
        glBindTexture(GL_TEXTURE_2D, texture);
        glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_WIDTH, &width);
        glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_HEIGHT, &height);
        glBindTexture(GL_TEXTURE_2D, 0);
    }
    return {width, height};
}

// name of the texture of a mesh made by texturedTriangle(), 0 if it has not
// been uploaded in the share group of the current application
inline GLuint textureOf(const vcl::DrawableMesh<vcl::TriMesh>& mesh)
{
    const std::vector<vcl::uint> names = mesh.textureNames();
    return names.size() == 1 ? names.front() : 0;
}

// creates a texture with the given name and size in the current context: in an
// OpenGL 2 context, binding a name that is not in use creates a texture with
// that name
inline void createTexture(GLuint name, TextureSize size)
{
    const std::vector<std::uint32_t> pixels(size.first * size.second, ~0u);
    glBindTexture(GL_TEXTURE_2D, name);
    glTexImage2D(
        GL_TEXTURE_2D,
        0,
        GL_RGBA,
        size.first,
        size.second,
        0,
        GL_RGBA,
        GL_UNSIGNED_BYTE,
        pixels.data());
    glBindTexture(GL_TEXTURE_2D, 0);
}

// where texturedTriangle() stores its texture coordinates
enum class TexCoordsIn { VERTICES, WEDGES };

// a triangle textured with an image of the given size (an unusual one, so that
// its texture is not mistaken for another one): drawing it uploads the texture
// in the current context. Without material indices (per vertex or per face,
// following the texture coordinates) the triangle has no material.
inline vcl::DrawableMesh<vcl::TriMesh> texturedTriangle(
    TextureSize size,
    TexCoordsIn texCoords       = TexCoordsIn::VERTICES,
    bool        materialIndices = true)
{
    using enum vcl::MeshRenderInfo::Surface;

    vcl::TriMesh mesh;
    mesh.addVertex(vcl::Point3d(0, 0, 0));
    mesh.addVertex(vcl::Point3d(1, 0, 0));
    mesh.addVertex(vcl::Point3d(0, 1, 0));
    mesh.addFace(0, 1, 2);
    const vcl::Point2d uv[] = {
        {0, 0},
        {1, 0},
        {0, 1}
    };
    if (texCoords == TexCoordsIn::VERTICES) {
        mesh.enableVertexTexCoord();
        for (vcl::uint i = 0; i < 3; ++i)
            mesh.vertex(i).texCoord() = uv[i];
        if (materialIndices) {
            mesh.enableVertexMaterialIndex();
            for (auto v : mesh.vertices())
                v.materialIndex() = 0;
        }
    }
    else {
        mesh.enableFaceWedgeTexCoords();
        for (vcl::uint i = 0; i < 3; ++i)
            mesh.face(0).wedge(i).texCoord() = uv[i];
        if (materialIndices) {
            mesh.enableFaceMaterialIndex();
            mesh.face(0).materialIndex() = 0;
        }
    }

    const std::vector<std::uint32_t> pixels(size.first * size.second, ~0u);
    vcl::Material                    material;
    material.baseColorTextureDescriptor().path() = "texture.png";
    mesh.pushMaterial(material);
    mesh.pushTextureImage(
        "texture.png", vcl::Image(pixels.data(), size.first, size.second));

    vcl::DrawableMesh<vcl::TriMesh> drawable(mesh);
    auto                            settings = drawable.renderSettings();
    settings.setSurface(
        texCoords == TexCoordsIn::VERTICES ? COLOR_VERTEX_TEX :
                                             COLOR_WEDGE_TEX);
    drawable.setRenderSettings(settings);
    return drawable;
}

#endif // VCL_TESTS_RENDER_COMMON_OPENGL2_TEXTURES_H
