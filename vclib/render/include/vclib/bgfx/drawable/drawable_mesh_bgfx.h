// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_BGFX_DRAWABLE_DRAWABLE_MESH_BGFX_H
#define VCL_BGFX_DRAWABLE_DRAWABLE_MESH_BGFX_H

#include <vclib/algorithms/mesh.h>
#include <vclib/mesh.h>

#include <vclib/render/drawable/abstract_drawable_mesh.h>

#include <vclib/bgfx/context.h>
#include <vclib/bgfx/drawable/drawable_environment.h>
#include <vclib/bgfx/drawable/mesh/mesh_render_buffers.h>
#include <vclib/bgfx/drawable/uniforms/mesh_render_settings_uniforms.h>

#include <bgfx/bgfx.h>

namespace vcl {

template<MeshConcept MeshType>
class DrawableMeshBGFX : public AbstractDrawableMesh, public MeshType
{
    using MRI = MeshRenderInfo;

    inline static const uint N_TEXTURE_TYPES =
        toUnderlying(Material::TextureType::COUNT);

protected:
    MeshRenderBuffers<MeshType>     mMRB;
    MeshProviderReference<MeshType> mProvider {
        static_cast<const MeshType&>(*this)};

public:
    DrawableMeshBGFX() = default;

    DrawableMeshBGFX(const MeshType& mesh) :
            AbstractDrawableMesh(mesh), MeshType(mesh)
    {
        updateBuffers();
    }

    DrawableMeshBGFX(MeshType&& mesh) :
            AbstractDrawableMesh(mesh), MeshType(std::move(mesh))
    {
        updateBuffers();
    }

    DrawableMeshBGFX(const DrawableMeshBGFX& drawableMesh) :
            AbstractDrawableMesh((const AbstractDrawableMesh&) drawableMesh),
            MeshType(drawableMesh)
    {
        if constexpr (HasName<MeshType>) {
            AbstractDrawableMesh::name() = drawableMesh.name();
        }
        updateBuffers();
    }

    DrawableMeshBGFX(DrawableMeshBGFX&& drawableMesh) { swap(drawableMesh); }

    ~DrawableMeshBGFX() = default;

    DrawableMeshBGFX& operator=(DrawableMeshBGFX drawableMesh)
    {
        swap(drawableMesh);
        return *this;
    }

    void swap(DrawableMeshBGFX& other)
    {
        using std::swap;
        AbstractDrawableMesh::swap(other);
        MeshType::swap(other);
        swap(mMRB, other.mMRB);
    }

    friend void swap(DrawableMeshBGFX& a, DrawableMeshBGFX& b) { a.swap(b); }

    using AbstractDrawableMesh::boundingBox;

    // AbstractDrawableMesh implementation

    void updateBuffers(
        MRI::BuffersBitSet buffersToUpdate = MRI::BUFFERS_ALL) override
    {
        if constexpr (HasName<MeshType>) {
            AbstractDrawableMesh::name() = MeshType::name();
        }

        mMRB.update(*this, buffersToUpdate);
        mMRS.setRenderCapabilityFrom(*this);
        setRenderSettings(mMRS);
    }

    void updateRenderSettingsCapabilities() override
    {
        mMRS.setRenderCapabilityFrom(*this);
    }

    void setRenderSettings(const MeshRenderSettings& rs) override
    {
        AbstractDrawableMesh::setRenderSettings(rs);
        mMRB.updateEdgeSettings(rs);
        mMRB.updateWireframeSettings(rs);
        mMRB.updatePointsSettings(rs);
    }

    const AbstractMeshProvider& meshProvider() const override
    {
        return mProvider;
    }

    void computeSelection(const SelectionParameters& params) override
    {
        if (!isVisible()) {
            return;
        }
        if constexpr (!HasFaces<MeshType>)
            if (params.mode.primitive == SelectionPrimitive::FACE)
                return;

        vcl::Matrix44f model = vcl::Matrix44f::Identity();
        if constexpr (HasTransformMatrix<MeshType>) {
            model = MeshType::transformMatrix().template cast<float>();
        }

        mMRB.computeSelection(params, model);
    }

    vcl::BitVector<true> vertexSelectionBitVector() const override
    {
        return mMRB.vertexSelectionBitVector();
    }

