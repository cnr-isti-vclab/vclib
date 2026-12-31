// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include "window_test.h"

// include imgui BEFORE glfw (on linux/x11)
#include <vclib/imgui/imgui_drawer.h>

#include <vclib/glfw/application.h>
#include <vclib/glfw/window_manager.h>
#include <vclib/render/canvas.h>
#include <vclib/render/drawers/event_drawer.h>
#include <vclib/render/render_app.h>

#include <imgui/imgui.h>

#include <GLFW/glfw3.h>

#include <cmath>
#include <iostream>
#include <memory>

// Records the ImGui display scaling and mouse position seen during each frame.
template<typename App>
class DpiProbe : public vcl::imgui::ImGuiDrawer<App>
{
    using Base = vcl::imgui::ImGuiDrawer<App>;

public:
    using Base::Base;

    ImVec2 displaySize             = ImVec2(0.0f, 0.0f);
    ImVec2 displayFramebufferScale = ImVec2(0.0f, 0.0f);
    ImVec2 imguiMousePos           = ImVec2(-1.0f, -1.0f);

    void onInit(vcl::uint viewId) override
    {
        Base::onInit(viewId);
        ImGuiIO& io                 = ImGui::GetIO();
        io.IniFilename              = nullptr;
        io.ConfigDebugIgnoreFocusLoss = true;
    }

    void onDraw(vcl::uint viewId) override
    {
        Base::onDraw(viewId);

        const ImGuiIO& io       = ImGui::GetIO();
        displaySize             = io.DisplaySize;
        displayFramebufferScale = io.DisplayFramebufferScale;
        imguiMousePos           = io.MousePos;
    }
};

// Records raw physical canvas coordinates delivered to non-ImGui drawers.
template<typename App>
class CanvasMouseProbe : public vcl::EventDrawer<App>
{
public:
    using vcl::EventDrawer<App>::EventDrawer;

    double canvasMouseX = -1.0;
    double canvasMouseY = -1.0;

    bool onMouseMove(double x, double y, const vcl::KeyModifiers&) override
    {
        canvasMouseX = x;
        canvasMouseY = y;
        return false;
    }
};

using Viewer = vcl::RenderApp<
    vcl::glfw::WindowManager,
    vcl::Canvas,
    DpiProbe,
    CanvasMouseProbe>;

bool checkViewerDpiAndMouse(Viewer& viewer, double rawX, double rawY)
{
    GLFWwindow* win = viewer.glfwWindow();
    if (!win) {
        std::cerr << "GLFW window is null\n";
        return false;
    }

    int fbW = 0;
    int fbH = 0;
    glfwGetFramebufferSize(win, &fbW, &fbH);

    float sx = 1.0f;
    float sy = 1.0f;
    glfwGetWindowContentScale(win, &sx, &sy);

    viewer.paint();

    const float scaledW =
        viewer.displaySize.x * viewer.displayFramebufferScale.x;
    const float scaledH =
        viewer.displaySize.y * viewer.displayFramebufferScale.y;
    if (std::round(scaledW) != float(fbW) ||
        std::round(scaledH) != float(fbH)) {
        std::cerr << "DisplaySize * DisplayFramebufferScale (" << scaledW
                  << "x" << scaledH << ") does not match framebuffer size ("
                  << fbW << "x" << fbH << ")\n";
        return false;
    }

    const int  platform = glfwGetPlatform();
    const bool physicalWindowCoords =
        platform == GLFW_PLATFORM_WIN32 || platform == GLFW_PLATFORM_X11;

    if (physicalWindowCoords && sx > 0.0f && sy > 0.0f) {
        if (std::abs(viewer.displayFramebufferScale.x - sx) > 1e-3f ||
            std::abs(viewer.displayFramebufferScale.y - sy) > 1e-3f) {
            std::cerr << "DisplayFramebufferScale ("
                      << viewer.displayFramebufferScale.x << ", "
                      << viewer.displayFramebufferScale.y
                      << ") does not match window content scale (" << sx << ", "
                      << sy << ")\n";
            return false;
        }
    }

    auto enterCb = glfwSetCursorEnterCallback(win, nullptr);
    glfwSetCursorEnterCallback(win, enterCb);
    auto cursorCb = glfwSetCursorPosCallback(win, nullptr);
    glfwSetCursorPosCallback(win, cursorCb);
    if (!enterCb || !cursorCb) {
        std::cerr << "Expected GLFW cursor callbacks to be installed\n";
        return false;
    }

    // a focused window takes the position of the real mouse at each frame
    if (glfwGetWindowAttrib(win, GLFW_FOCUSED))
        glfwGetCursorPos(win, &rawX, &rawY);

    enterCb(win, GLFW_TRUE);
    cursorCb(win, rawX, rawY);
    viewer.paint();

    const float expectedImguiX =
        physicalWindowCoords && sx > 0.0f ?
            std::floor(static_cast<float>(rawX / double(sx))) :
            std::floor(static_cast<float>(rawX));
    const float expectedImguiY =
        physicalWindowCoords && sy > 0.0f ?
            std::floor(static_cast<float>(rawY / double(sy))) :
            std::floor(static_cast<float>(rawY));

    if (viewer.imguiMousePos.x != expectedImguiX ||
        viewer.imguiMousePos.y != expectedImguiY) {
        std::cerr << "ImGui mouse pos (" << viewer.imguiMousePos.x << ", "
                  << viewer.imguiMousePos.y << ") != expected logical ("
                  << expectedImguiX << ", " << expectedImguiY << ")\n";
        return false;
    }

    const double expectedCanvasX =
        physicalWindowCoords ? rawX : rawX * double(viewer.dpiScale().x());
    const double expectedCanvasY =
        physicalWindowCoords ? rawY : rawY * double(viewer.dpiScale().y());

    if (std::abs(viewer.canvasMouseX - expectedCanvasX) > 1e-3 ||
        std::abs(viewer.canvasMouseY - expectedCanvasY) > 1e-3) {
        std::cerr << "Canvas mouse pos (" << viewer.canvasMouseX << ", "
                  << viewer.canvasMouseY << ") != expected physical ("
                  << expectedCanvasX << ", " << expectedCanvasY << ")\n";
        return false;
    }

    return true;
}

