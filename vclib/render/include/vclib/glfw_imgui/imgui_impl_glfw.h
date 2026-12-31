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
 * @brief Initializes the Dear ImGui GLFW backend for OpenGL with transparent
 * HiDPI scaling across all platforms.
 *
 * On platforms where GLFW reports window and cursor coordinates in physical
 * pixels (Windows and X11), this wrapper translates window dimensions and mouse
 * positions into logical coordinates and reports the monitor content scale via
 * `io.DisplayFramebufferScale`, matching the behavior of GLFW on macOS/Wayland
 * and Qt on all platforms.
 */
bool imguiInitForOpenGL(GLFWwindow* window, bool installCallbacks);

/**
 * @brief Initializes the Dear ImGui GLFW backend for non-OpenGL renderers
 * (e.g. bgfx) with transparent HiDPI scaling across all platforms.
 *
 * @see imguiInitForOpenGL()
 */
bool imguiInitForOther(GLFWwindow* window, bool installCallbacks);

/**
 * @brief Shuts down the Dear ImGui GLFW backend and restores any callbacks
 * wrapped by `imguiInitForOpenGL()` / `imguiInitForOther()`.
 */
void imguiShutdown();

/**
 * @brief Starts a new Dear ImGui GLFW platform frame with logical display
 * coordinates and `io.DisplayFramebufferScale` set consistently across
 * platforms.
 */
void imguiNewFrame();

} // namespace vcl::glfw

#endif // IMGUI_DISABLE
#endif // VCL_GLFW_IMGUI_IMGUI_IMPL_GLFW_H
