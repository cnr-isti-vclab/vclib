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
 * @note Must be called after `ImGui::CreateContext()` and before the renderer
 * backend builds the font atlas texture (e.g. `ImGui_ImplBgfx_Init()`).
 *
 * @param[in] fontSize: Base font size in logical pixels.
 * @param[in] dpiScale: Display DPI scale factor for crisp HiDPI rendering.
 */
void setupModernFonts(float fontSize = 15.0f, float dpiScale = 1.0f);

} // namespace vcl::imgui

#endif // VCL_IMGUI_STYLE_H
