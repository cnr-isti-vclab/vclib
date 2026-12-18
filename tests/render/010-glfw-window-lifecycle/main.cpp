// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include "window_test.h"

#include <vclib/glfw/application.h>
#include <vclib/glfw/window_manager.h>
#include <vclib/render/canvas.h>
#include <vclib/render/drawers/plain_drawer.h>
#include <vclib/render/drawers/viewer_drawer.h>
#include <vclib/render/render_app.h>

#include <functional>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <utility>

// written by the drawers when they are closed, read after their destruction
unsigned closes      = 0;
bool     closedAlive = true; // the window was alive when they were closed

template<typename App>
class PaintCounter : public vcl::PlainDrawer<App>
{
protected:
    using vcl::PlainDrawer<App>::derived;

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

    void onClose() override
    {
        ++closes;
        closedAlive &= derived()->glfwWindow() != nullptr;
    }
};

using Window = vcl::RenderApp<
    vcl::glfw::WindowManager,
    vcl::Canvas,
    vcl::ViewerDrawer,
    PaintCounter>;

template<typename App>
class ThrowingClose : public vcl::PlainDrawer<App>
{
public:
    using vcl::PlainDrawer<App>::PlainDrawer;

    void onClose() override { throw std::runtime_error("onClose"); }
};

using ThrowingWindow = vcl::RenderApp<
    vcl::glfw::WindowManager,
    vcl::Canvas,
    PaintCounter,
    ThrowingClose>;

template<typename App>
class PreviewOwner : public vcl::PlainDrawer<App>
{
public:
    using vcl::PlainDrawer<App>::PlainDrawer;
    std::unique_ptr<App> preview;

    void onClose() override { preview.reset(); }
};

bool testCloseWithPreview(vcl::glfw::Application& app)
{
    using Viewer =
        vcl::RenderApp<vcl::glfw::WindowManager, vcl::Canvas, PreviewOwner>;
    auto owner   = std::make_unique<Viewer>();
    auto preview = std::make_unique<Viewer>();
    // Put the preview immediately after its owner in the window registry.
    if (std::less<vcl::glfw::WindowManagerBase*> {}(preview.get(), owner.get()))
        owner.swap(preview);
    owner->preview = std::move(preview);

    glfwSetWindowShouldClose(owner->glfwWindow(), GLFW_TRUE);
    glfwSetWindowShouldClose(owner->preview->glfwWindow(), GLFW_TRUE);
    app.exec();
    if (owner->glfwWindow() || owner->preview) {
        std::cerr << "Closing the owner did not close both windows\n";
        return false;
    }
    return true;
}

bool testResizeCallback(Window& window)
{
    GLFWwindow* native   = window.glfwWindow();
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
    // the callback paints only where event polling blocks during an
    // interactive resize, otherwise exec() paints after the events
    const int  platform = glfwGetPlatform();
    const bool paints =
        platform == GLFW_PLATFORM_WIN32 || platform == GLFW_PLATFORM_COCOA;
    const unsigned before = window.paints;
    callback(native, width, height);
    if (window.lastWidth != unsigned(width) ||
        window.lastHeight != unsigned(height)) {
        std::cerr << "Framebuffer resize did not resize the window\n";
        return false;
    }
    if (window.paints != before + (paints ? 1 : 0)) {
        std::cerr << "Framebuffer resize "
                  << (paints ? "did not repaint" : "repainted")
                  << " the window\n";
        return false;
    }
    if (!paints)
        window.paint();
    if (window.lastPaintWidth != unsigned(width) ||
        window.lastPaintHeight != unsigned(height)) {
        std::cerr << "The window was not painted with the new size\n";
        return false;
    }
    return true;
}

bool closedOnce(unsigned expected, const char* when)
{
    if (closes != expected || !closedAlive) {
        std::cerr << "The drawers were not closed once, with the window alive, "
                  << when << "\n";
        return false;
    }
    return true;
}

/**
 * @brief Test the lifecycle of the GLFW windows: that the window hints set
 * before creating the first window are kept, resizing (repainting where event
 * polling blocks during an interactive resize), repeated swap-chain updates,
 * and that the drawers of a window are closed once, with the window alive:
 * when it is closed, when it is destroyed, when the application closes it
 * (also when the close of a drawer throws, or destroys another window), or
 * when the application is destroyed. Also test that no window can be created
 * without an application.
 */
int main(int argc, char** argv)
{
    if (shouldSkipGlfwWindowTest())
        return WINDOW_TEST_SKIP_CODE;

    auto app = std::make_unique<vcl::glfw::Application>(argc, argv);
    glfwWindowHint(GLFW_DECORATED, GLFW_FALSE);
    Window first("First", 400, 300);
    glfwDefaultWindowHints();
    Window second("Second", 400, 300);
    if (glfwGetWindowAttrib(first.glfwWindow(), GLFW_DECORATED)) {
        std::cerr << "The window hints set before creating the first window "
                     "were discarded\n";
        return 1;
    }
    first.show();
    second.show();
    glfwPollEvents();
    first.paint();
    second.paint();

    if (!testResizeCallback(first) || !testResizeCallback(second))
        return 1;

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

    glfwSetWindowShouldClose(first.glfwWindow(), GLFW_TRUE);
    glfwSetWindowShouldClose(second.glfwWindow(), GLFW_TRUE);
    app->exec();
    if (first.glfwWindow() || second.glfwWindow()) {
        std::cerr << "A closed window was not destroyed\n";
        return 1;
    }
    if (!closedOnce(2, "when the windows were closed"))
        return 1;

    // destroyed without being closed
    auto third = std::make_unique<Window>("Third", 400, 300);
    third->show();
    third->paint();
    third.reset();
    if (!closedOnce(3, "when the window was destroyed"))
        return 1;

    // closed by the application, with a drawer that throws: the other drawers
    // are closed, and the window unregistered and destroyed, before the
    // exception propagates
    {
        ThrowingWindow throwing("Throwing", 400, 300);
        throwing.show();
        throwing.paint();
        glfwSetWindowShouldClose(throwing.glfwWindow(), GLFW_TRUE);
        bool thrown = false;
        try {
            app->exec();
        }
        catch (const std::runtime_error&) {
            thrown = true;
        }
        if (!thrown || throwing.glfwWindow()) {
            std::cerr << "A window whose close threw was not destroyed\n";
            return 1;
        }
        if (!closedOnce(4, "when the close of another drawer threw"))
            return 1;
        // no window is left to run
        app->exec();
    }
    if (!closedOnce(4, "when the close of another drawer threw"))
        return 1;

    if (!testCloseWithPreview(*app))
        return 1;

    // outliving the application
    auto fourth = std::make_unique<Window>("Fourth", 400, 300);
    fourth->show();
    fourth->paint();
    app.reset();
    if (!closedOnce(5, "when the application was destroyed"))
        return 1;
    fourth.reset();
    if (!closedOnce(5, "when the application was destroyed"))
        return 1;

    // no window without an application
    bool thrown = false;
    try {
        Window window("No application", 400, 300);
    }
    catch (const std::runtime_error&) {
        thrown = true;
    }
    if (!thrown) {
        std::cerr << "A window was created without an application\n";
        return 1;
    }
    return 0;
}
