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
#include <iostream>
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

// the texture names searched by findTexture() are below this one
constexpr GLuint SEARCHED_TEXTURE_NAMES = 4096;

// name of a texture with the given size in the current context, 0 if there is
// none. OpenGL cannot list the textures, and the meshes do not expose their
// names: this searches the names from 1 to SEARCHED_TEXTURE_NAMES - 1, where
// the drivers usually allocate the first names of a share group (OpenGL does
// not require it), and says so on the standard error if it finds none.
inline GLuint findTexture(TextureSize size)
{
    for (GLuint texture = 1; texture < SEARCHED_TEXTURE_NAMES; ++texture) {
        if (glIsTexture(texture) && textureSize(texture) == size)
            return texture;
    }
    std::cerr << "No texture of size " << size.first << "x" << size.second
              << " among the names below " << SEARCHED_TEXTURE_NAMES
              << " (the driver may allocate texture names above them)\n";
    return 0;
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

// a triangle textured with an image of the given size (an unusual one, so that
// its texture is not mistaken for another one): drawing it uploads the texture
// in the current context
inline vcl::DrawableMesh<vcl::TriMesh> texturedTriangle(TextureSize size)
{
    vcl::TriMesh mesh;
    mesh.addVertex(vcl::Point3d(0, 0, 0));
    mesh.addVertex(vcl::Point3d(1, 0, 0));
    mesh.addVertex(vcl::Point3d(0, 1, 0));
    mesh.addFace(0, 1, 2);
    mesh.enableVertexTexCoord();
    mesh.enableVertexMaterialIndex();
    mesh.vertex(0).texCoord() = vcl::Point2d(0, 0);
    mesh.vertex(1).texCoord() = vcl::Point2d(1, 0);
    mesh.vertex(2).texCoord() = vcl::Point2d(0, 1);
    for (auto v : mesh.vertices())
        v.materialIndex() = 0;

    const std::vector<std::uint32_t> pixels(size.first * size.second, ~0u);
    vcl::Material                    material;
    material.baseColorTextureDescriptor().path() = "texture.png";
    mesh.pushMaterial(material);
    mesh.pushTextureImage(
        "texture.png", vcl::Image(pixels.data(), size.first, size.second));

    vcl::DrawableMesh<vcl::TriMesh> drawable(mesh);
    auto                            settings = drawable.renderSettings();
    settings.setSurface(vcl::MeshRenderInfo::Surface::COLOR_VERTEX_TEX);
    drawable.setRenderSettings(settings);
    return drawable;
}

#endif // VCL_TESTS_RENDER_COMMON_OPENGL2_TEXTURES_H
