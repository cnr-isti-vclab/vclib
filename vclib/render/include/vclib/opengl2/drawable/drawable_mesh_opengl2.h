// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_OPENGL2_DRAWABLE_DRAWABLE_MESH_OPENGL2_H
#define VCL_OPENGL2_DRAWABLE_DRAWABLE_MESH_OPENGL2_H

#include "mesh/mesh_render_vectors.h"

#include <vclib/render/drawable/abstract_drawable_mesh.h>

#include <vclib/opengl2/drawable/draw_objects3.h>
#include <vclib/opengl2/shared_context.h>

#include <vclib/algorithms/core.h>
#include <vclib/algorithms/mesh.h>
#include <vclib/io/image/load.h>
#include <vclib/meshes.h>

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

#include <iostream>

namespace vcl {

// From:
// https://blog.nobel-joergensen.com/2013/01/29/debugging-opengl-using-glgeterror/
inline void _check_gl_error(const char* file, int line)
{
    GLenum err(glGetError());

    while (err != GL_NO_ERROR) {
        std::string error;

        switch (err) {
        case GL_INVALID_OPERATION: error = "INVALID_OPERATION"; break;
        case GL_INVALID_ENUM: error = "INVALID_ENUM"; break;
        case GL_INVALID_VALUE: error = "INVALID_VALUE"; break;
        case GL_OUT_OF_MEMORY: error = "OUT_OF_MEMORY"; break;
#ifdef unix
        case GL_INVALID_FRAMEBUFFER_OPERATION:
            error = "INVALID_FRAMEBUFFER_OPERATION";
            break;
#endif
        }

        std::cerr << "GL_" << error.c_str() << " - " << file << ":" << line
                  << std::endl;
        err = glGetError();
    }
}

///
/// Usage
/// [... some opengl calls]
/// glCheckError();
///
#define check_gl_error() _check_gl_error(__FILE__, __LINE__)

template<MeshConcept MeshType>
class DrawableMeshOpenGL2 : public AbstractDrawableMesh, public MeshType
{
    using MRI = MeshRenderInfo;

    MeshRenderVectors<MeshType>     mMRD;
    MeshProviderReference<MeshType> mProvider {
        static_cast<const MeshType&>(*this)};

    std::vector<uint> mTextID;
    bool              mTexturesDirty = true;
    // generation of the share group of the textures, see
    // sharedOpenGLContextGeneration()
    uint mTexturesGeneration = 0;

public:
    DrawableMeshOpenGL2() = default;

    DrawableMeshOpenGL2(const MeshType& mesh) :
            AbstractDrawableMesh(mesh), MeshType(mesh)
    {
        updateBuffers();
        mMRS.setDefaultSettingsFromCapability();
    }

    DrawableMeshOpenGL2(MeshType&& mesh) :
            AbstractDrawableMesh(mesh), MeshType(std::move(mesh))
    {
        updateBuffers();
        mMRS.setDefaultSettingsFromCapability();
    }

    DrawableMeshOpenGL2(const DrawableMeshOpenGL2& drawableMesh) :
            AbstractDrawableMesh(
                static_cast<const AbstractDrawableMesh&>(drawableMesh)),
            MeshType(drawableMesh)
    {
        if constexpr (HasName<MeshType>) {
            AbstractDrawableMesh::name() = drawableMesh.name();
        }
        updateBuffers();
    }

    DrawableMeshOpenGL2(DrawableMeshOpenGL2&& drawableMesh)
    {
        swap(drawableMesh);
    }

    ~DrawableMeshOpenGL2()
    {
        // the textures belong to the share group of the contexts of the
        // application, while the current context may be the one of another
        // window, or none
        forgetLostTextures();
        if (!mTextID.empty())
            runInSharedOpenGLContext([this] { unbindTextures(); });
    }

    DrawableMeshOpenGL2& operator=(DrawableMeshOpenGL2 drawableMesh)
    {
        swap(drawableMesh);
        return *this;
    }

