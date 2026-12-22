// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_BGFX_DRAWABLE_DRAWABLE_ENVIRONMENT_H
#define VCL_BGFX_DRAWABLE_DRAWABLE_ENVIRONMENT_H

#include <vclib/bgfx/buffers.h>
#include <vclib/bgfx/panorama.h>
#include <vclib/bgfx/texture.h>
#include <vclib/bgfx/uniform.h>
#include <vclib/render/settings/viewer_settings.h>

#include <vclib/base.h>

#include <bgfx/bgfx.h>

#include <string>

namespace vcl {

/**
 * @brief A class representing an environment for PBR rendering.
 *
 * It manages the setup of environment maps, including HDR textures, cubemaps,
 * irradiance maps, specular maps, and BRDF LUTs initialized from a Panorama.
 *
 * It does not depend on any viewer: it can be built once and shared by
 * several viewers, which draw it without modifying it (see
 * ViewerDrawerBGFX::setEnvironment()).
 */
class DrawableEnvironment
{
    // Size of the BRDF lookup texture
    static const uint BRDF_LU_TEXTURE_SIZE = 1024;

    // Sampler of mHdrTexture
    const Uniform mHdrSamplerUniform =
        Uniform("s_hdr", bgfx::UniformType::Sampler);
    // Sampler of mCubeMapTexture
    const Uniform mEnvCubeSamplerUniform =
        Uniform("s_env0", bgfx::UniformType::Sampler);
    // Sampler of mIrradianceTexture
    const Uniform mIrradianceCubeSamplerUniform =
        Uniform("s_irradiance", bgfx::UniformType::Sampler);
    // Sampler of mSpecularTexture
    const Uniform mSpecularCubeSamplerUniform =
        Uniform("s_specular", bgfx::UniformType::Sampler);
    // Sampler of mBrdfLuTexture
    const Uniform mBrdfLutSamplerUniform =
        Uniform("s_brdfLut", bgfx::UniformType::Sampler);

    // The path of the panorama the environment was built from
    std::string mPanoramaPath;

    // The number of mip levels in the specular cubemap,
    // this value is needed by the shader to correctly sample the specular map.
    uint8_t mSpecularMipLevels = 0;

    // The HDR environment map,
    // this is used if the input file is either in the HDR or EXR format
    // and it is an equirectangular image.
    Texture mHdrTexture;

    // The cubemap environment map,
    // this is either used directly if the input file is in the KTX or DDS
    // format or contains the cubemap generated from an equirectangular image.
    // It is used for display in the environment and for caluclating the
    // irradiance and specular maps for the image-based lighting.
    Texture mCubeMapTexture;

    // The irradiance cubemap, generated from the environment cubemap.
    // It contains the diffuse part of the image-based lighting and
    // it is used in the shader to compute the diffuse contribution of the
    // environment lighting.
    Texture mIrradianceTexture;

    // The specular cubemap, generated from the environment cubemap.
    // It contains the specular part of the image-based lighting and
    // it is used in the shader to compute the specular contribution of the
    // environment lighting.
    Texture mSpecularTexture;

    // The BRDF lookup texture, generated independently from the environment
    // map. It is used in the shader to compute the BRDF part of the image-based
    // lighting.
    Texture mBrdfLuTexture;

    // Vertex buffer for rendering a full-screen triangle, used for drawing the
    // environment.
    const vcl::VertexBuffer mVertexBuffer = fullScreenTriangle();

public:
    /**
     * @brief Types of environment textures managed by the DrawableEnvironment
     * class.
     */
    enum class TextureType { RAW_CUBE, IRRADIANCE, SPECULAR, BRDF_LUT };

    DrawableEnvironment() = default;

    /**
     * @brief Constructor that initializes the environment from a Panorama.
     *
     * The textures are generated on the GPU in the view reserved by the
     * Context (Context::RESOURCE_VIEW_ID), so they are ready for every draw of
     * the next frame.
     *
     * @param[in] panorama: The panorama image data.
     */
    explicit DrawableEnvironment(const Panorama& panorama);

    DrawableEnvironment(const DrawableEnvironment& other) = delete;

    DrawableEnvironment(DrawableEnvironment&& other) { swap(other); }

    ~DrawableEnvironment() = default;

    DrawableEnvironment& operator=(const DrawableEnvironment& other) = delete;

    DrawableEnvironment& operator=(DrawableEnvironment&& other)
    {
        swap(other);
        return *this;
    }

    void swap(DrawableEnvironment& other)
    {
        using std::swap;
        swap(mPanoramaPath, other.mPanoramaPath);
        swap(mSpecularMipLevels, other.mSpecularMipLevels);
        swap(mHdrTexture, other.mHdrTexture);
        swap(mCubeMapTexture, other.mCubeMapTexture);
        swap(mIrradianceTexture, other.mIrradianceTexture);
        swap(mSpecularTexture, other.mSpecularTexture);
        swap(mBrdfLuTexture, other.mBrdfLuTexture);
    }

    friend void swap(DrawableEnvironment& first, DrawableEnvironment& second)
    {
        first.swap(second);
    }

    /**
     * @brief Returns the path of the panorama the environment was built from
     * (empty for a default constructed environment).
     */
    const std::string& panoramaPath() const { return mPanoramaPath; }

    uint8_t specularMipLevels() const { return mSpecularMipLevels; }

    void drawBackground(uint viewId, const ViewerSettings& settings) const;

    void bindTexture(
        TextureType type,
        uint        stage,
        uint        samplerFlags = BGFX_SAMPLER_UVW_CLAMP) const;

    /**
     * @brief Checks if the environment is ready to be drawn.
     * @return true if the environment can be drawn, false otherwise.
     */
    bool canDraw() const { return mCubeMapTexture.isValid(); }

private:
    void setAndGenerateTextures(const Panorama& panorama);

    void generateTextures(
        const bimg::ImageContainer& image,
        uint                        cubeSide,
        uint8_t                     cubeMips);

    static vcl::VertexBuffer fullScreenTriangle();
};

} // namespace vcl

#endif // VCL_BGFX_DRAWABLE_DRAWABLE_ENVIRONMENT_H