bool checkPolledMousePosition(Viewer& viewer)
{
    GLFWwindow* win = viewer.glfwWindow();
    const int platform = glfwGetPlatform();
    if ((platform != GLFW_PLATFORM_WIN32 && platform != GLFW_PLATFORM_X11) ||
        !glfwGetWindowAttrib(win, GLFW_FOCUSED)) {
        std::cerr << "Skipping polled cursor check: requires a focused Win32 "
                     "or X11 window\n";
        return true;
    }

    double rawX = 0.0;
    double rawY = 0.0;
    glfwGetCursorPos(win, &rawX, &rawY);
    const float sx        = viewer.displayFramebufferScale.x;
    const float sy        = viewer.displayFramebufferScale.y;
    const float expectedX = std::floor(float(rawX / sx));
    const float expectedY = std::floor(float(rawY / sy));
    const float rawPixelX = std::floor(float(rawX));
    const float rawPixelY = std::floor(float(rawY));
    if (expectedX == rawPixelX && expectedY == rawPixelY) {
        std::cerr << "Skipping polled cursor check: raw and logical positions "
                     "round to the same coordinates\n";
        return true;
    }

    auto enterCb = glfwSetCursorEnterCallback(win, nullptr);
    glfwSetCursorEnterCallback(win, enterCb);
    auto cursorCb = glfwSetCursorPosCallback(win, nullptr);
    glfwSetCursorPosCallback(win, cursorCb);

    // Make the last queued logical position equal the next raw polled sample.
    // ImGui filters the raw sample, that must not count as the last position.
    enterCb(win, GLFW_FALSE);
    cursorCb(win, (rawPixelX + 0.5) * sx, (rawPixelY + 0.5) * sy);
    viewer.paint();

    if (viewer.imguiMousePos.x != expectedX ||
        viewer.imguiMousePos.y != expectedY) {
        std::cerr << "Polled ImGui mouse pos (" << viewer.imguiMousePos.x << ", "
                  << viewer.imguiMousePos.y << ") != expected logical ("
                  << expectedX << ", " << expectedY << ")\n";
        return false;
    }

    return true;
}

/**
 * @brief Test that GLFW + ImGui exposes logical display coordinates and
 * `io.DisplayFramebufferScale` consistently across platforms (including Win32
 * and X11), translates cursor positions to logical pixels for ImGui while
 * keeping physical pixels for non-ImGui drawers, and handles multiple windows
 * and polled cursor positions.
 */
int main(int argc, char** argv)
{
    if (shouldSkipGlfwWindowTest())
        return WINDOW_TEST_SKIP_CODE;

    vcl::glfw::Application app(argc, argv);

    auto first  = std::make_unique<Viewer>("First", 400, 300);
    auto second = std::make_unique<Viewer>("Second", 400, 300);
    first->show();
    second->show();
    glfwPollEvents();

    if (!checkViewerDpiAndMouse(*first, 123.0, 234.0))
        return 1;
    if (!checkViewerDpiAndMouse(*second, 90.0, 150.0))
        return 1;

    // Closing the first window must not disturb the second window's scaling or
    // callbacks.
    first.reset();
    if (!checkViewerDpiAndMouse(*second, 180.0, 210.0))
        return 1;
    if (!checkPolledMousePosition(*second))
        return 1;

    return 0;
}