    void swap(DrawableMeshOpenGL2& other)
    {
        using std::swap;
        AbstractDrawableMesh::swap(other);
        MeshType::swap(other);
        swap(mMRD, other.mMRD);
        swap(mTextID, other.mTextID);
        swap(mTexturesDirty, other.mTexturesDirty);
        swap(mTexturesGeneration, other.mTexturesGeneration);
    }

    friend void swap(DrawableMeshOpenGL2& a, DrawableMeshOpenGL2& b)
    {
        a.swap(b);
    }

    using AbstractDrawableMesh::boundingBox;

    /**
     * @brief Returns the OpenGL names of the textures of the mesh, uploaded
     * when it is first drawn with a textured surface: one for each material, 0
     * for the materials without a texture. The vector is empty before, and
     * after the application whose share group holds them has been destroyed
     * (see sharedOpenGLContextGeneration()).
     */
    std::vector<uint> textureNames() const
    {
        if (mTexturesGeneration != sharedOpenGLContextGeneration())
            return {};
        return mTextID;
    }

    // AbstractDrawableMesh implementation

    void updateRenderSettingsCapabilities() override
    {
        mMRS.setRenderCapabilityFrom(*this);
    }

    void updateBuffers(
        MRI::BuffersBitSet buffersToUpdate = MRI::BUFFERS_ALL) override
    {
        if constexpr (HasName<MeshType>) {
            AbstractDrawableMesh::name() = MeshType::name();
        }

        mMRD.update(*this, buffersToUpdate);
        mMRS.setRenderCapabilityFrom(*this);
        if (buffersToUpdate[toUnderlying(MRI::Buffers::TEXTURES)])
            mTexturesDirty = true;
    }

    const AbstractMeshProvider& meshProvider() const override
    {
        return mProvider;
    }

    // DrawableObject implementation

    void draw(const DrawObjectSettings& settings = {}) override
    {
        if (mMRS.isVisible()) {
            if (mMRS.isWireframe(MRI::Wireframe::VISIBLE)) {
                if (mMRS.isPoints(MRI::Points::VISIBLE)) {
                    glDisable(GL_LIGHTING);
                    glShadeModel(GL_FLAT);
                    glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
                    glDepthRange(0.0, 1.0);
                    renderPass();
                    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
                }
                if (mMRS.isSurface(MRI::Surface::VISIBLE)) {
                    if (mMRS.isSurface(MRI::Surface::SHADING_FLAT)) {
                        glEnable(GL_LIGHTING);
                        glShadeModel(GL_FLAT);
                        glDepthRange(0.01, 1.0);
                        renderPass();

                        glDisable(GL_LIGHTING);
                        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
                        glDepthRange(0.0, 1.0);
                        glDepthFunc(GL_LEQUAL);
                        renderPass();
                        glDepthFunc(GL_LESS);
                        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
                    }
                    else if (mMRS.isSurface(MRI::Surface::SHADING_SMOOTH)) {
                        glEnable(GL_LIGHTING);
                        glShadeModel(GL_SMOOTH);
                        glDepthRange(0.01, 1.0);
                        renderPass();

                        glDisable(GL_LIGHTING);
                        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
                        glDepthRange(0.0, 1.0);
                        glDepthFunc(GL_LEQUAL);
                        renderPass();
                        glDepthFunc(GL_LESS);
                        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
                    }
                }
                else {
                    glDisable(GL_LIGHTING);
                    glShadeModel(GL_FLAT);
                    glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
                    glDepthRange(0.0, 1.0);
                    renderPass();
                    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
                }
            }
            else { // no wireframe
                if (mMRS.isPoints(MRI::Points::VISIBLE)) {
                    glDisable(GL_LIGHTING);
                    renderPass();
                }
                if (mMRS.isSurface(MRI::Surface::VISIBLE)) {
                    if (mMRS.isSurface(MRI::Surface::SHADING_FLAT)) {
                        glEnable(GL_LIGHTING);
                        glShadeModel(GL_FLAT);
                        renderPass();
                    }
                    else if (mMRS.isSurface(MRI::Surface::SHADING_SMOOTH)) {
                        glEnable(GL_LIGHTING);
                        glShadeModel(GL_SMOOTH);
                        renderPass();
                    }
                }
            }
        }
    }

