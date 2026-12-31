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

#include <cfloat>
#include <cmath>
#include <unordered_map>

namespace vcl::glfw {

namespace {

struct WindowState
{
    GLFWwindow*        window          = nullptr;
    bool               callbacksHooked = false;
    GLFWcursorposfun   prevCursorPos   = nullptr;
    GLFWcursorenterfun prevCursorEnter = nullptr;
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

void updateContentScale(WindowState& state)
{
    float sx = 1.0f;
    float sy = 1.0f;
    glfwGetWindowContentScale(state.window, &sx, &sy);
    // Guard against virtual monitors / transient states reporting 0.0f (#7902).
    if (sx > 0.0f && sy > 0.0f) {
        state.scaleX = sx;
        state.scaleY = sy;
    }
}

void cursorPosCallback(GLFWwindow* window, double x, double y)
{
    auto& states = windowStates();
    auto  it     = states.find(window);
    if (it == states.end()) {
        ImGui_ImplGlfw_CursorPosCallback(window, x, y);
        return;
    }

    WindowState& state = it->second;
    if (state.prevCursorPos)
        state.prevCursorPos(window, x, y);

    updateContentScale(state);
    ImGui_ImplGlfw_CursorPosCallback(
        window,
        x / static_cast<double>(state.scaleX),
        y / static_cast<double>(state.scaleY));
}

void cursorEnterCallback(GLFWwindow* window, int entered)
{
    auto& states = windowStates();
    auto  it     = states.find(window);
    if (it == states.end()) {
        ImGui_ImplGlfw_CursorEnterCallback(window, entered);
        return;
    }

    WindowState& state = it->second;
    if (state.prevCursorEnter)
        state.prevCursorEnter(window, entered);

    if (entered) {
        // Update ImGui's cached LastValidMousePos in logical coordinates before
        // ImGui_ImplGlfw_CursorEnterCallback re-emits it (UpdateMouseData may
        // have cached raw physical pixels while the cursor was outside).
        double mx = 0.0;
        double my = 0.0;
        glfwGetCursorPos(window, &mx, &my);
        updateContentScale(state);
        ImGui_ImplGlfw_CursorPosCallback(
            window,
            mx / static_cast<double>(state.scaleX),
            my / static_cast<double>(state.scaleY));
    }

    ImGui_ImplGlfw_CursorEnterCallback(window, entered);
}

// Scales any fallback MousePos events pushed by ImGui_ImplGlfw_UpdateMouseData()
// during ImGui_ImplGlfw_NewFrame() (when the window is focused and the cursor
// is outside it), dropping duplicates of the previous logical mouse position.
void fixupFallbackMouseEvents(
    ImGuiContext* ctx,
    int           prevEventCount,
    float         sx,
    float         sy)
{
    auto& queue = ctx->InputEventsQueue;
    if (prevEventCount >= queue.Size)
        return;

    ImVec2 latestPos = ctx->IO.MousePos;
    for (int i = prevEventCount - 1; i >= 0; --i) {
        if (queue[i].Type == ImGuiInputEventType_MousePos) {
            latestPos = ImVec2(queue[i].MousePos.PosX, queue[i].MousePos.PosY);
            break;
        }
    }

    for (int i = prevEventCount; i < queue.Size;) {
        ImGuiInputEvent& e = queue[i];
        if (e.Type == ImGuiInputEventType_MousePos &&
            e.MousePos.PosX > -FLT_MAX && e.MousePos.PosY > -FLT_MAX) {
            const float lx = std::floor(e.MousePos.PosX / sx);
            const float ly = std::floor(e.MousePos.PosY / sy);
            if (lx == latestPos.x && ly == latestPos.y) {
                queue.erase(queue.Data + i);
                continue;
            }
            e.MousePos.PosX = lx;
            e.MousePos.PosY = ly;
            latestPos       = ImVec2(lx, ly);
        }
        ++i;
    }
}

bool initImpl(GLFWwindow* window, bool installCallbacks, bool forOpenGL)
{
    const bool logicalScaling = window != nullptr && usesPhysicalWindowCoords();

    GLFWcursorposfun   prevCursorPos   = nullptr;
    GLFWcursorenterfun prevCursorEnter = nullptr;

    if (logicalScaling && installCallbacks) {
        // Temporarily detach existing cursor callbacks so ImGui_ImplGlfw does
        // not chain to them with our scaled logical coordinates.
        prevCursorPos   = glfwSetCursorPosCallback(window, nullptr);
        prevCursorEnter = glfwSetCursorEnterCallback(window, nullptr);
    }

    const bool ok =
        forOpenGL ? ImGui_ImplGlfw_InitForOpenGL(window, installCallbacks) :
                    ImGui_ImplGlfw_InitForOther(window, installCallbacks);
    if (!ok) {
        if (logicalScaling && installCallbacks) {
            glfwSetCursorPosCallback(window, prevCursorPos);
            glfwSetCursorEnterCallback(window, prevCursorEnter);
        }
        return false;
    }

    if (logicalScaling) {
        WindowState state;
        state.window          = window;
        state.callbacksHooked = installCallbacks;
        state.prevCursorPos   = prevCursorPos;
        state.prevCursorEnter = prevCursorEnter;
        updateContentScale(state);
        windowStates()[window] = state;

        if (installCallbacks) {
            glfwSetCursorPosCallback(window, &cursorPosCallback);
            glfwSetCursorEnterCallback(window, &cursorEnterCallback);
        }
    }

    return true;
}

} // namespace

bool imguiInitForOpenGL(GLFWwindow* window, bool installCallbacks)
{
    return initImpl(window, installCallbacks, true);
}

bool imguiInitForOther(GLFWwindow* window, bool installCallbacks)
{
    return initImpl(window, installCallbacks, false);
}

void imguiShutdown()
{
    GLFWwindow* window = nullptr;
    if (ImGui::GetCurrentContext()) {
        window =
            static_cast<GLFWwindow*>(ImGui::GetMainViewport()->PlatformHandle);
    }

    ImGui_ImplGlfw_Shutdown();

    if (window) {
        auto& states = windowStates();
        auto  it     = states.find(window);
        if (it != states.end()) {
            if (it->second.callbacksHooked) {
                glfwSetCursorPosCallback(window, it->second.prevCursorPos);
                glfwSetCursorEnterCallback(window, it->second.prevCursorEnter);
            }
            states.erase(it);
        }
    }
}

void imguiNewFrame()
{
    ImGuiContext* ctx = ImGui::GetCurrentContext();
    if (!ctx) {
        ImGui_ImplGlfw_NewFrame();
        return;
    }

    auto* window =
        static_cast<GLFWwindow*>(ImGui::GetMainViewport()->PlatformHandle);
    auto& states = windowStates();
    auto  it     = states.find(window);
    if (it == states.end()) {
        ImGui_ImplGlfw_NewFrame();
        return;
    }

    WindowState& state = it->second;
    updateContentScale(state);
    const float sx = state.scaleX;
    const float sy = state.scaleY;

    ImGuiIO& io = ImGui::GetIO();

    // If ImGui requested a cursor warp (e.g. keyboard nav), convert the logical
    // target position into physical GLFW window coordinates before
    // ImGui_ImplGlfw_NewFrame() processes io.WantSetMousePos.
    const bool wantSetMousePos = io.WantSetMousePos;
    if (wantSetMousePos) {
        if (glfwGetWindowAttrib(window, GLFW_FOCUSED) != 0) {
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

    fixupFallbackMouseEvents(ctx, prevEventCount, sx, sy);
}

} // namespace vcl::glfw

#endif // IMGUI_DISABLE
