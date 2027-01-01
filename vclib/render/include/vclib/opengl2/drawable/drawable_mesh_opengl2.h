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

#include <algorithm>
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
        if (!mMRS.isVisible())
            return;

        const bool wireframe = mMRS.isWireframe(MRI::Wireframe::VISIBLE);
        const bool edges     = mMRS.isEdges(MRI::Edges::VISIBLE);
        const bool points    = mMRS.isPoints(MRI::Points::VISIBLE);

        // the lines and the points are at the depth of the surface, that is
        // moved back to not hide them: the more, the wider they are
        const float width = std::max(
            {wireframe ? mMRS.wireframeWidth() : 0.0f,
             edges ? mMRS.edgesWidth() : 0.0f,
             points ? mMRS.pointWidth() : 0.0f});

        // the settings changed here are restored after drawing
        glPushAttrib(
            GL_ENABLE_BIT | GL_CURRENT_BIT | GL_LINE_BIT | GL_POINT_BIT |
            GL_POLYGON_BIT | GL_DEPTH_BUFFER_BIT | GL_LIGHTING_BIT);

        glDepthFunc(GL_LEQUAL);
        if (width > 0) {
            glEnable(GL_POLYGON_OFFSET_FILL);
            glPolygonOffset(width, 1.0f);
        }

        if (mMRS.isSurface(MRI::Surface::VISIBLE))
            drawSurface();
        if (wireframe)
            drawWireframe();
        if (edges)
            drawEdges();
        if (points)
            drawPoints();

        glPopAttrib();
    }

    std::string& name() override { return MeshType::name(); }

    const std::string& name() const override { return MeshType::name(); }

