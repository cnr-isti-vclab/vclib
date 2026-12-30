// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_BGFX_DRAWABLE_UNIFORMS_ENVIRONMENT_GENERATION_UNIFORMS_H
#define VCL_BGFX_DRAWABLE_UNIFORMS_ENVIRONMENT_GENERATION_UNIFORMS_H

#include <vclib/bgfx/static_uniform.h>
#include <vclib/render/settings/viewer_settings.h>

namespace vcl::detail {

/**
 * @brief The EnvironmentGenerationUniforms class is responsible for managing
 * the uniforms of the compute shaders that generate the textures of a drawable
 * environment (irradiance and specular maps).
 *
 * It provides a static interface to set the uniform data and to bind the
 * uniforms to the next dispatch. They must be bound before each dispatch, and
 * not once per view: the roughness changes at each mip level of the specular
 * map.
 *
 * They are not used to draw the environment as background: see
 * vcl::ViewerDrawerUniforms.
 */
class EnvironmentGenerationUniforms
{
    static inline std::array<float, 4> sData = {
        0.0, // roughness
        0.0, // cube side
        0.0,
        0.0};

    static inline StaticUniform sDataUniform {
        "u_environmentGenerationPack",
        bgfx::UniformType::Vec4};

public:
    EnvironmentGenerationUniforms() = delete;

    static void setRoughness(float roughness) { sData[0] = roughness; }

    static void setCubeSideResolution(float cubeSide) { sData[1] = cubeSide; }

    static void bind() { sDataUniform.bind(sData.data()); }
};

} // namespace vcl::detail

#endif // VCL_BGFX_DRAWABLE_UNIFORMS_ENVIRONMENT_GENERATION_UNIFORMS_H
