// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_BGFX_DRAWERS_VIEWER_DRAWER_BGFX_H
#define VCL_BGFX_DRAWERS_VIEWER_DRAWER_BGFX_H

#include "uniforms/viewer_drawer_uniforms.h"

#include <vclib/render/drawers/abstract_viewer_drawer.h>

#include <vclib/bgfx/context.h>
#include <vclib/bgfx/drawable/drawable_environment.h>
#include <vclib/bgfx/drawable/uniforms/directional_light_uniforms.h>

#include <array>
#include <memory>

namespace vcl {

/**
 * @brief The ViewerDrawerBGFX class is a concrete viewer drawer
 * implementation for the BGFX backend.
 *
 * It provides the core rendering functionalities for a viewer, using BGFX.
 */
template<typename DerivedRenderApp>
class ViewerDrawerBGFX : public AbstractViewerDrawer<DerivedRenderApp>
{
    using Base = AbstractViewerDrawer<DerivedRenderApp>;
    using DRA  = DerivedRenderApp;

    bool mStatsEnabled = false;

    // the environment of the PBR rendering, possibly shared with other
    // viewers; null when there is no panorama
    std::shared_ptr<const DrawableEnvironment> mEnvironment;

public:
    ViewerDrawerBGFX(uint width = 1024, uint height = 768) : Base(width, height)
    {
        this->onResize(width, height);
    }

    ~ViewerDrawerBGFX() = default;

    void setViewerSettings(const ViewerSettings& settings)
    {
        bool panoramaChanged =
            (Base::viewerSettings().panoramaPath != settings.panoramaPath);
        Base::setViewerSettings(settings);
        if (panoramaChanged) {
            setPanorama(settings.panoramaPath);
        }
    }

    std::string panoramaFileName() const
    {
        return FileInfo::fileNameWithExtension(
            Base::viewerSettings().panoramaPath);
    }

    /**
     * @brief Loads the panorama at the given path and uses it as the
     * environment of the viewer (see setEnvironment()).
     * @param[in] panorama: The path of the panorama; empty for no environment.
     */
    void setPanorama(const std::string& panorama)
    {
        if (panorama.empty())
            setEnvironment(nullptr);
        else
            setEnvironment(
                std::make_shared<const DrawableEnvironment>(
                    Panorama(panorama)));
    }

    /**
     * @brief Returns the environment of the viewer, null if there is none.
     */
    const std::shared_ptr<const DrawableEnvironment>& environment() const
    {
        return mEnvironment;
    }

    /**
     * @brief Sets the environment of the viewer, used from the next frame.
     *
     * The environment can be shared with other viewers, and swapped at any
     * time without loading it again. The panorama path of the viewer settings
     * becomes the one of the environment (empty if `env` is null).
     *
     * @param[in] env: The environment; null for no environment.
     */
    void setEnvironment(std::shared_ptr<const DrawableEnvironment> env)
    {
        mEnvironment = std::move(env);

        ViewerSettings settings = Base::viewerSettings();
        settings.panoramaPath =
            mEnvironment ? mEnvironment->panoramaPath() : std::string();
        Base::setViewerSettings(settings);
    }

    void onResize(uint width, uint height) override
    {
        Base::onResize(width, height);
    }

    void onDrawContent(uint viewId) override
    {
        auto fbh = DRA::DRW::canvasFrameBuffer(derived());

        DrawObjectSettings settings;
        settings.viewId = viewId;

        settings.renderMode         = Base::viewerSettings().renderMode;
        settings.imageBasedLighting = Base::viewerSettings().imageBasedLighting;

        settings.environment = mEnvironment.get();

        setViewTransform(viewId);

        DirectionalLightUniforms::setLight(Base::light());
        DirectionalLightUniforms::bind();

        ViewerDrawerUniforms::setExposure(Base::viewerSettings().exposure);
        ViewerDrawerUniforms::setToneMapping(
            Base::viewerSettings().toneMapping);
        ViewerDrawerUniforms::setSpecularMipsLevels(
            mEnvironment ? mEnvironment->specularMipLevels() : 0);
        ViewerDrawerUniforms::setImageBasedLighting(
            settings.imageBasedLighting && mEnvironment &&
            mEnvironment->canDraw());
        ViewerDrawerUniforms::bind();

        // background will be drawn only if settings allow it
        if (mEnvironment)
            mEnvironment->drawBackground(
                settings.viewId, Base::viewerSettings());

        Base::drawableObjectVector().draw(settings);

        Base::onDrawContent(viewId);
    }

    void onDrawId(uint viewId) override
    {
        DrawObjectSettings settings;
        settings.objectId = 0;
        settings.viewId   = viewId;

        setViewTransform(viewId);

        Base::drawableObjectVector().drawId(settings);
    }

    bool onKeyPress(Key::Enum key, const KeyModifiers& modifiers) override
    {
        bool block = Base::onKeyPress(key, modifiers);

        if (!block) {
            switch (key) {
            case Key::F1:
                if (modifiers[KeyModifier::NO_MODIFIER]) {
                    mStatsEnabled = !mStatsEnabled;
                    bgfx::setDebug(
                        mStatsEnabled ? BGFX_DEBUG_STATS : BGFX_DEBUG_NONE);
                }
                break;

            default: break;
            }
        }

        return block;
    }

    // shadows Base::readDepthRequest: the requested homogeneousNDC is always
    // overridden with the value required by the current bgfx backend
    void readDepthRequest(double x, double y, bool homogeneousNDC = true)
    {
        homogeneousNDC = Context::instance().capabilites().homogeneousDepth;
        Base::readDepthRequest(x, y, homogeneousNDC);
    }

private:
    void setViewTransform(uint viewId)
    {
        // need to store the matrices
        // parent viewer returns by value
        Matrix44f vm = Base::viewMatrix();
        Matrix44f pm = Base::projectionMatrix();

        bgfx::setViewTransform(viewId, vm.data(), pm.data());
    }

    auto* derived() { return static_cast<DRA*>(this); }

    const auto* derived() const { return static_cast<const DRA*>(this); }
};

} // namespace vcl

#endif // VCL_BGFX_DRAWERS_VIEWER_DRAWER_BGFX_H