private:
    // Enables the arrays of the vertices: positions and, if needed, normals and
    // colors.
    void enableVertexArrays(bool normals, bool colors) const
    {
        glEnableClientState(GL_VERTEX_ARRAY);
        glVertexPointer(3, GL_FLOAT, 0, mMRD.vertexBufferData());
        if (normals) {
            glEnableClientState(GL_NORMAL_ARRAY);
            glNormalPointer(GL_FLOAT, 0, mMRD.vertexNormalBufferData());
        }
        if (colors) {
            glEnableClientState(GL_COLOR_ARRAY);
            glColorPointer(
                4, GL_UNSIGNED_BYTE, 0, mMRD.vertexColorBufferData());
        }
    }

    void disableVertexArrays() const
    {
        glDisableClientState(GL_COLOR_ARRAY);
        glDisableClientState(GL_NORMAL_ARRAY);
        glDisableClientState(GL_VERTEX_ARRAY);
    }

    // Old fashioned rendering, for the attributes that are not per vertex (the
    // arrays of OpenGL have only values of the vertices): sets the attributes
    // of each line or triangle and of each of its vertices, with their normals
    // if they are given. A single glBegin() for all the primitives is much
    // faster than one for each of them.
    void drawPrimitives(
        GLenum          mode, // GL_LINES or GL_TRIANGLES
        const uint32_t* indices,
        uint            first,
        uint            count,
        const float*    primitiveNormals,
        const float*    vertexNormals,
        auto&&          setPrimitive,
        auto&&          setVertex) const
    {
        const uint   n         = mode == GL_LINES ? 2 : 3;
        const float* positions = mMRD.vertexBufferData();

        glBegin(mode);
        for (uint pid = first; pid < first + count; ++pid) {
            setPrimitive(pid);
            if (primitiveNormals)
                glNormal3fv(primitiveNormals + pid * 3);
            for (uint i = 0; i < n; ++i) {
                const uint vid = indices[pid * n + i];
                setVertex(vid);
                if (vertexNormals)
                    glNormal3fv(vertexNormals + vid * 3);
                glVertex3fv(positions + vid * 3);
            }
        }
        glEnd();
    }

    void setLighting(bool lit) const
    {
        if (lit)
            glEnable(GL_LIGHTING);
        else
            glDisable(GL_LIGHTING);
    }

    void drawPoints() const
    {
        const bool lit = mMRS.isPoints(MRI::Points::SHADING_VERT);

        setLighting(lit);
        glPointSize(mMRS.pointWidth());

        if (mMRS.isPoints(MRI::Points::COLOR_MESH))
            glColor4fv(mMRD.meshColorBufferData());
        else if (mMRS.isPoints(MRI::Points::COLOR_USER))
            glColor4fv(mMRS.pointUserColorData());

        enableVertexArrays(lit, mMRS.isPoints(MRI::Points::COLOR_VERTEX));
        glDrawArrays(GL_POINTS, 0, mMRD.vertexCount());
        disableVertexArrays();
    }

    void drawSurface()
    {
        const uint nt = mMRD.triangleCount();

        const uint32_t* triangles      = mMRD.triangleBufferData();
        const uint32_t* vertexColors   = mMRD.vertexColorBufferData();
        const uint32_t* triangleColors = mMRD.triangleColorBufferData();
        const float*    vertTexCoords  = mMRD.vertexTexCoordsBufferData();
        const float*    wedgTexCoords  = mMRD.wedgeTexCoordsBufferData();

        setLighting(!mMRS.isSurface(MRI::Surface::SHADING_NONE));

        const bool flat = mMRS.isSurface(MRI::Surface::SHADING_FLAT);
        // the normal maps are not supported: drawn as the smooth shading
        const bool smooth = mMRS.isSurface(MRI::Surface::SHADING_SMOOTH) ||
                            mMRS.isSurface(MRI::Surface::SHADING_NORMAL_MAP);

        // with the normals that the shading needs: the mesh may not have the
        // others
        auto drawTriangles =
            [&](uint first, uint count, auto&& setTriangle, auto&& setVertex) {
                drawPrimitives(
                    GL_TRIANGLES,
                    triangles,
                    first,
                    count,
                    flat ? mMRD.triangleNormalBufferData() : nullptr,
                    smooth ? mMRD.vertexNormalBufferData() : nullptr,
                    setTriangle,
                    setVertex);
            };
        auto nothing = [](uint) {};

        // the colors of the vertices are interpolated also with the flat
        // shading, whose normals are constant in each triangle
        glShadeModel(GL_SMOOTH);

        if (mMRS.isSurface(MRI::Surface::COLOR_FACE)) {
            drawTriangles(
                0,
                nt,
                [&](uint tid) {
                    glColor4ubv((const GLubyte*) (triangleColors + tid));
                },
                nothing);
        }
        else if (
            mMRS.isSurface(MRI::Surface::COLOR_VERTEX_TEX) ||
            mMRS.isSurface(MRI::Surface::COLOR_WEDGE_TEX)) {
            const float* texCoords =
                mMRS.isSurface(MRI::Surface::COLOR_VERTEX_TEX) ? vertTexCoords :
                                                                 wedgTexCoords;

            bindTextures();
            glEnable(GL_TEXTURE_2D);
            // the triangles are sorted by material
            for (uint i = 0; i < mMRD.triangleChunksNumber(); ++i) {
                const auto chunk = mMRD.triangleChunk(i);
                bindMaterial(mMRD.materialIndex(mMRS, i));
                drawTriangles(
                    chunk.firstTriangle,
                    chunk.triangleCount,
                    nothing,
                    [&](uint vid) { glTexCoord2fv(texCoords + vid * 2); });
            }
            glBindTexture(GL_TEXTURE_2D, 0);
            glDisable(GL_TEXTURE_2D);
        }
        else {
            const bool perVertex = mMRS.isSurface(MRI::Surface::COLOR_VERTEX);
            if (mMRS.isSurface(MRI::Surface::COLOR_MESH))
                glColor4fv(mMRD.meshColorBufferData());
            else if (mMRS.isSurface(MRI::Surface::COLOR_USER))
                glColor4ubv((const GLubyte*) mMRS.surfaceUserColorData());

            if (flat) {
                drawTriangles(0, nt, nothing, [&](uint vid) {
                    if (perVertex)
                        glColor4ubv((const GLubyte*) (vertexColors + vid));
                });
            }
            else {
                enableVertexArrays(smooth, perVertex);
                glDrawElements(
                    GL_TRIANGLES, nt * 3, GL_UNSIGNED_INT, triangles);
                disableVertexArrays();
            }
        }
    }

    void drawWireframe() const
    {
        const bool lit = mMRS.isWireframe(MRI::Wireframe::SHADING_VERT);

        setLighting(lit);
        glLineWidth(mMRS.wireframeWidth());

        if (mMRS.isWireframe(MRI::Wireframe::COLOR_MESH))
            glColor4fv(mMRD.meshColorBufferData());
        else
            glColor4fv(mMRS.wireframeUserColorData());

        enableVertexArrays(lit, mMRS.isWireframe(MRI::Wireframe::COLOR_VERTEX));
        glDrawElements(
            GL_LINES,
            mMRD.wireframeBufferSize(),
            GL_UNSIGNED_INT,
            mMRD.wireframeBufferData());
        disableVertexArrays();
    }

    void drawEdges() const
    {
        const bool smooth    = mMRS.isEdges(MRI::Edges::SHADING_SMOOTH);
        const bool flat      = mMRS.isEdges(MRI::Edges::SHADING_FLAT);
        const bool perVertex = mMRS.isEdges(MRI::Edges::COLOR_VERTEX);
        const bool perEdge   = mMRS.isEdges(MRI::Edges::COLOR_EDGE);

        const uint32_t* edges = mMRD.edgeBufferData();

        setLighting(smooth || flat);
        glLineWidth(mMRS.edgesWidth());

        if (mMRS.isEdges(MRI::Edges::COLOR_MESH))
            glColor4fv(mMRD.meshColorBufferData());
        else if (mMRS.isEdges(MRI::Edges::COLOR_USER))
            glColor4ubv((const GLubyte*) mMRS.edgesUserColorData());

        if (flat || perEdge) {
            const uint32_t* vertexColors = mMRD.vertexColorBufferData();
            const uint32_t* edgeColors   = mMRD.edgeColorBufferData();

            drawPrimitives(
                GL_LINES,
                edges,
                0,
                mMRD.edgeCount(),
                flat ? mMRD.edgeNormalBufferData() : nullptr,
                smooth ? mMRD.vertexNormalBufferData() : nullptr,
                [&](uint eid) {
                    if (perEdge)
                        glColor4ubv((const GLubyte*) (edgeColors + eid));
                },
                [&](uint vid) {
                    if (perVertex)
                        glColor4ubv((const GLubyte*) (vertexColors + vid));
                });
        }
        else {
            enableVertexArrays(smooth, perVertex);
            glDrawElements(
                GL_LINES, mMRD.edgeBufferSize(), GL_UNSIGNED_INT, edges);
            disableVertexArrays();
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
