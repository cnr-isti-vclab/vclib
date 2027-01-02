// VCLib - Visual Computing Library
// Copyright (C) 2021-2027 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_BGFX_DRAWABLE_MESH_MESH_RENDER_BUFFERS_H
#define VCL_BGFX_DRAWABLE_MESH_MESH_RENDER_BUFFERS_H

#include "mesh_poly_mapping_buffers.h"
#include "mesh_render_buffers_macros.h"
#include "mesh_selection_buffers.h"

#include <vclib/bgfx/buffers.h>
#include <vclib/bgfx/context.h>
#include <vclib/bgfx/drawable/uniforms/drawable_mesh_uniforms.h>
#include <vclib/bgfx/drawable/uniforms/material_uniforms.h>
#include <vclib/bgfx/primitives/lines.h>
#include <vclib/bgfx/primitives/points.h>
#include <vclib/bgfx/static_uniform.h>
#include <vclib/bgfx/texture.h>

#include <vclib/render/drawable/mesh/mesh_render_data.h>
#include <vclib/render/drawable/mesh/mesh_render_settings.h>

#include <vclib/io.h>

#include <bgfx/bgfx.h>
#include <bimg/bimg.h>

#include <algorithm>

namespace vcl {

template<MeshConcept Mesh>
class MeshRenderBuffers : public MeshRenderData
{
    using MeshType = Mesh;
    using Base     = MeshRenderData;
    using MRI      = MeshRenderInfo;

    friend Base;

    inline static const uint N_TEXTURE_TYPES =
        toUnderlying(Material::TextureType::COUNT);

    VertexBuffer mVertexPositionsBuffer;
    VertexBuffer mVertexNormalsBuffer;
    VertexBuffer mVertexColorsBuffer;
    VertexBuffer mVertexUVBuffer;
    VertexBuffer mVertexWedgeUVBuffer;
    VertexBuffer mVertexTangentsBuffer;

    Points mPoints;

    MeshPolyMappingBuffers mPolyMapping;
    MeshSelectionBuffers   mSelection;

    IndexBuffer mTriangleIndexBuffer;
    RawBuffer   mTriangleNormalBuffer;
    RawBuffer   mTriangleColorBuffer;

    Lines mEdgeLines;

    Lines mWireframeLines;
    Color mMeshColor; // todo: find better way to store mesh color

    // map of textures
    // for each texture path of each material, store its texture
    std::map<std::string, Texture> mMaterialTextures;

    // static initialization of texture sampler uniforms with names s_tex0,
    // s_tex1, ..., s_texN
    static inline std::array<StaticUniform, N_TEXTURE_TYPES>
        sTextureSamplerUniforms =
            []<std::size_t... Is>(std::index_sequence<Is...>) {
                return std::array<StaticUniform, N_TEXTURE_TYPES> {
                    StaticUniform {
                                   "s_tex" + std::to_string(Is),
                                   bgfx::UniformType::Sampler}
                     ...
                };
            }(std::make_index_sequence<N_TEXTURE_TYPES> {});

    // samplers of the cubemaps of the environment, used when there is none
    static inline StaticUniform sIrradianceSamplerUniform {
        "s_irradiance",
        bgfx::UniformType::Sampler};
    static inline StaticUniform sSpecularSamplerUniform {
        "s_specular",
        bgfx::UniformType::Sampler};

public:
    MeshRenderBuffers() = default;

    MeshRenderBuffers(
        const MeshType&    mesh,
        MRI::BuffersBitSet buffersToFill = MRI::BUFFERS_ALL) :
            Base(buffersToFill)
    {
        Base::update(mesh, buffersToFill);
    }

    MeshRenderBuffers(const MeshRenderBuffers& other) = delete;

    MeshRenderBuffers(MeshRenderBuffers&& other) { swap(other); }

    MeshRenderBuffers& operator=(const MeshRenderBuffers& other) = delete;

    MeshRenderBuffers& operator=(MeshRenderBuffers&& other)
    {
        swap(other);
        return *this;
    }

