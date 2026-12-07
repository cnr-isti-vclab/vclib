// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_BGFX_DRAWABLE_UNIFORMS_DRAWABLE_MESH_UNIFORMS_H
#define VCL_BGFX_DRAWABLE_UNIFORMS_DRAWABLE_MESH_UNIFORMS_H

#include <vclib/bgfx/static_uniform.h>
#include <vclib/mesh.h>

namespace vcl {

/**
 * @brief The DrawableMeshUniforms class is responsible for managing the
 * shader uniforms related to a drawable mesh.
 *
 * It provides a static interface to set the uniform data based on the
 * current mesh data and to bind the uniforms to the shader programs.
 */
class DrawableMeshUniforms
{
    inline static std::array<float, 4> sMeshColor = {0.5, 0.5, 0.5, 1.0};

    // sMeshData[0]: as uint, packed mesh id (lower 16 bits: objectId, upper 16
    // bits: customId / ElemId)
    // sMeshData[1]: as uint, first chunk primitive id drawn
    // sMeshData[2]: 8 texture stages with 4 bit each, to specify if texture is
    //    used (value != 15) and which stage is used for each texture (as uint):
    //    clearcoatNormal|
    //    clearcoatRoughness|
    //    clearcoat|
    //    emissive|
    //    occlusion|
    //    normal|
    //    metallRough|
    //    baseColor
    // sMeshData[3]: 8 texture stages with 4 bit each similar to sMeshData[2]:
    //    brdfLut|none|none|none|none|specularColor|specular|anisotropy
    inline static std::array<float, 4> sMeshData = {
        0.0,
        0.0,
        std::bit_cast<float>(0xFFFFFFFF),
        std::bit_cast<float>(0xFFFFFFFF)};

    inline static StaticUniform sMeshColorUniform {
        "u_meshColor",
        bgfx::UniformType::Vec4};
    inline static StaticUniform sMeshDataUniform {
        "u_meshData",
        bgfx::UniformType::Vec4};

public:
    enum class TextureType {
        BASE_COLOR,
        METALLIC_ROUGHNESS,
        NORMAL,
        OCCLUSION,
        EMISSIVE,
        CLEARCOAT,
        CLEARCOAT_ROUGHNESS,
        CLEARCOAT_NORMAL,
        ANISOTROPY,
        SPECULAR,
        SPECULAR_COLOR,
        BRDF_LUT = 15,
        COUNT    = 16
    };

    DrawableMeshUniforms() = delete;

    template<MeshConcept MeshType>
    static void setColor(const MeshType& m)
    {
        if constexpr (HasMeshColor<MeshType>) {
            sMeshColor[0] = m.color().redF();
            sMeshColor[1] = m.color().greenF();
            sMeshColor[2] = m.color().blueF();
            sMeshColor[3] = m.color().alphaF();
        }
    }

    static void setMeshId(uint meshId)
    {
        sMeshData[0] = std::bit_cast<float>(meshId);
    }

    static void resetTextureStages()
    {
        // 8 texture stages with 4 bit each, all set to 15 (not used)
        sMeshData[2] = std::bit_cast<float>(0xFFFFFFFF);
        sMeshData[3] = std::bit_cast<float>(0xFFFFFFFF);
    }

    static void setTextureStage(TextureType type, uint8_t stage)
    {
        assert(toUnderlying(type) < toUnderlying(TextureType::COUNT));

        setZWTextureStage(toUnderlying(type), stage);
    }

    static void setFirstChunkIndex(uint firstChunkIndex)
    {
        sMeshData[1] = std::bit_cast<float>(firstChunkIndex);
    }

    static void bind()
    {
        sMeshColorUniform.bind(sMeshColor.data());
        sMeshDataUniform.bind(sMeshData.data());
    }

private:
    static void setZWTextureStage(uint8_t pos, uint8_t stage)
    {
        float& component = pos < 8 ? sMeshData[2] : sMeshData[3];
        uint   value     = std::bit_cast<uint>(component);

        set4BitStageValue(value, pos % 8, stage);

        component = std::bit_cast<float>(value);
    }

    static void set4BitStageValue(uint& value, uint8_t pos, uint8_t stage)
    {
        // value is a uint where 8 stages with 4 bit each are encoded
        // pos is a value between 0 and 7 to specify the bit positions to set
        // stage is a value between 0 and 15 to specify the stage to set
        // only the 4 bits corresponding to pos are set to stage, the others are
        // left unchanged

        assert(pos < 8);
        assert(stage < 16);

        uint mask = 0xF << (pos * 4); // mask to clear the bits at pos
        // clear bits at pos and set new stage
        value = (value & ~mask) | (uint(stage) << (pos * 4));
    }
};

} // namespace vcl

#endif // VCL_BGFX_DRAWABLE_UNIFORMS_DRAWABLE_MESH_UNIFORMS_H
