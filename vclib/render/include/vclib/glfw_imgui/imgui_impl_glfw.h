// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_GLFW_IMGUI_IMGUI_IMPL_GLFW_H
#define VCL_GLFW_IMGUI_IMGUI_IMPL_GLFW_H

#include <imgui/imgui.h>

#ifndef IMGUI_DISABLE

struct GLFWwindow;

namespace vcl::glfw {

/**
 * @brief Initializes the Dear ImGui GLFW platform backend for OpenGL.
 *
 * The backend installs GLFW callbacks, chaining to any existing callbacks
 * without changing their coordinates. In single-viewport mode on Win32 and
 * X11, ImGui receives logical display and mouse coordinates; the display
 * framebuffer scale is the window content scale. Other platforms and ImGui
 * multi-viewport mode use the upstream GLFW behavior.
 *
 * @param[in] window The GLFW window bound to the current ImGui context.
 * @return Whether the platform backend was initialized.
 */
bool imguiInitForOpenGL(GLFWwindow* window);

/**
 * @brief Initializes the Dear ImGui GLFW platform backend for a non-OpenGL
 * renderer (e.g. bgfx).
 *
 * @param[in] window The GLFW window bound to the current ImGui context.
 * @return Whether the platform backend was initialized.
 * @see imguiInitForOpenGL()
 */
bool imguiInitForOther(GLFWwindow* window);

/**
 * @brief Shuts down the GLFW backend of the current ImGui context and restores
 * the previous GLFW callbacks.
 *
 * Call before destroying the GLFW window or the ImGui context.
 */
void imguiShutdown();

/**
 * @brief Updates the GLFW platform state of the current ImGui context before
 * `ImGui::NewFrame()`.
 *
 * @see imguiInitForOpenGL()
 */
void imguiNewFrame();

} // namespace vcl::glfw

#endif // IMGUI_DISABLE
#endif // VCL_GLFW_IMGUI_IMGUI_IMPL_GLFW_H