    void swap(MeshRenderBuffers& other)
    {
        using std::swap;
        Base::swap(other);
        swap(mVertexPositionsBuffer, other.mVertexPositionsBuffer);
        swap(mVertexNormalsBuffer, other.mVertexNormalsBuffer);
        swap(mVertexColorsBuffer, other.mVertexColorsBuffer);
        swap(mVertexUVBuffer, other.mVertexUVBuffer);
        swap(mVertexWedgeUVBuffer, other.mVertexWedgeUVBuffer);
        swap(mVertexTangentsBuffer, other.mVertexTangentsBuffer);
        swap(mPoints, other.mPoints);
        swap(mTriangleIndexBuffer, other.mTriangleIndexBuffer);
        swap(mTriangleNormalBuffer, other.mTriangleNormalBuffer);
        swap(mTriangleColorBuffer, other.mTriangleColorBuffer);
        swap(mEdgeLines, other.mEdgeLines);
        swap(mWireframeLines, other.mWireframeLines);
        swap(mMeshColor, other.mMeshColor);
        swap(mPolyMapping, other.mPolyMapping);
        swap(mSelection, other.mSelection);
        swap(mMaterialTextures, other.mMaterialTextures);

        updateLinesVertexBuffers(*this, mEdgeLines);
        updateLinesVertexBuffers(other, other.mEdgeLines);
        updateLinesVertexBuffers(*this, mWireframeLines);
        updateLinesVertexBuffers(other, other.mWireframeLines);

        updatePointsVertexBuffers(*this, mPoints);
        updatePointsVertexBuffers(other, other.mPoints);
    }

    friend void swap(MeshRenderBuffers& a, MeshRenderBuffers& b) { a.swap(b); }

    uint selectedVertexCount() const
    {
        return mSelection.selectedVertexCount();
    }

    uint selectedFaceCount() const { return mSelection.selectedFaceCount(); }

    const vcl::BitVector<true>& vertexSelectionBitVector() const
    {
        return mSelection.vertexSelectionBuffer().cpuBackup();
    }

    const vcl::BitVector<true>& faceSelectionBitVector() const
    {
        return mSelection.faceSelectionBuffer().cpuBackup();
    }

    bool isMappingTrivial() const { return mPolyMapping.isMappingTrivial(); }

    // called on computeSelection
    void computeSelection(
        const SelectionParameters& params,
        const Matrix44f&           model)
    {
        mSelection.computeSelection(
            params,
            model,
            mVertexPositionsBuffer,
            mTriangleIndexBuffer,
            mPolyMapping);
    }

    // called on draw
    template<MeshConcept MeshType>
    bool selectionReadback(MeshType& m)
    {
        return mSelection.selectionReadback(m, Base::triPolyIndexMap());
    }

    bool isSelectionReadbackPending() const
    {
        return mSelection.isSelectionReadbackPending();
    }

    void bindSelectedVerticesBuffer() const
    {
        mSelection.bindSelectedVerticesBuffer();
    }

    void bindSelectedFacesBuffer() const
    {
        mSelection.bindSelectedFacesBuffer();
    }

    void bindTriToPolyBuffer(uint stage = VCL_MRB_TRI_TO_POLY_BUFFER) const
    {
        mPolyMapping.bindTriToPolyBuffer(stage);
    }

    void bindVertexBuffers(const MeshRenderSettings& mrs) const
    {
        // TODO: streams cannot be higher than
        // "bgfx::getCaps()->limits.maxVertexStreams". Buffers must be bound
        // only if necessary (using MeshRenderSettings). right now, this is
        // managed only for uvs (per vertex or per wedge, not both).
        // We MUST be sure that the limit is not exceeded.

        using enum MeshRenderInfo::Surface;

        uint stream = 0;

        // streams MUST be consecutive starting from 0
        // otherwise on metal it won't work
        mVertexPositionsBuffer.bind(stream++);

        if (mVertexNormalsBuffer.isValid()) {
            // bgfx limitation
            assert(stream < bgfx::getCaps()->limits.maxVertexStreams);
            mVertexNormalsBuffer.bind(stream++);
        }

        if (mVertexTangentsBuffer.isValid()) {
            // bgfx limitation
            assert(stream < bgfx::getCaps()->limits.maxVertexStreams);
            mVertexTangentsBuffer.bind(stream++);
        }

        if (mVertexColorsBuffer.isValid()) {
            // bgfx limitation
            assert(stream < bgfx::getCaps()->limits.maxVertexStreams);
            mVertexColorsBuffer.bind(stream++);
        }

        if (mVertexUVBuffer.isValid() && mrs.isSurface(COLOR_VERTEX_TEX)) {
            // bgfx limitation
            assert(stream < bgfx::getCaps()->limits.maxVertexStreams);
            mVertexUVBuffer.bind(stream++);
        }

        if (mVertexWedgeUVBuffer.isValid() && mrs.isSurface(COLOR_WEDGE_TEX)) {
            // bgfx limitation
            assert(stream < bgfx::getCaps()->limits.maxVertexStreams);
            mVertexWedgeUVBuffer.bind(stream++);
        }
    }

