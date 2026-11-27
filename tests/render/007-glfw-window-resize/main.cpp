// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include <vclib/glfw/application.h>
#include <vclib/glfw/window_manager.h>
#include <vclib/render/canvas.h>
#include <vclib/render/drawers/plain_drawer.h>
#include <vclib/render/drawers/viewer_drawer.h>
#include <vclib/render/render_app.h>

#include <cstdlib>
#include <iostream>

template<typename App>
class PaintCounter : public vcl::PlainDrawer<App>
{
public:
    using vcl::PlainDrawer<App>::PlainDrawer;
    unsigned paints          = 0;
    unsigned lastWidth       = 0;
    unsigned lastHeight      = 0;
    unsigned lastPaintWidth  = 0;
    unsigned lastPaintHeight = 0;

    void onResize(vcl::uint w, vcl::uint h) override
    {
        lastWidth  = w;
        lastHeight = h;
    }

    void onDraw(vcl::uint) override
    {
        ++paints;
        lastPaintWidth  = lastWidth;
        lastPaintHeight = lastHeight;
    }
};

using Window = vcl::RenderApp<
    vcl::glfw::WindowManager,
    vcl::Canvas,
    vcl::ViewerDrawer,
    PaintCounter>;

bool testResizeCallback(Window& window)
{
    GLFWwindow* native = window.glfwWindow();
    auto        callback = glfwSetFramebufferSizeCallback(native, nullptr);
    glfwSetFramebufferSizeCallback(native, callback);
    if (!callback) {
        std::cerr << "Framebuffer resize callback not registered\n";
        return false;
    }

    int width, height;
    glfwGetFramebufferSize(native, &width, &height);
    width += 10;
    height += 10;
    const unsigned before = window.paints;
    callback(native, width, height);
    if (window.paints != before + 1 || window.lastWidth != unsigned(width) ||
        window.lastHeight != unsigned(height) ||
        window.lastPaintWidth != unsigned(width) ||
        window.lastPaintHeight != unsigned(height)) {
        std::cerr << "Framebuffer resize did not resize and repaint the window\n";
        return false;
    }
    return true;
}

/**
 * @brief Test repainting on resize and repeated swap-chain updates after
 * closing the default window.
 */
int main(int argc, char** argv)
{
    if (!std::getenv("VCLIB_RUN_GLFW_WINDOW_TESTS")) {
        std::cerr << "Skipped: set VCLIB_RUN_GLFW_WINDOW_TESTS=1\n";
        return 77;
    }

    vcl::glfw::Application app(argc, argv);
    Window first("First", 400, 300);
    Window second("Second", 400, 300);
    first.show();
    second.show();
    glfwPollEvents();
    first.paint();
    second.paint();

    if (!testResizeCallback(first) || !testResizeCallback(second))
        return 1;

    first.destroyWindow();
    app.unregisterWindow(&first);
    if (glfwSetFramebufferSizeCallback(first.glfwWindow(), nullptr)) {
        std::cerr << "The closed window still has a resize callback\n";
        return 1;
    }
    if (glfwGetWindowAttrib(first.glfwWindow(), GLFW_VISIBLE)) {
        std::cerr << "The closed default window is still visible\n";
        return 1;
    }

    const auto framebuffer = second.frameBuffer();
    for (int i = 0; i < 10; ++i) {
        second.resize(450 + 10 * i, 350 + 10 * i);
        glfwPollEvents();
        second.onGlfwFramebufferSize(900 + 20 * i, 700 + 20 * i);
        second.onGlfwFramebufferSize(910 + 20 * i, 710 + 20 * i);
        if (second.frameBuffer().idx != framebuffer.idx) {
            std::cerr << "Resizing replaced the window framebuffer\n";
            return 1;
        }
        second.paint();
    }

    second.destroyWindow();
    app.unregisterWindow(&second);
    return 0;
}