    std::string& name() override { return MeshType::name(); }

    const std::string& name() const override { return MeshType::name(); }

private:
    void renderPass()
    {
        uint nv = mMRD.vertexCount();
        uint nt = mMRD.triangleCount();

        const float*    positions       = mMRD.vertexBufferData();
        const uint32_t* triangles       = mMRD.triangleBufferData();
        const float*    vertexNormals   = mMRD.vertexNormalBufferData();
        const uint32_t* vertexColors    = mMRD.vertexColorBufferData();
        const float*    triangleNormals = mMRD.triangleNormalBufferData();
        const uint32_t* triangleColors  = mMRD.triangleColorBufferData();
        const float*    vertTexCoords   = mMRD.vertexTexCoordsBufferData();
        const float*    wedgTexCoords   = mMRD.wedgeTexCoordsBufferData();

        if (mMRS.isPoints(MRI::Points::VISIBLE)) {
            glEnableClientState(GL_VERTEX_ARRAY);
            glVertexPointer(3, GL_FLOAT, 0, positions);

            if (mMRS.isPoints(MRI::Points::COLOR_VERTEX)) {
                glEnableClientState(GL_COLOR_ARRAY);
                glColorPointer(4, GL_UNSIGNED_BYTE, 0, vertexColors);
            }
            else if (mMRS.isPoints(MRI::Points::COLOR_MESH)) {
                glColor4fv(mMRD.meshColorBufferData());
            }
            else if (mMRS.isPoints(MRI::Points::COLOR_USER)) {
                glColor4fv(mMRS.pointUserColorData());
            }

            glPointSize(mMRS.pointWidth());

            glDrawArrays(GL_POINTS, 0, nv);

            glDisableClientState(GL_COLOR_ARRAY);
            glDisableClientState(GL_VERTEX_ARRAY);
        }

        if (mMRS.isSurface(MRI::Surface::VISIBLE)) {
            // Old fashioned, verbose and slow rendering.
            if (mMRS.isSurface(MRI::Surface::COLOR_FACE)) {
                int n_tris = nt;
                for (int tid = 0; tid < n_tris; ++tid) {
                    int tid_ptr  = 3 * tid;
                    int vid0     = triangles[tid_ptr + 0];
                    int vid1     = triangles[tid_ptr + 1];
                    int vid2     = triangles[tid_ptr + 2];
                    int vid0_ptr = 3 * vid0;
                    int vid1_ptr = 3 * vid1;
                    int vid2_ptr = 3 * vid2;

                    if (mMRS.isSurface(MRI::Surface::SHADING_SMOOTH)) {
                        glBegin(GL_TRIANGLES);
                        glColor4ubv((GLubyte*) &(triangleColors[tid]));
                        glNormal3fv(&(vertexNormals[vid0_ptr]));
                        glVertex3fv(&(positions[vid0_ptr]));
                        glNormal3fv(&(vertexNormals[vid1_ptr]));
                        glVertex3fv(&(positions[vid1_ptr]));
                        glNormal3fv(&(vertexNormals[vid2_ptr]));
                        glVertex3fv(&(positions[vid2_ptr]));
                        glEnd();
                    }
                    else {
                        glBegin(GL_TRIANGLES);
                        glColor4ubv((GLubyte*) &(triangleColors[tid]));
                        glNormal3fv(&(triangleNormals[tid_ptr]));
                        glVertex3fv(&(positions[vid0_ptr]));
                        glNormal3fv(&(triangleNormals[tid_ptr]));
                        glVertex3fv(&(positions[vid1_ptr]));
                        glNormal3fv(&(triangleNormals[tid_ptr]));
                        glVertex3fv(&(positions[vid2_ptr]));
                        glEnd();
                    }
                }
            }
            else if (mMRS.isSurface(MRI::Surface::COLOR_VERTEX)) {
                if (mMRS.isSurface(MRI::Surface::SHADING_SMOOTH)) {
                    glEnableClientState(GL_VERTEX_ARRAY);
                    glVertexPointer(3, GL_FLOAT, 0, positions);

                    glEnableClientState(GL_NORMAL_ARRAY);
                    glNormalPointer(GL_FLOAT, 0, vertexNormals);

                    glEnableClientState(GL_COLOR_ARRAY);
                    glColorPointer(4, GL_UNSIGNED_BYTE, 0, vertexColors);

                    glDrawElements(
                        GL_TRIANGLES, nt * 3, GL_UNSIGNED_INT, triangles);

                    glDisableClientState(GL_COLOR_ARRAY);
                    glDisableClientState(GL_NORMAL_ARRAY);
                    glDisableClientState(GL_VERTEX_ARRAY);
                }
                else {
                    glShadeModel(GL_SMOOTH);
                    int n_tris = nt;
                    for (int tid = 0; tid < n_tris; ++tid) {
                        int tid_ptr  = 3 * tid;
                        int vid0     = triangles[tid_ptr + 0];
                        int vid1     = triangles[tid_ptr + 1];
                        int vid2     = triangles[tid_ptr + 2];
                        int vid0_ptr = 3 * vid0;
                        int vid1_ptr = 3 * vid1;
                        int vid2_ptr = 3 * vid2;

                        glBegin(GL_TRIANGLES);
                        glColor4ubv((GLubyte*) &(vertexColors[vid0]));
                        glNormal3fv(&(triangleNormals[tid_ptr]));
                        glVertex3fv(&(positions[vid0_ptr]));
                        glColor4ubv((GLubyte*) &(vertexColors[vid1]));
                        glNormal3fv(&(triangleNormals[tid_ptr]));
                        glVertex3fv(&(positions[vid1_ptr]));
                        glColor4ubv((GLubyte*) &(vertexColors[vid2]));
                        glNormal3fv(&(triangleNormals[tid_ptr]));
                        glVertex3fv(&(positions[vid2_ptr]));
                        glEnd();
                    }
                }
            }
            else if (
                mMRS.isSurface(MRI::Surface::COLOR_MESH) ||
                mMRS.isSurface(MRI::Surface::COLOR_USER)) {
                if (mMRS.isSurface(MRI::Surface::SHADING_SMOOTH)) {
                    glEnableClientState(GL_VERTEX_ARRAY);
                    glVertexPointer(3, GL_FLOAT, 0, positions);

                    glEnableClientState(GL_NORMAL_ARRAY);
                    glNormalPointer(GL_FLOAT, 0, vertexNormals);

                    if (mMRS.isSurface(MRI::Surface::COLOR_MESH)) {
                        glColor4fv(mMRD.meshColorBufferData());
                    }
                    else {
                        glColor4ubv((GLubyte*) mMRS.surfaceUserColorData());
                    }

                    glDrawElements(
                        GL_TRIANGLES, nt * 3, GL_UNSIGNED_INT, triangles);

                    glDisableClientState(GL_COLOR_ARRAY);
                    glDisableClientState(GL_NORMAL_ARRAY);
                    glDisableClientState(GL_VERTEX_ARRAY);
                }
                else {
                    if (mMRS.isSurface(MRI::Surface::COLOR_MESH)) {
                        glColor4fv(mMRD.meshColorBufferData());
                    }
                    else {
                        glColor4ubv((GLubyte*) mMRS.surfaceUserColorData());
                    }
                    int n_tris = nt;
                    for (int tid = 0; tid < n_tris; ++tid) {
                        int tid_ptr  = 3 * tid;
                        int vid0     = triangles[tid_ptr + 0];
                        int vid1     = triangles[tid_ptr + 1];
                        int vid2     = triangles[tid_ptr + 2];
                        int vid0_ptr = 3 * vid0;
                        int vid1_ptr = 3 * vid1;
                        int vid2_ptr = 3 * vid2;

                        glBegin(GL_TRIANGLES);
                        glNormal3fv(&(triangleNormals[tid_ptr]));
                        glVertex3fv(&(positions[vid0_ptr]));
                        glNormal3fv(&(triangleNormals[tid_ptr]));
                        glVertex3fv(&(positions[vid1_ptr]));
                        glNormal3fv(&(triangleNormals[tid_ptr]));
                        glVertex3fv(&(positions[vid2_ptr]));
                        glEnd();
                    }
                }
            }
            else if (mMRS.isSurface(MRI::Surface::COLOR_VERTEX_TEX)) {
                bindTextures();
                // without material indices the triangles have no material
                const uint32_t* texIds = mMRD.vertexTextureIDsBufferData();
                glEnable(GL_TEXTURE_2D);
                glShadeModel(GL_SMOOTH);
                int n_tris = nt;
                for (int tid = 0; tid < n_tris; ++tid) {
                    int  tid_ptr  = 3 * tid;
                    int  vid0     = triangles[tid_ptr + 0];
                    int  vid1     = triangles[tid_ptr + 1];
                    int  vid2     = triangles[tid_ptr + 2];
                    int  vid0_ptr = 3 * vid0;
                    int  vid1_ptr = 3 * vid1;
                    int  vid2_ptr = 3 * vid2;
                    bindMaterial(texIds ? texIds[tid] : USHORT_NULL);
                    glBegin(GL_TRIANGLES);
                    glTexCoord2f(
                        vertTexCoords[vid0 * 2 + 0],
                        vertTexCoords[vid0 * 2 + 1]);
                    glNormal3fv(&(vertexNormals[vid0_ptr]));
                    glVertex3fv(&(positions[vid0_ptr]));
                    glTexCoord2f(
                        vertTexCoords[vid1 * 2 + 0],
                        vertTexCoords[vid1 * 2 + 1]);
                    glNormal3fv(&(vertexNormals[vid1_ptr]));
                    glVertex3fv(&(positions[vid1_ptr]));
                    glTexCoord2f(
                        vertTexCoords[vid2 * 2 + 0],
                        vertTexCoords[vid2 * 2 + 1]);
                    glNormal3fv(&(vertexNormals[vid2_ptr]));
                    glVertex3fv(&(positions[vid2_ptr]));
                    glEnd();
                    glBindTexture(GL_TEXTURE_2D, 0);
                }
                glDisable(GL_TEXTURE_2D);
            }
            else if (mMRS.isSurface(MRI::Surface::COLOR_WEDGE_TEX)) {
                bindTextures();
                // without material indices the triangles have no material
                const uint32_t* texIds = mMRD.wedgeTextureIDsBufferData();
                glEnable(GL_TEXTURE_2D);
                int n_tris = nt;
                for (int tid = 0; tid < n_tris; ++tid) {
                    int  tid_ptr  = 3 * tid;
                    int  vid0     = triangles[tid_ptr + 0];
                    int  vid1     = triangles[tid_ptr + 1];
                    int  vid2     = triangles[tid_ptr + 2];
                    int  vid0_ptr = 3 * vid0;
                    int  vid1_ptr = 3 * vid1;
                    int  vid2_ptr = 3 * vid2;
                    bindMaterial(texIds ? texIds[tid] : USHORT_NULL);
                    glBegin(GL_TRIANGLES);
                    glTexCoord2f(
                        wedgTexCoords[vid0 * 2 + 0],
                        wedgTexCoords[vid0 * 2 + 1]);
                    glNormal3fv(&(vertexNormals[vid0_ptr]));
                    glVertex3fv(&(positions[vid0_ptr]));
                    glTexCoord2f(
                        wedgTexCoords[vid1 * 2 + 0],
                        wedgTexCoords[vid1 * 2 + 1]);
                    glNormal3fv(&(vertexNormals[vid1_ptr]));
                    glVertex3fv(&(positions[vid1_ptr]));
                    glTexCoord2f(
                        wedgTexCoords[vid2 * 2 + 0],
                        wedgTexCoords[vid2 * 2 + 1]);
                    glNormal3fv(&(vertexNormals[vid2_ptr]));
                    glVertex3fv(&(positions[vid2_ptr]));
                    glEnd();
                    glBindTexture(GL_TEXTURE_2D, 0);
                }
                glDisable(GL_TEXTURE_2D);
            }
        }

        if (mMRS.isWireframe(MRI::Wireframe::VISIBLE)) {
            glEnableClientState(GL_VERTEX_ARRAY);
            glVertexPointer(3, GL_FLOAT, 0, positions);

            glLineWidth(mMRS.wireframeWidth());

            if (mMRS.isWireframe(MRI::Wireframe::COLOR_MESH)) {
                glColor4fv(mMRD.meshColorBufferData());
            }
            else {
                glColor4fv(mMRS.wireframeUserColorData());
            }

            glDrawElements(GL_TRIANGLES, nt * 3, GL_UNSIGNED_INT, triangles);

            glDisableClientState(GL_VERTEX_ARRAY);
        }
    }