    void bindIndexBuffers(
        const MeshRenderSettings& mrs,
        uint                      chunkToBind = UINT_NULL) const
    {
        if (chunkToBind == UINT_NULL) {
            mTriangleIndexBuffer.bind();
        }
        else {
            const auto& chunk = Base::triangleChunk(chunkToBind);
            mTriangleIndexBuffer.bind(
                chunk.firstTriangle * 3, chunk.triangleCount * 3);
        }

        mTriangleNormalBuffer.bind(VCL_MRB_PRIMITIVE_NORMAL_BUFFER);

        mTriangleColorBuffer.bind(VCL_MRB_PRIMITIVE_COLOR_BUFFER);
    }

    void drawEdgeLines(uint viewId) const { mEdgeLines.draw(viewId); }

    void drawEdgeLinesId(uint viewId, uint32_t id) const
    {
        mEdgeLines.drawId(viewId, id);
    }

    void drawWireframeLines(uint viewId) const { mWireframeLines.draw(viewId); }

    void drawPoints(uint viewId) const { mPoints.draw(viewId); }

    void drawPointsId(uint viewId, uint32_t id) const
    {
        mPoints.drawId(viewId, id);
    }

    /**
     * @brief Binds the textures associated to the material of the given
     * triangle chunk, starting from the stage 0. Returns the number of bound
     * textures.
     *
     * A material can have more textures than the available stages: the ones
     * that don't fit, which are the last types of Material::TextureType, are
     * not used.
     *
     * @param[in] mrs: the mesh render settings, needed to identify the material
     * index to use (per vertex or per face)
     * @param[in] chunkNumber: the triangle chunk number
     * @param[in] m: the mesh
     * @param[in] maxTextures: the number of available stages
     * @return the number of bound textures
     */
    uint bindTextures(
        const MeshRenderSettings& mrs,
        uint                      chunkNumber,
        const MeshType&           m,
        uint                      maxTextures) const
    {
        ushort materialId = Base::materialIndex(mrs, chunkNumber);

        uint boundTextures = 0;

        DrawableMeshUniforms::TextureType tt =
            DrawableMeshUniforms::TextureType::BASE_COLOR;

        if (materialId != USHORT_NULL) {
            for (uint j = 0; j < N_TEXTURE_TYPES && boundTextures < maxTextures;
                 ++j) {
                const auto& td = m.material(materialId).textureDescriptor(j);
                const std::string& path = td.path();
                if (!path.empty()) {
                    const Texture& tex = mMaterialTextures.at(path);
                    if (tex.isValid()) {
                        uint flags = Texture::samplerFlagsFromTexture(td);
                        tex.bind(
                            boundTextures,
                            sTextureSamplerUniforms[boundTextures]
                                .get()
                                .handle(),
                            flags);

                        tt = static_cast<DrawableMeshUniforms::TextureType>(j);
                        DrawableMeshUniforms::setTextureStage(
                            tt, boundTextures);
                        boundTextures++;
                    }
                }
            }
        }
        return boundTextures;
    }

    /**
     * @brief Binds an empty texture to the stages that the surface shaders
     * declare, but the current draw does not use. Some backends (e.g. Metal)
     * require a texture in every declared stage, also if it is never sampled.
     *
     * @param[in] firstStage: the first stage without a 2D texture
     * @param[in] cubemaps: if true, also the cubemaps are not used
     */
    void bindEmptyTextures(uint firstStage, bool cubemaps) const
    {
        const Context& ctx = Context::instance();

        for (uint i = firstStage; i < VCL_MRB_MAX_TEXTURES; ++i) {
            bgfx::setTexture(
                i,
                sTextureSamplerUniforms[i].get().handle(),
                ctx.emptyTexture());
        }
        if (cubemaps) {
            bgfx::setTexture(
                VCL_MRB_CUBEMAP0,
                sIrradianceSamplerUniform.get().handle(),
                ctx.emptyCubemap());
            bgfx::setTexture(
                VCL_MRB_CUBEMAP1,
                sSpecularSamplerUniform.get().handle(),
                ctx.emptyCubemap());
        }
    }

