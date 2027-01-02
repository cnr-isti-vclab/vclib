// VCLib - Visual Computing Library
// Copyright (C) 2021-2027 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include "window_test.h"

// include imgui BEFORE glfw (on linux/x11)
#include <imgui/imgui.h>

#include <imgui/backends/imgui_impl_glfw.h>

// The scale of the display, or a forced one when it is 1, so the conversion to
// logical pixels is tested on every machine.
inline float testScale(GLFWwindow* window)
{
    const float scale = ImGui_ImplGlfw_GetContentScaleForWindow(window);
    return scale > 1.0f ? scale : 1.5f;
}

// the ImGuiDrawer below asks for the scale to the function above
#define ImGui_ImplGlfw_GetContentScaleForWindow testScale

#include <vclib/imgui/imgui_drawer.h>

#include <vclib/glfw/application.h>
#include <vclib/glfw/window_manager.h>
#include <vclib/render/canvas.h>
#include <vclib/render/drawers/event_drawer.h>
#include <vclib/render/render_app.h>

#include <GLFW/glfw3.h>

#include <cmath>
#include <iostream>
#include <memory>
#include <string>

// Records what ImGui knows in each frame.
template<typename App>
class ImGuiProbe : public vcl::imgui::ImGuiDrawer<App>
{
    using Base = vcl::imgui::ImGuiDrawer<App>;

public:
    using Base::Base;

    ImVec2 displaySize;
    ImVec2 scale;
    ImVec2 mousePos;
    ImVec2 clickPos;
    int    clicks = 0;

    void onInit(vcl::uint viewId) override
    {
        Base::onInit(viewId);
        ImGuiIO& io                   = ImGui::GetIO();
        io.IniFilename                = nullptr;
        io.ConfigDebugIgnoreFocusLoss = true;
    }

    void onDraw(vcl::uint viewId) override
    {
        Base::onDraw(viewId);

        const ImGuiIO& io = ImGui::GetIO();
        displaySize       = io.DisplaySize;
        scale             = io.DisplayFramebufferScale;
        mousePos          = io.MousePos;
        if (io.MouseClicked[0]) {
            clickPos = io.MouseClickedPos[0];
            ++clicks;
        }
    }
};

// Records the position of the mouse given to the drawers.
template<typename App>
class MouseProbe : public vcl::EventDrawer<App>
{
public:
    using vcl::EventDrawer<App>::EventDrawer;

    double mouseX = -1.0;
    double mouseY = -1.0;

    bool onMouseMove(double x, double y, const vcl::KeyModifiers&) override
    {
        mouseX = x;
        mouseY = y;
        return false;
    }
};

using Viewer = vcl::
    RenderApp<vcl::glfw::WindowManager, vcl::Canvas, ImGuiProbe, MouseProbe>;

// ImGui keeps only the integer part of the positions
bool checkNear(
    const std::string& what,
    double             x,
    double             y,
    double             expectedX,
    double             expectedY,
    double             tolerance = 1.0)
{
    if (std::abs(x - expectedX) <= tolerance &&
        std::abs(y - expectedY) <= tolerance)
        return true;
    std::cerr << what << ": " << x << ", " << y << " instead of " << expectedX
              << ", " << expectedY << "\n";
    return false;
}

// Clicks in the point (x, y) of the window, in the coordinates of GLFW.
bool checkSizeAndClick(Viewer& viewer, double x, double y)
{
    GLFWwindow* window = viewer.glfwWindow();

    // let the events of a new window arrive
    for (int i = 0; i < 3; ++i) {
        glfwPollEvents();
        viewer.paint();
    }

    int winW = 0, winH = 0, fbW = 0, fbH = 0;
    glfwGetWindowSize(window, &winW, &winH);
    glfwGetFramebufferSize(window, &fbW, &fbH);
    const double scale = testScale(window);
    // 1 on Windows and X11, the density of the display on macOS and Wayland
    const double density = double(fbW) / double(winW);

    bool ok = checkNear(
        "Scale of the framebuffer",
        viewer.scale.x,
        viewer.scale.y,
        scale * density,
        scale * density,
        1e-3);
    ok &= checkNear(
        "Size of the framebuffer",
        viewer.displaySize.x * viewer.scale.x,
        viewer.displaySize.y * viewer.scale.y,
        fbW,
        fbH,
        1e-2);

    // the callbacks that GLFW would call
    const auto cursorPos = glfwSetCursorPosCallback(window, nullptr);
    glfwSetCursorPosCallback(window, cursorPos);
    const auto mouseButton = glfwSetMouseButtonCallback(window, nullptr);
    glfwSetMouseButtonCallback(window, mouseButton);

    const int clicks = viewer.clicks;
    cursorPos(window, x, y);
    mouseButton(window, GLFW_MOUSE_BUTTON_LEFT, GLFW_PRESS, 0);
    viewer.paint();
    mouseButton(window, GLFW_MOUSE_BUTTON_LEFT, GLFW_RELEASE, 0);
    viewer.paint();
    viewer.paint();

    if (viewer.clicks != clicks + 1) {
        std::cerr << "ImGui got " << viewer.clicks - clicks
                  << " clicks instead of 1\n";
        ok = false;
    }
    ok &= checkNear(
        "Click in ImGui",
        viewer.clickPos.x,
        viewer.clickPos.y,
        x / scale,
        y / scale);
    ok &= checkNear(
        "Mouse in the canvas",
        viewer.mouseX,
        viewer.mouseY,
        x * density,
        y * density);
    return ok;
}

// When the mouse is out of a focused window, the ImGui backend reads its
// position by itself.
bool checkMouseOutside(Viewer& viewer)
{
    GLFWwindow* window = viewer.glfwWindow();

    glfwFocusWindow(window);
    for (int i = 0; i < 20 && !glfwGetWindowAttrib(window, GLFW_FOCUSED); ++i)
        glfwWaitEventsTimeout(0.05);
    if (!glfwGetWindowAttrib(window, GLFW_FOCUSED)) {
        std::cerr << "Mouse outside not checked: the window has no focus\n";
        return true;
    }

    const auto cursorEnter = glfwSetCursorEnterCallback(window, nullptr);
    glfwSetCursorEnterCallback(window, cursorEnter);
    cursorEnter(window, GLFW_FALSE);

    // repeat it if the real mouse moves in the meantime
    double x = 0.0, y = 0.0, newX = 0.0, newY = 0.0;
    for (int i = 0; i < 10; ++i) {
        glfwGetCursorPos(window, &x, &y);
        viewer.paint();
        viewer.paint();
        glfwGetCursorPos(window, &newX, &newY);
        if (x == newX && y == newY)
            break;
    }
    const double scale = testScale(window);
    return checkNear(
        "Mouse outside",
        viewer.mousePos.x,
        viewer.mousePos.y,
        x / scale,
        y / scale);
}

/**
 * @brief Test that ImGui works in logical pixels in a GLFW window of a display
 * with a scale: the size, the scale of the framebuffer and the clicks, while
 * the canvas keeps the physical pixels. With two windows, closing one of them
 * leaves the other as it is.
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

    float displayScale = 1.0f;
    glfwGetWindowContentScale(first->glfwWindow(), &displayScale, nullptr);
    std::cerr << "Scale of the display " << displayScale << ", tested "
              << testScale(first->glfwWindow()) << "\n";

    bool ok = checkSizeAndClick(*first, 123.0, 234.0);
    ok &= checkSizeAndClick(*second, 90.0, 150.0);

    first.reset();
    ok &= checkSizeAndClick(*second, 180.0, 210.0);
    ok &= checkMouseOutside(*second);

    return ok ? 0 : 1;
}