    // Mesh construction and buffer updates can happen before a window is shown.
    // Upload pending texture data during a textured render pass, loading
    // unloaded external images transiently so they are not kept in CPU RAM.
    void bindTextures()
    {
        // the textures are uploaded again in the share group of another
        // application
        forgetLostTextures();
        if (!mTexturesDirty)
            return;

        unbindTextures();
        mTexturesDirty = false;

        if constexpr (HasMaterials<MeshType>) {
            const ushort nMaterials = MeshType::materialCount();
            if (nMaterials == 0)
                return;

            mTextID.assign(nMaterials, 0);
            mTexturesGeneration = sharedOpenGLContextGeneration();

            for (ushort i = 0; i < nMaterials; ++i) {
                const auto& texture =
                    MeshType::material(i).baseColorTextureDescriptor();

                // a material without a texture, see bindMaterial()
                if (texture.isNull())
                    continue;

                const Image& cachedImg = MeshType::textureImage(texture.path());
                Image        txt;
                if (!cachedImg.isNull()) {
                    txt = cachedImg;
                }
                else {
                    if (!texture.embedded()) {
                        txt = vcl::loadTextureImage(
                            texture.path(),
                            MeshType::meshBasePath(),
                            Material::TextureType::BASE_COLOR);
                    }
                    if (txt.isNull()) {
                        txt = vcl::createCheckBoardImage(512);
                    }
                }
                txt.mirror();

                glGenTextures(1, &mTextID[i]);
                glBindTexture(GL_TEXTURE_2D, mTextID[i]);
                glTexImage2D(
                    GL_TEXTURE_2D,
                    0,
                    GL_RGBA,
                    txt.width(),
                    txt.height(),
                    0,
                    GL_RGBA,
                    GL_UNSIGNED_BYTE,
                    txt.data());
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
                glTexParameteri(
                    GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
                glTexParameteri(
                    GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            }
        }
    }

    // Binds the texture of a material. As in bgfx, a material without a texture
    // is drawn with its base color, and the triangles without a material (or
    // with a material added after the last update) in white.
    void bindMaterial(uint materialId) const
    {
        uint  texture = 0;
        Color color   = Color::White;
        if constexpr (HasMaterials<MeshType>) {
            if (materialId < mTextID.size()) {
                texture = mTextID[materialId];
                if (texture == 0)
                    color = MeshType::material(materialId).baseColor();
            }
        }
        glBindTexture(GL_TEXTURE_2D, texture);
        glColor4ub(color.red(), color.green(), color.blue(), color.alpha());
    }

    // The textures of an application that has been destroyed are gone with
    // its share group, and their names may belong to textures of the current
    // application: forget them, without deleting them.
    void forgetLostTextures()
    {
        if (!mTextID.empty() &&
            mTexturesGeneration != sharedOpenGLContextGeneration()) {
            mTextID.clear();
            mTexturesDirty = true;
        }
    }

    void unbindTextures()
    {
        if (mTextID.size() > 0) {
            glDeleteTextures(mTextID.size(), mTextID.data());
            mTextID.clear();
        }
    }
};

} // namespace vcl

#endif // VCL_OPENGL2_DRAWABLE_DRAWABLE_MESH_OPENGL2_H