    void updateEdgeSettings(const MeshRenderSettings& mrs)
    {
        using enum MeshRenderInfo::Edges;
        using enum Lines::ColorSetting;

        mEdgeLines.setWidth(mrs.edgesWidth());

        Lines::Shading sh = Lines::Shading::NONE;
        if (mrs.isEdges(SHADING_SMOOTH)) {
            sh = Lines::Shading::PER_VERTEX;
        }
        else if (mrs.isEdges(SHADING_FLAT)) {
            sh = Lines::Shading::PER_LINE;
        }
        mEdgeLines.setShading(sh);

        if (mrs.isEdges(COLOR_USER)) {
            mEdgeLines.setGeneralColor(mrs.edgesUserColor());
            mEdgeLines.setColorSetting(GENERAL);
        }
        else if (mrs.isEdges(COLOR_MESH)) {
            mEdgeLines.setGeneralColor(mMeshColor);
            mEdgeLines.setColorSetting(GENERAL);
        }
        else if (mrs.isEdges(COLOR_VERTEX)) {
            mEdgeLines.setColorSetting(PER_VERTEX);
        }
        else if (mrs.isEdges(COLOR_EDGE)) {
            mEdgeLines.setColorSetting(PER_LINE);
        }

        mEdgeLines.setSelectionVisibility(mrs.isEdges(SELECTION));
        mEdgeLines.setSelectionColor(mrs.edgesSelectionColor());
    }

    void updateWireframeSettings(const MeshRenderSettings& mrs)
    {
        using enum MeshRenderInfo::Wireframe;
        using enum Lines::ColorSetting;

        mWireframeLines.setWidth(mrs.wireframeWidth());

        Lines::Shading sh = mrs.isWireframe(SHADING_VERT) ?
                                Lines::Shading::PER_VERTEX :
                                Lines::Shading::NONE;
        mWireframeLines.setShading(sh);

        if (mrs.isWireframe(COLOR_USER)) {
            mWireframeLines.setGeneralColor(mrs.wireframeUserColor());
            mWireframeLines.setColorSetting(GENERAL);
        }
        else if (mrs.isWireframe(COLOR_MESH)) {
            mWireframeLines.setGeneralColor(mMeshColor);
            mWireframeLines.setColorSetting(GENERAL);
        }
        else if (mrs.isWireframe(COLOR_VERTEX)) {
            mWireframeLines.setColorSetting(PER_VERTEX);
        }
    }

    /**
     * @brief Updates the points primitive settings based on the mesh render
     * settings.
     *
     * @param[in] mrs: The mesh render settings to extract point settings from.
     */
    void updatePointsSettings(const MeshRenderSettings& mrs)
    {
        using enum MeshRenderInfo::Points;
        using enum Points::ColorSetting;

        mPoints.setWidth(mrs.pointWidth());
        mPoints.setDepthOffset(0.00011f);

        if (mrs.isPoints(SHADING_VERT)) {
            mPoints.setShading(Points::Shading::PER_VERTEX);
        }
        else {
            mPoints.setShading(Points::Shading::NONE);
        }

        if (mrs.isPoints(SHAPE_CIRCLE) || mrs.isPoints(SHAPE_SPHERE)) {
            mPoints.setShape(Points::Shape::CIRCLE);
        }
        else {
            mPoints.setShape(Points::Shape::SQUARE);
        }

        if (mrs.isPoints(COLOR_USER)) {
            mPoints.setGeneralColor(mrs.pointUserColor());
            mPoints.setColorSetting(GENERAL);
        }
        else if (mrs.isPoints(COLOR_MESH)) {
            mPoints.setGeneralColor(mMeshColor);
            mPoints.setColorSetting(GENERAL);
        }
        else if (mrs.isPoints(COLOR_VERTEX)) {
            mPoints.setColorSetting(PER_VERTEX);
        }

        mPoints.setSelectionVisibility(mrs.isPoints(SELECTION));
        mPoints.setSelectionColor(mrs.pointSelectionColor());
    }

private:
    void setVertexPositionsBuffer(const MeshType& mesh) // override
    {
        uint nv = Base::numVerts();

        auto [buffer, releaseFn] =
            Context::getAllocatedBufferAndReleaseFn<float>(nv * 3);

        Base::fillVertexPositions(mesh, buffer);

        mVertexPositionsBuffer.create(
            buffer,
            nv,
            bgfx::Attrib::Position,
            3,
            PrimitiveType::FLOAT,
            releaseFn);

        mPoints.setVertices(nv, mVertexPositionsBuffer);

        // create the vertex selection buffer
        mSelection.initVertexSelectionBitfield(nv);
        mPoints.setVertexSelection(nv, mSelection.vertexSelectionBuffer());

        // create the face selection buffer
        mSelection.initFaceSelectionBitfield(Base::numTris());

        mSelection.initReadbackHandler(
            uint(max(double(Base::numVerts()), double(Base::numTris()))));
    }