    void setVertexSelectionBitVector(
        const vcl::BitVector<true>& bitVector) override
    {
        if (bitVector.empty())
            return;

        uint vidx = 0;
        for (auto v : MeshType::vertices()) {
            if (vidx < bitVector.size()) {
                v.selected() = bitVector[vidx++];
            }
        }

        updateBuffers({MRI::Buffers::VERT_SELECTION});

        if (mOnSelectionUpdated) {
            mOnSelectionUpdated();
        }
    }

    vcl::BitVector<true> faceSelectionBitVector() const override
    {
        return mMRB.faceSelectionBitVector();
    }

    void setFaceSelectionBitVector(
        const vcl::BitVector<true>& bitVector) override
    {
        if constexpr (HasFaces<MeshType>) {
            if (bitVector.empty())
                return;

            const auto& indexMap         = mMRB.triPolyIndexMap();
            const bool  isMappingTrivial = indexMap.isMappingTrivial();

            for (auto f : MeshType::faces()) {
                const uint faceIdx     = f.index();
                const uint firstTriIdx = isMappingTrivial ?
                                             faceIdx :
                                             indexMap.triangleBegin(faceIdx);

                if (firstTriIdx < bitVector.size()) {
                    f.selected() = bitVector[firstTriIdx];
                }
            }

            updateBuffers({MRI::Buffers::FACE_SELECTION});

            if (mOnSelectionUpdated) {
                mOnSelectionUpdated();
            }
        }
    }

    bool isSelectionReadbackPending() const override
    {
        return mMRB.isSelectionReadbackPending();
    }

    // DrawableObject implementation

    void init() override {}

    void draw(const DrawObjectSettings& settings) override
    {
        using enum VertFragProgram;

        ProgramManager& pm = Context::instance().programManager();

        uint64_t state = 0 | BGFX_STATE_WRITE_RGB | BGFX_STATE_WRITE_A |
                         BGFX_STATE_WRITE_Z | BGFX_STATE_DEPTH_TEST_LEQUAL;

        vcl::Matrix44f model = vcl::Matrix44f::Identity();

        if constexpr (HasTransformMatrix<MeshType>) {
            model = MeshType::transformMatrix().template cast<float>();
        }

        DrawableMeshUniforms::setColor(*this);
        MeshRenderSettingsUniforms::set(mMRS);

        if (mMRS.isSurface(MRI::Surface::VISIBLE)) {
            const DrawableEnvironment* env = settings.environment;

            bool iblEnabled =
                settings.imageBasedLighting && env != nullptr && env->canDraw();

            for (uint i = 0; i < mMRB.triangleChunksNumber(); ++i) {
                // Bind textures before vertex buffers!!

                /* TEXTURES */
                DrawableMeshUniforms::resetTextureStages();
                // tStage is the first stage from which we can bind new 2D
                // textures
                uint tStage = mMRB.bindTextures(mMRS, i, *this);
                if (settings.renderMode == RenderMode::PBR && iblEnabled) {
                    using enum DrawableEnvironment::TextureType;
                    env->bindTexture(BRDF_LUT, tStage);

                    DrawableMeshUniforms::setTextureStage(
                        DrawableMeshUniforms::TextureType::BRDF_LUT, tStage);

                    env->bindTexture(IRRADIANCE, VCL_MRB_CUBEMAP0);
                    env->bindTexture(SPECULAR, VCL_MRB_CUBEMAP1);
                }

                /* BUFFERS */
                mMRB.bindVertexBuffers(mMRS);
                mMRB.bindIndexBuffers(mMRS, i);
                mMRB.bindSelectedFacesBuffer();

                /* UNIFORMS */
                DrawableMeshUniforms::setFirstChunkIndex(
                    mMRB.triangleChunk(i).startIndex);
                uint64_t materialState = updateAndBindMaterialUniforms(i);

                bindUniforms();

                bgfx::setTransform(model.data());

                /* STATE */
                uint64_t surfaceState = state;
                if (settings.renderMode == RenderMode::PBR) {
                    surfaceState |= materialState;
                }
                else {
                    if (mMRS.isSurface(MRI::Surface::BACKFACE_CULL)) {
                        surfaceState |= BGFX_STATE_CULL_CW;
                    }
                }

                bgfx::setState(surfaceState);

                /* SUBMIT */
                switch (settings.renderMode) {
                case RenderMode::PBR:
                    bgfx::submit(
                        settings.viewId,
                        pm.getProgram<DRAWABLE_MESH_SURFACE_PBR>());
                    break;
                case RenderMode::CLASSIC:
                default:
                    bgfx::submit(settings.viewId, surfaceProgramSelector());
                    break;
                }
            }
        }

        if (mMRS.isWireframe(MRI::Wireframe::VISIBLE)) {
            bgfx::setTransform(model.data());

            mMRB.drawWireframeLines(settings.viewId);
        }

        if (mMRS.isEdges(MRI::Edges::VISIBLE)) {
            bgfx::setTransform(model.data());

            mMRB.drawEdgeLines(settings.viewId);
        }

        if (mMRS.isPoints(MRI::Points::VISIBLE)) {
            bgfx::setTransform(model.data());
            if (settings.renderMode == RenderMode::GAUSSIAN_SPLAT) {
                mMRB.bindGaussianSplatBuffers(); // TODO 3dgs: check
                // TODO 3dgs: bind uniforms, to be added
                bgfx::setState(state); // TODO 3dgs: check
                bgfx::setVertexCount(MeshType::vertexCount() * 6);
                bgfx::submit(
                        settings.viewId,
                        pm.getProgram<DRAWABLE_MESH_GAUSSIAN_SPLAT>());
            }
            else {
                mMRB.drawPoints(settings.viewId);
            }
        }

        if (mMRB.selectionReadback(*this)) {
            if (mOnSelectionUpdated) {
                mOnSelectionUpdated();
            }
        }
    }

