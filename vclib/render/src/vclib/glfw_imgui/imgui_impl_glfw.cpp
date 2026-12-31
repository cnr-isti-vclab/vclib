// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef IMGUI_DISABLE

#include <vclib/glfw_imgui/imgui_impl_glfw.h>

#include <imgui/backends/imgui_impl_glfw.h>
#include <imgui/imgui_internal.h>

#include <GLFW/glfw3.h>

#include <unordered_map>

namespace vcl::glfw {

namespace {

struct WindowState
{
    ImGuiContext*      context         = nullptr;
    GLFWcursorposfun   prevCursorPos   = nullptr;
    GLFWcursorenterfun prevCursorEnter = nullptr;
    bool               cursorInside    = false;
    float              scaleX          = 1.0f;
    float              scaleY          = 1.0f;
};

std::unordered_map<GLFWwindow*, WindowState>& windowStates()
{
    static std::unordered_map<GLFWwindow*, WindowState> sStates;
    return sStates;
}

// On Windows (Win32) and Linux (X11), GLFW window size and cursor positions are
// in physical framebuffer pixels, so imgui_impl_glfw leaves
// io.DisplayFramebufferScale at (1, 1). On macOS (Cocoa) and Wayland, GLFW
// already uses logical window coordinates and sets DisplayFramebufferScale.
bool usesPhysicalWindowCoords()
{
    const int platform = glfwGetPlatform();
    return platform == GLFW_PLATFORM_WIN32 || platform == GLFW_PLATFORM_X11;
}

bool usesLogicalScaling(const WindowState& state)
{
    // ImGui's multi-viewport backend expects absolute OS coordinates.
    return !(ImGui::GetIO(state.context).ConfigFlags &
             ImGuiConfigFlags_ViewportsEnable);
}

void updateContentScale(GLFWwindow* window, WindowState& state)
{
    float sx = 1.0f;
    float sy = 1.0f;
    glfwGetWindowContentScale(window, &sx, &sy);
    // Guard against virtual monitors / transient states reporting 0.0f (#7902).
    if (sx > 0.0f && sy > 0.0f) {
        state.scaleX = sx;
        state.scaleY = sy;
    }
}

void cursorPosCallback(GLFWwindow* window, double x, double y)
{
    WindowState& state = windowStates().at(window);
    if (state.prevCursorPos)
        state.prevCursorPos(window, x, y);

    if (usesLogicalScaling(state)) {
        updateContentScale(window, state);
        x /= static_cast<double>(state.scaleX);
        y /= static_cast<double>(state.scaleY);
    }
    ImGui_ImplGlfw_CursorPosCallback(window, x, y);
}

void cursorEnterCallback(GLFWwindow* window, int entered)
{
    WindowState& state = windowStates().at(window);
    if (state.prevCursorEnter)
        state.prevCursorEnter(window, entered);

    state.cursorInside = entered != 0;
    if (entered && usesLogicalScaling(state)) {
        // Refresh the cached position before the enter callback re-emits it:
        // the upstream backend may have last polled it in physical pixels.
        double mx = 0.0;
        double my = 0.0;
        glfwGetCursorPos(window, &mx, &my);
        updateContentScale(window, state);
        ImGui_ImplGlfw_CursorPosCallback(
            window,
            mx / static_cast<double>(state.scaleX),
            my / static_cast<double>(state.scaleY));
    }

    ImGui_ImplGlfw_CursorEnterCallback(window, entered);
}

void replacePolledMousePosition(
    GLFWwindow*        window,
    ImGuiContext&      ctx,
    const WindowState& state,
    int                prevEventCount)
{
    // NewFrame polls when focused without a cursor-enter event. Replace that
    // sample even if ImGui already discarded it as a duplicate in raw pixels.
    auto& queue = ctx.InputEventsQueue;
    for (int i = prevEventCount; i < queue.Size;) {
        if (queue[i].Type == ImGuiInputEventType_MousePos) {
            queue.erase(queue.Data + i);
        }
        else {
            ++i;
        }
    }

    double x = 0.0;
    double y = 0.0;
    glfwGetCursorPos(window, &x, &y);
    ctx.IO.AddMousePosEvent(
        static_cast<float>(x / static_cast<double>(state.scaleX)),
        static_cast<float>(y / static_cast<double>(state.scaleY)));
}

bool initImpl(GLFWwindow* window, bool forOpenGL)
{
    const bool physicalCoords = usesPhysicalWindowCoords();
    WindowState state;

    if (physicalCoords) {
        // Temporarily detach existing cursor callbacks so ImGui_ImplGlfw does
        // not chain to them with our scaled logical coordinates.
        state.prevCursorPos   = glfwSetCursorPosCallback(window, nullptr);
        state.prevCursorEnter = glfwSetCursorEnterCallback(window, nullptr);
    }

    const bool ok =
        forOpenGL ? ImGui_ImplGlfw_InitForOpenGL(window, true) :
                    ImGui_ImplGlfw_InitForOther(window, true);
    if (!ok) {
        if (physicalCoords) {
            glfwSetCursorPosCallback(window, state.prevCursorPos);
            glfwSetCursorEnterCallback(window, state.prevCursorEnter);
        }
        return false;
    }

    if (physicalCoords) {
        state.context = ImGui::GetCurrentContext();
        updateContentScale(window, state);
        windowStates().emplace(window, state);
        glfwSetCursorPosCallback(window, &cursorPosCallback);
        glfwSetCursorEnterCallback(window, &cursorEnterCallback);
    }

    return true;
}

} // namespace

bool imguiInitForOpenGL(GLFWwindow* window)
{
    return initImpl(window, true);
}

bool imguiInitForOther(GLFWwindow* window)
{
    return initImpl(window, false);
}

void imguiShutdown()
{
    auto* window =
        static_cast<GLFWwindow*>(ImGui::GetMainViewport()->PlatformHandle);
    ImGui_ImplGlfw_Shutdown();

    auto& states = windowStates();
    auto  it     = states.find(window);
    if (it != states.end()) {
        // Restore our callbacks after the upstream backend restores its own.
        glfwSetCursorPosCallback(window, it->second.prevCursorPos);
        glfwSetCursorEnterCallback(window, it->second.prevCursorEnter);
        states.erase(it);
    }
}

void imguiNewFrame()
{
    ImGuiContext* ctx = ImGui::GetCurrentContext();
    auto* window =
        static_cast<GLFWwindow*>(ImGui::GetMainViewport()->PlatformHandle);
    auto& states = windowStates();
    auto  it     = states.find(window);
    if (it == states.end() || !usesLogicalScaling(it->second)) {
        ImGui_ImplGlfw_NewFrame();
        return;
    }

    WindowState& state = it->second;
    updateContentScale(window, state);
    const float sx = state.scaleX;
    const float sy = state.scaleY;

    ImGuiIO& io = ImGui::GetIO();

    // If ImGui requested a cursor warp (e.g. keyboard nav), convert the logical
    // target position into physical GLFW window coordinates before
    // ImGui_ImplGlfw_NewFrame() processes io.WantSetMousePos.
    const bool wantSetMousePos = io.WantSetMousePos;
    const bool focused = glfwGetWindowAttrib(window, GLFW_FOCUSED) != 0;
    if (wantSetMousePos) {
        if (focused) {
            const ImGuiViewport* vp = ImGui::GetMainViewport();
            glfwSetCursorPos(
                window,
                static_cast<double>((io.MousePos.x - vp->Pos.x) * sx),
                static_cast<double>((io.MousePos.y - vp->Pos.y) * sy));
        }
        io.WantSetMousePos = false;
    }

    const int prevEventCount = ctx->InputEventsQueue.Size;
    ImGui_ImplGlfw_NewFrame();
    io.WantSetMousePos = wantSetMousePos;

    // Convert physical-pixel window size (Win32/X11) to logical pixels and
    // expose the content scale via DisplayFramebufferScale, matching macOS,
    // Wayland, and Qt so DPI scaling is transparent to ImGui callers.
    io.DisplaySize.x /= sx;
    io.DisplaySize.y /= sy;
    io.DisplayFramebufferScale = ImVec2(sx, sy);

    if (focused && !state.cursorInside) {
        replacePolledMousePosition(window, *ctx, state, prevEventCount);
    }
}

} // namespace vcl::glfw

#endif // IMGUI_DISABLE