    void setVertexSelectionBuffer(const MeshType& mesh) // override
    {
        mSelection.setVertexSelectionFromMesh(mesh);
    }

    void setVertexNormalsBuffer(const MeshType& mesh) // override
    {
        uint nv = Base::numVerts();

        auto [buffer, releaseFn] =
            Context::getAllocatedBufferAndReleaseFn<float>(nv * 3);

        Base::fillVertexNormals(mesh, buffer);

        mVertexNormalsBuffer.create(
            buffer,
            nv,
            bgfx::Attrib::Normal,
            3,
            PrimitiveType::FLOAT,
            releaseFn);
        mPoints.setVertexNormals(nv, mVertexNormalsBuffer);
    }

    void setVertexColorsBuffer(const MeshType& mesh) // override
    {
        uint nv = Base::numVerts();

        auto [buffer, releaseFn] =
            Context::getAllocatedBufferAndReleaseFn<uint>(nv);

        Base::fillVertexColors(mesh, buffer, Color::Format::ABGR);

        mVertexColorsBuffer.create(
            buffer,
            nv,
            bgfx::Attrib::Color0,
            4,
            PrimitiveType::UCHAR,
            true,
            releaseFn);
        mPoints.setVertexColors(nv, mVertexColorsBuffer);
    }

    void setVertexTexCoordsBuffer(const MeshType& mesh) // override
    {
        uint nv = Base::numVerts();

        auto [buffer, releaseFn] =
            Context::getAllocatedBufferAndReleaseFn<float>(nv * 2);

        Base::fillVertexTexCoords(mesh, buffer);

        mVertexUVBuffer.create(
            buffer,
            nv,
            bgfx::Attrib::TexCoord0,
            2,
            PrimitiveType::FLOAT,
            releaseFn);
    }

    void setVertexTangentsBuffer(const MeshType& mesh) // override
    {
        uint nv = Base::numVerts();

        auto [buffer, releaseFn] =
            Context::getAllocatedBufferAndReleaseFn<float>(nv * 4);

        Base::fillVertexTangents(mesh, buffer);

        mVertexTangentsBuffer.create(
            buffer,
            nv,
            bgfx::Attrib::Tangent,
            4,
            PrimitiveType::FLOAT,
            releaseFn);
    }

    void setWedgeTexCoordsBuffer(const MeshType& mesh) // override
    {
        uint nv = Base::numVerts();

        auto [buffer, releaseFn] =
            Context::getAllocatedBufferAndReleaseFn<float>(nv * 2);

        Base::fillWedgeTexCoords(mesh, buffer);

        mVertexWedgeUVBuffer.create(
            buffer,
            nv,
            bgfx::Attrib::TexCoord1,
            2,
            PrimitiveType::FLOAT,
            releaseFn);
    }

    void setTriangleIndicesBuffer(const MeshType& mesh) // override
    {
        uint nt = Base::numTris();

        auto [buffer, releaseFn] =
            Context::getAllocatedBufferAndReleaseFn<uint>(nt * 3);

        Base::fillTriangleIndices(mesh, buffer);

        // Re-read the actual triangle count: fillTriangleIndices() updates
        // mNumTris to the real earCut result, which may be smaller than the
        // pre-triangulation estimate for meshes with degenerate faces.
        nt = Base::numTris();

        mTriangleIndexBuffer.create(buffer, nt * 3, releaseFn);

        // Build polygon mapping buffers for polygon-level face selection.
        // fillTriangleIndices() above has already populated
        // Base::triPolyIndexMap().
        mPolyMapping.init(Base::triPolyIndexMap(), nt);
    }

    void setTriangleSelectionBuffer(const MeshType& mesh) // override
    {
        mSelection.setFaceSelectionFromMesh(mesh, Base::triPolyIndexMap());
    }

    void setTriangleNormalsBuffer(const MeshType& mesh) // override
    {
        uint nt = Base::numTris();

        auto [buffer, releaseFn] =
            Context::getAllocatedBufferAndReleaseFn<float>(nt * 3);

        Base::fillTriangleNormals(mesh, buffer);

        mTriangleNormalBuffer.create(
            buffer, nt * 3, PrimitiveType::FLOAT, releaseFn);
    }

    void setTriangleColorsBuffer(const MeshType& mesh) // override
    {
        uint nt = Base::numTris();

        auto [buffer, releaseFn] =
            Context::getAllocatedBufferAndReleaseFn<uint>(nt);

        Base::fillTriangleColors(mesh, buffer, Color::Format::ABGR);

        mTriangleColorBuffer.create(buffer, nt, PrimitiveType::UINT, releaseFn);
    }

