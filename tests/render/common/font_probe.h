// VCLib - Visual Computing Library
// Copyright (C) 2021-2027 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_TESTS_RENDER_COMMON_FONT_PROBE_H
#define VCL_TESTS_RENDER_COMMON_FONT_PROBE_H

#include "opengl2_textures.h"

#include <vclib/imgui/imgui_drawer.h>

#include <imgui/imgui.h>

// records the ImGui font texture of a viewer, with OpenGL 2
template<typename App>
class FontProbe : public vcl::imgui::ImGuiDrawer<App>
{
    using Base = vcl::imgui::ImGuiDrawer<App>;

public:
    using Base::Base;

    GLuint fontTexture = 0;

    void onPostDraw() override
    {
        // renders the frame, which uploads the font texture
        Base::onPostDraw();
        fontTexture = GLuint(ImGui::GetIO().Fonts->TexRef.GetTexID());
    }
};

#endif // VCL_TESTS_RENDER_COMMON_FONT_PROBE_H
