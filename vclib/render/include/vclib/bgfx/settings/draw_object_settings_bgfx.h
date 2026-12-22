// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_BGFX_SETTINGS_DRAW_OBJECT_SETTINGS_BGFX_H
#define VCL_BGFX_SETTINGS_DRAW_OBJECT_SETTINGS_BGFX_H

#include <vclib/base.h>

#include <vclib/bgfx/drawable/drawable_environment.h>
#include <vclib/bgfx/drawers/uniforms/viewer_drawer_uniforms.h>
#include <vclib/render/settings/render_mode.h>

#include <array>

namespace vcl {

/**
 * @brief A simple struct containing the settings to draw a drawable object
 * in a bgfx canvas.
 */
struct DrawObjectSettingsBGFX
{
    /** @brief The object ID to assign to the object. */
    ushort objectId = 0;

    /**
     * @brief The view ID on which to draw the object.
     *
     * It must be set: the default is Context::RESOURCE_VIEW_ID, the view
     * reserved for the generation of GPU resources.
     */
    uint viewId = 0;

    RenderMode renderMode = RenderMode::CLASSIC;

    bool imageBasedLighting = false;

    const DrawableEnvironment* environment = nullptr;
};

} // namespace vcl

#endif // VCL_BGFX_SETTINGS_DRAW_OBJECT_SETTINGS_BGFX_H