    void setEdgeIndicesBuffer(const MeshType& mesh) // override
    {
        // Update the vertex buffers (positions, colors, normals) required by
        // lines
        updateLinesVertexBuffers(*this, mEdgeLines);

        const uint ne = Base::numEdges();
        auto [buffer, releaseFn] =
            Context::getAllocatedBufferAndReleaseFn<uint>(ne * 2);
        Base::fillEdgeIndices(mesh, buffer);

        RawBuffer indexBuff;
        indexBuff.create(buffer, ne * 2, PrimitiveType::UINT, releaseFn);
        mEdgeLines.setIndices(ne * 2, std::move(indexBuff));

        // to avoid z-fighting with filled triangles
        mEdgeLines.setDepthOffset(0.0001f);
    }

    void setEdgeNormalsBuffer(const MeshType& mesh) // override
    {
        const uint ne = mesh.edgeCount();
        auto [buffer, releaseFn] =
            Context::getAllocatedBufferAndReleaseFn<float>(ne * 3);
        Base::fillEdgeNormals(mesh, buffer);

        RawBuffer lNormsBuff;
        lNormsBuff.create(buffer, ne * 3, PrimitiveType::FLOAT, releaseFn);
        mEdgeLines.setLineNormals(ne, std::move(lNormsBuff));
    }

    void setEdgeColorsBuffer(const MeshType& mesh) // override
    {
        const uint ne = mesh.edgeCount();
        auto [buffer, releaseFn] =
            Context::getAllocatedBufferAndReleaseFn<uint>(ne);
        Base::fillEdgeColors(mesh, buffer, Color::Format::ABGR);

        RawBuffer lColsBuff;
        lColsBuff.create(buffer, ne, PrimitiveType::UINT, releaseFn);
        mEdgeLines.setLineColors(ne, std::move(lColsBuff));
    }

    void setEdgeSelectionBuffer(const MeshType& mesh) // override
    {
        mEdgeLines.setLineSelections(mesh.edges() | vcl::views::selection);
    }

    void setWireframeIndicesBuffer(const MeshType& mesh) // override
    {
        // Update the vertex buffers (positions, colors, normals) required by
        // lines
        updateLinesVertexBuffers(*this, mWireframeLines);

        const uint nw = Base::numWireframeLines();
        auto [buffer, releaseFn] =
            Context::getAllocatedBufferAndReleaseFn<uint>(nw * 2);
        Base::fillWireframeIndices(mesh, buffer);

        RawBuffer indexBuff;
        indexBuff.create(buffer, nw * 2, PrimitiveType::UINT, releaseFn);
        mWireframeLines.setIndices(nw * 2, std::move(indexBuff));

        // to avoid z-fighting with filled triangles
        mWireframeLines.setDepthOffset(0.0001f);
    }