    void drawId(const DrawObjectSettings& settings) override
    {
        uint64_t state =
            0 | BGFX_STATE_WRITE_RGB | BGFX_STATE_WRITE_A | BGFX_STATE_WRITE_Z |
            BGFX_STATE_DEPTH_TEST_LEQUAL |
            BGFX_STATE_BLEND_FUNC(BGFX_STATE_BLEND_ONE, BGFX_STATE_BLEND_ZERO);
        // write alpha as is

        vcl::Matrix44f model = vcl::Matrix44f::Identity();

        if constexpr (HasTransformMatrix<MeshType>) {
            model = MeshType::transformMatrix().template cast<float>();
        }

        // The lower 16 bits store settings.objectId, while the higher 16 bits
        // are reserved for the custom ID (here, the element type: Vertex, Face,
        // or Edge).
        uint id = settings.objectId;

        if (mMRS.isSurface(MRI::Surface::VISIBLE)) {
            mMRB.bindVertexBuffers(mMRS);
            mMRB.bindIndexBuffers(mMRS);
            mMRB.bindTriToPolyBuffer();
            DrawableMeshUniforms::setMeshId(
                id | (toUnderlying(vcl::ElemId::FACE) << 16));
            DrawableMeshUniforms::setFirstChunkIndex(0);
            bindUniforms();

            bgfx::setState(state);
            bgfx::setTransform(model.data());

            bgfx::submit(settings.viewId, surfaceIdProgramSelector());
        }

        if (mMRS.isEdges(MRI::Edges::VISIBLE)) {
            bgfx::setTransform(model.data());
            mMRB.drawEdgeLinesId(
                settings.viewId, id | (toUnderlying(vcl::ElemId::EDGE) << 16));
        }

        if (mMRS.isPoints(MRI::Points::VISIBLE)) {
            bgfx::setTransform(model.data());
            mMRB.drawPointsId(
                settings.viewId,
                id | (toUnderlying(vcl::ElemId::VERTEX) << 16));
        }
    }

    std::string& name() override { return MeshType::name(); }

    const std::string& name() const override { return MeshType::name(); }

protected:
    void bindUniforms() const
    {
        MeshRenderSettingsUniforms::bind();
        DrawableMeshUniforms::bind();
    }

