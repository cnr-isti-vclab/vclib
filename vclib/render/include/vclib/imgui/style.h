// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IMGUI_STYLE_H
#define VCL_IMGUI_STYLE_H

namespace vcl::imgui {

/**
 * @brief Applies a modern dark theme to the current ImGui context.
 */
void setupModernStyle();

/**
 * @brief Loads the embedded modern UI font (Roboto) and merges VS Code Codicons
 * into the current ImGui font atlas.
 *
 * @note Must be called after `ImGui::CreateContext()` and before the first
 * `ImGui::NewFrame()`, that adds the default font of ImGui if there is none.
 *
 * The fonts are rasterized at the density of the framebuffer (e.g. 2x on a
 * Retina display), which ImGui takes from `io.DisplayFramebufferScale`, set by
 * the platform backend: the size is not scaled by the DPI.
 *
 * @param[in] fontSize: Base font size in logical pixels.
 */
void setupModernFonts(float fontSize = 16.0f);

} // namespace vcl::imgui

#endif // VCL_IMGUI_STYLE_H