    void setTextures(const MeshType& mesh) // override
    {
        auto downsampleNormalMap = [](const uint8_t* src,
                                      uint8_t*       dst,
                                      uint           srcWidth,
                                      uint           srcHeight,
                                      uint           dstWidth,
                                      uint           dstHeight) {
            for (uint y = 0; y < dstHeight; ++y) {
                // Mip dimensions round down. Include any extra row or column
                // in the last footprint along that axis.
                const uint yBegin = y * 2;
                const uint yEnd   = y + 1 == dstHeight ? srcHeight : yBegin + 2;
                for (uint x = 0; x < dstWidth; ++x) {
                    const uint xBegin = x * 2;
                    const uint xEnd = x + 1 == dstWidth ? srcWidth : xBegin + 2;
                    const uint count = (xEnd - xBegin) * (yEnd - yBegin);

                    float nx = 0.0f, ny = 0.0f, nz = 0.0f, alpha = 0.0f;
                    for (uint sy = yBegin; sy < yEnd; ++sy) {
                        for (uint sx = xBegin; sx < xEnd; ++sx) {
                            const uint8_t* pixel =
                                src + (sy * srcWidth + sx) * 4;
                            // Decode the normal from [0, 255] to [-1, 1].
                            nx += (pixel[0] / 255.0f) * 2.0f - 1.0f;
                            ny += (pixel[1] / 255.0f) * 2.0f - 1.0f;
                            nz += (pixel[2] / 255.0f) * 2.0f - 1.0f;
                            alpha += pixel[3];
                        }
                    }

                    // Normalize the averaged normal vector to preserve unit
                    // length
                    float len = std::sqrt(nx * nx + ny * ny + nz * nz);
                    if (len > 0.0001f) {
                        nx /= len;
                        ny /= len;
                        nz /= len;
                    }
                    else {
                        // Fallback to pointing upwards if the vector is
                        // degenerate
                        nx = 0.0f;
                        ny = 0.0f;
                        nz = 1.0f;
                    }

                    // Remap the normalized vector back to [0, 255] and write to
                    // destination
                    uint8_t* out = dst + (y * dstWidth + x) * 4;
                    out[0]       = static_cast<uint8_t>(std::max(
                        0.0f,
                        std::min(255.0f, (nx * 0.5f + 0.5f) * 255.0f + 0.5f)));
                    out[1]       = static_cast<uint8_t>(std::max(
                        0.0f,
                        std::min(255.0f, (ny * 0.5f + 0.5f) * 255.0f + 0.5f)));
                    out[2]       = static_cast<uint8_t>(std::max(
                        0.0f,
                        std::min(255.0f, (nz * 0.5f + 0.5f) * 255.0f + 0.5f)));
                    out[3]       = static_cast<uint8_t>(
                        std::max(0.0f, std::min(255.0f, alpha / count + 0.5f)));
                }
            }
        };

        // lambda that sets a texture
        auto setTexture = [&](const Image&       img,
                              const std::string& path,
                              bool               generateMips,
                              bool               isNormalMap) {
            const uint size = img.width() * img.height();
            assert(size > 0);

            // the sampler decodes sRGB textures to linear values before
            // filtering them, and filters the other textures as they are: the
            // mips are averaged in the same space
            const bool isSRGB = img.colorSpace() == Image::ColorSpace::SRGB;

            uint sizeWithMips = bimg::imageGetSize(
                                    nullptr,
                                    img.width(),
                                    img.height(),
                                    1,
                                    false,
                                    generateMips,
                                    1,
                                    bimg::TextureFormat::RGBA8) /
                                4; // in uints

            uint numMips = 1;
            if (generateMips)
                numMips = bimg::imageGetNumMips(
                    bimg::TextureFormat::RGBA8, img.width(), img.height());

            auto [buffer, releaseFn] =
                Context::getAllocatedBufferAndReleaseFn<uint>(sizeWithMips);

            const uint* tdata = reinterpret_cast<const uint*>(img.data());
            const uint  w     = img.width();
            const uint  h     = img.height();

            // copy mip level 0 vertically flipped (bottom-left UV origin)
            for (uint y = 0; y < h; ++y) {
                const uint* srcRow = tdata + (h - 1 - y) * w;
                std::copy(srcRow, srcRow + w, buffer + y * w);
            }

            if (numMips > 1) {
                uint* source = buffer;
                uint* dest;
                uint  offset = size;

                for (uint mip = 1; mip < numMips; mip++) {
                    dest = source + offset;

                    uint srcWidth  = std::max(1, img.width() >> (mip - 1));
                    uint srcHeight = std::max(1, img.height() >> (mip - 1));
                    uint dstWidth  = std::max(1, img.width() >> mip);
                    uint dstHeight = std::max(1, img.height() >> mip);
                    uint mipSize   = dstWidth * dstHeight;

                    if (isNormalMap) {
                        const uint8_t* src8 =
                            reinterpret_cast<const uint8_t*>(source);
                        uint8_t* dst8 = reinterpret_cast<uint8_t*>(dest);
                        downsampleNormalMap(
                            src8,
                            dst8,
                            srcWidth,
                            srcHeight,
                            dstWidth,
                            dstHeight);
                    }
                    else {
                        bimg::imageRgba8Downsample2x2(
                            dest,         // output location
                            srcWidth,     // input width
                            srcHeight,    // input height
                            1,            // depth, always 1 for 2D textures
                            srcWidth * 4, // input pitch
                            dstWidth * 4, // output pitch
                            source,       // input location
                            isSRGB        // decode sRGB before averaging
                        );
                    }

                    source = dest;
                    offset = mipSize;
                }
            }

            uint64_t flags = BGFX_TEXTURE_NONE | BGFX_SAMPLER_NONE;

            if (isSRGB)
                flags |= BGFX_TEXTURE_SRGB;

            Texture tex;
            tex.set(
                buffer,
                vcl::Point2i(img.width(), img.height()),
                generateMips,
                flags,
                bgfx::TextureFormat::RGBA8,
                false,
                releaseFn);

            // at() does not insert if already present, thus safe in parallel
            mMaterialTextures.at(path) = std::move(tex);
        };

        auto loadImageAndSetTexture =
            [&](const std::pair<std::string, uint>& pathPair) {
                const std::string& path = pathPair.first;

                uint materialId  = pathPair.second / N_TEXTURE_TYPES;
                auto textureType = static_cast<Material::TextureType>(
                    pathPair.second % N_TEXTURE_TYPES);

                const TextureDescriptor& tex =
                    mesh.material(materialId).textureDescriptor(textureType);

                const vcl::Image& cachedImg = mesh.textureImage(path);
                vcl::Image        loadedImg;
                const vcl::Image* txtImg = &cachedImg;

                if (cachedImg.isNull()) { // try to load it just for rendering
                    if (!tex.embedded()) {
                        loadedImg = vcl::loadTextureImage(
                            path, mesh.meshBasePath(), textureType);
                    }
                    if (loadedImg.isNull()) {
                        // still null, use a dummy texture
                        loadedImg = createCheckBoardImage(512);
                    }
                    txtImg = &loadedImg;
                }

                // if loading succeeded (or dummy texture has been created)
                if (!txtImg->isNull()) {
                    using enum TextureDescriptor::MinificationFilter;

                    TextureDescriptor::MinificationFilter minFilter =
                        tex.minFilter();

                    bool hasMips =
                        minFilter >= NEAREST_MIPMAP_NEAREST ||
                        minFilter == NONE; // default LINEAR_MIPMAP_LINEAR

                    setTexture(
                        *txtImg,
                        path,
                        hasMips,
                        Material::textureTypeIsNormalMap(textureType));
                }
            };

        mMaterialTextures.clear();

        if constexpr (vcl::HasMaterials<MeshType>) {
            // textures could be missing from the textureImages of the mesh
            // setting the texture paths in a map - key is the path and value is
            // an uint where materialIndex and textureType are encoded
            // map is used to avoid duplicates, then is moved to a vector for
            // parallel processing
            std::map<std::string, uint> texturePaths;
            for (ushort i = 0; i < mesh.materialCount(); ++i) {
                for (uint j = 0; j < N_TEXTURE_TYPES; ++j) {
                    const vcl::TextureDescriptor& td =
                        mesh.material(i).textureDescriptor(j);
                    if (!td.path().empty()) {
                        texturePaths[td.path()] = i * N_TEXTURE_TYPES + j;

                        // create a null texture in the map
                        // this is crucial to avoid insertions during the
                        // actual creation, that is done in parallel
                        mMaterialTextures[td.path()] = Texture();
                    }
                }
            }

            // move to vector for parallel processing
            std::vector<std::pair<std::string, uint>> texturePathVec;
            texturePathVec.reserve(texturePaths.size());
            for (const auto& tp : texturePaths) {
                texturePathVec.push_back(tp);
            }

            parallelFor(texturePathVec, loadImageAndSetTexture);
        }
    }