    /**
     * @brief Sets and binds the material uniforms for the given triangle chunk,
     * and returns the render state associated to the material that must be set
     * for the draw call.
     *
     * @param chunkNumber
     * @return the render state associated to the material
     */
    uint64_t updateAndBindMaterialUniforms(uint chunkNumber) const
    {
        static const Material DEFAULT_MATERIAL;

        uint64_t state = BGFX_STATE_NONE;

        if constexpr (!HasMaterials<MeshType>) {
            // fallback to default material
            MaterialUniforms::set(DEFAULT_MATERIAL);
        }
        else {
            using enum Material::AlphaMode;

            ushort materialId = mMRB.materialIndex(mMRS, chunkNumber);

            if (materialId == USHORT_NULL) {
                // fallback to default material
                MaterialUniforms::set(DEFAULT_MATERIAL);
            }
            else {
                MaterialUniforms::set(MeshType::material(materialId));

                // set the state according to the material
                if (!MeshType::material(materialId).doubleSided()) {
                    // backface culling
                    state |= BGFX_STATE_CULL_CW;
                }
                if (MeshType::material(materialId).alphaMode() == ALPHA_BLEND) {
                    state |= BGFX_STATE_BLEND_ALPHA;
                }
            }
        }

        MaterialUniforms::bind();
        return state;
    }

    bgfx::ProgramHandle surfaceProgramSelector() const
    {
        using enum MeshRenderInfo::Surface;

        uint shading   = 0;
        uint color     = 0;
        uint selection = 0;
        uint backFace  = 0;
        uint specular  = 0;

        if (mMRS.isSurface(SHADING_FLAT)) {
            shading = 0;
        }
        if (mMRS.isSurface(SHADING_NONE)) {
            shading = 1;
        }
        if (mMRS.isSurface(SHADING_NORMAL_MAP)) {
            shading = 2;
        }
        if (mMRS.isSurface(SHADING_SMOOTH)) {
            shading = 3;
        }

        if (mMRS.isSurface(COLOR_FACE)) {
            color = 0;
        }
        if (mMRS.isSurface(COLOR_MESH)) {
            color = 1;
        }
        if (mMRS.isSurface(COLOR_VERTEX_TEX)) {
            color = 2;
        }
        if (mMRS.isSurface(COLOR_WEDGE_TEX)) {
            color = 3;
        }
        if (mMRS.isSurface(COLOR_USER)) {
            color = 4;
        }
        if (mMRS.isSurface(COLOR_VERTEX)) {
            color = 5;
        }

        if (!mMRS.isSurface(SELECTION)) {
            selection = 1;
        }

        if (mMRS.isSurface(BACKFACE_DOUBLE)) {
            backFace = 1;
        }

        if (mMRS.isSurface(SPECULAR)) {
            specular = 1;
        }

        constexpr uint N_SHADING_MODES   = 4;
        constexpr uint N_COLOR_MODES     = 6;
        constexpr uint N_SELECTION_MODES = 2;
        constexpr uint N_BACK_FACE_MODES = 2;
        constexpr uint N_SPECULAR_MODES  = 2;

        // the first shader of all the combinations
        uint base = toUnderlying(
            VertFragProgram::
                DRAWABLE_MESH_SURFACE_SHADING_FLAT_COLOR_FACE_SELECTION_ON_BACK_FACE_DOUBLE_OFF_SPECULAR_OFF);

        uint offset = linearizeIndex<
            N_SHADING_MODES,
            N_COLOR_MODES,
            N_SELECTION_MODES,
            N_BACK_FACE_MODES,
            N_SPECULAR_MODES>(shading, color, selection, backFace, specular);

        uint program = base + offset;

        ProgramManager& pm = Context::instance().programManager();
        return pm.getProgram(VertFragProgram(program));
    }

    /**
     * @brief Selects the correct shader program for surface ID rendering.
     *
     * It chooses between trivial and non-trivial ID mapping based on the
     * mesh render buffers configuration, ensuring correct mapping from
     * primitive ID to face ID when rendering the mesh.
     *
     * @return The appropriate BGFX program handle.
     */
    bgfx::ProgramHandle surfaceIdProgramSelector() const
    {
        ProgramManager& pm = Context::instance().programManager();

        if (mMRB.isMappingTrivial())
            return pm.getProgram<
                VertFragProgram::DRAWABLE_MESH_SURFACE_ID_MAPPING_TRIVIAL_ON>();
        else
            return pm
                .getProgram<VertFragProgram::
                                DRAWABLE_MESH_SURFACE_ID_MAPPING_TRIVIAL_OFF>();
    }
};

} // namespace vcl

#endif // VCL_BGFX_DRAWABLE_DRAWABLE_MESH_BGFX_H
