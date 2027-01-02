// VCLib - Visual Computing Library
// Copyright (C) 2021-2027 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_BGFX_SCREENSPACE_PRIMITIVES_UNIFORMS_SCREENSPACE_POINTS_UNIFORMS_H
#define VCL_BGFX_SCREENSPACE_PRIMITIVES_UNIFORMS_SCREENSPACE_POINTS_UNIFORMS_H

#include <vclib/bgfx/static_uniform.h>

#include <vclib/space/core.h>

#include <array>
#include <bit>

namespace vcl::detail {

class ScreenSpacePointsUniforms
{
    // .x = point width in pixels
    // .y = general color
    // .z = unused
    // .w = unused
    inline static std::array<float, 4> sPointsSettings =
        {1.0f, 0.0f, 0.0f, 0.0f};
    inline static StaticUniform sPointsSettingsUniform {
        "u_pointsSettings",
        bgfx::UniformType::Vec4};

public:
    ScreenSpacePointsUniforms() = delete;

    /**
     * @brief Sets the width of the points.
     * @param width The point width in pixels.
     */
    static void setWidth(float width) { sPointsSettings[0] = width; }

    /**
     * @brief Sets the general color for points.
     * @param color The uniform color to apply when per-vertex colors are not
     * used.
     */
    static void setGeneralColor(const vcl::Color& color)
    {
        sPointsSettings[1] = std::bit_cast<float>(color.abgr());
    }

    /**
     * @brief Binds the uniform to the current bgfx context.
     *
     * Lazily initializes the bgfx uniform handle if it hasn't been created yet.
     */
    static void bind() { sPointsSettingsUniform.bind(sPointsSettings.data()); }
};

} // namespace vcl::detail

#endif // VCL_BGFX_SCREENSPACE_PRIMITIVES_UNIFORMS_SCREENSPACE_POINTS_UNIFORMS_H