    void setMeshAdditionalData(const MeshType& mesh) // override
    {
        if constexpr (HasMeshColor<MeshType>) {
            mMeshColor = mesh.color();
        }
    }

    static void updateLinesVertexBuffers(
        const MeshRenderBuffers<MeshType>& mrb,
        Lines&                             lines)
    {
        uint nv = mrb.numVerts();
        lines.setVertices(nv, mrb.mVertexPositionsBuffer);
        lines.setVertexNormals(nv, mrb.mVertexNormalsBuffer);
        lines.setVertexColors(nv, mrb.mVertexColorsBuffer);
    }

    /**
     * @brief Updates the internal buffer references in the given Points object.
     *
     * This must be called after a swap to update the internal buffer references
     * in Points. OwnedOrRefBuffer stores a pointer to the VertexBuffer object,
     * so after swapping MeshRenderBuffers, the pointers in Points would still
     * point to the other MeshRenderBuffers's members. We must unconditionally
     * update them, even if they are invalid, to ensure they point to the
     * correct memory addresses within this object.
     *
     * @param[in] mrb: The mesh render buffers object to read vertices from.
     * @param[in,out] points: The points primitive object to update.
     */
    static void updatePointsVertexBuffers(
        const MeshRenderBuffers<MeshType>& mrb,
        Points&                            points)
    {
        uint nv = mrb.numVerts();
        points.setVertices(nv, mrb.mVertexPositionsBuffer);
        points.setVertexNormals(nv, mrb.mVertexNormalsBuffer);
        points.setVertexColors(nv, mrb.mVertexColorsBuffer);
        points.setVertexSelection(nv, mrb.mSelection.vertexSelectionBuffer());
    }
};

} // namespace vcl

#endif // VCL_BGFX_DRAWABLE_MESH_MESH_RENDER_BUFFERS_H
