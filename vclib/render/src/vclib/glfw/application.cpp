// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include <vclib/glfw/application.h>
#include <vclib/glfw/detail/window_manager_native.h>

#ifdef VCLIB_RENDER_BACKEND_BGFX
#include <vclib/bgfx/context.h>
#endif

#ifdef VCLIB_RENDER_BACKEND_OPENGL2
#include <vclib/glfw/detail/context_restorer.h>
#include <vclib/opengl2/shared_context.h>
#endif

#include <iostream>
#include <stdexcept>

namespace vcl::glfw {

namespace detail {

inline void glfwErrorCallback(int error, const char* description)
{
    std::cerr << "GLFW error: " << error << ": " << description << std::endl;
}

} // namespace detail

Application* Application::s_instance = nullptr;

// Centralized static GLFW callbacks
void Application::framebufferSizeCallback(GLFWwindow* window, int width, int height) {
    auto* wm = static_cast<WindowManagerBase*>(glfwGetWindowUserPointer(window));
    if (wm) {
        wm->onGlfwFramebufferSize(width, height);
        // Event polling can block during an interactive resize.
        if (width > 0 && height > 0)
            wm->paint();
    }
}

void Application::contentScaleCallback(GLFWwindow* window, float xscale, float yscale) {
    auto* wm = static_cast<WindowManagerBase*>(glfwGetWindowUserPointer(window));
    if (wm) wm->onGlfwContentScale(xscale, yscale);
}

void Application::keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    auto* wm = static_cast<WindowManagerBase*>(glfwGetWindowUserPointer(window));
    if (wm) wm->onGlfwKey(key, scancode, action, mods);
}

void Application::mouseButtonCallback(GLFWwindow* window, int button, int action, int mods) {
    auto* wm = static_cast<WindowManagerBase*>(glfwGetWindowUserPointer(window));
    if (wm) wm->onGlfwMouseButton(button, action, mods);
}

void Application::cursorPosCallback(GLFWwindow* window, double xpos, double ypos) {
    auto* wm = static_cast<WindowManagerBase*>(glfwGetWindowUserPointer(window));
    if (wm) wm->onGlfwCursorPos(xpos, ypos);
}

void Application::scrollCallback(GLFWwindow* window, double xoffset, double yoffset) {
    auto* wm = static_cast<WindowManagerBase*>(glfwGetWindowUserPointer(window));
    if (wm) wm->onGlfwScroll(xoffset, yoffset);
}

Application* Application::instance() {
    return s_instance;
}

Application::Application(int& /*argc*/, char** /*argv*/) {
    if (s_instance) {
        throw std::runtime_error("vcl::glfw::Application can only be instantiated once!");
    }
    s_instance = this;
    glfwSetErrorCallback(detail::glfwErrorCallback);
    if (!glfwInit()) {
        s_instance = nullptr;
        throw std::runtime_error("Failed to initialize GLFW");
    }

    // Create the hidden window now and reset the window hints afterwards, so
    // any hints the caller sets before creating a viewer are preserved.
#ifdef VCLIB_RENDER_BACKEND_BGFX
    // default surface of bgfx, see initBgfxContext()
    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);
    mBgfxDefaultWindow = glfwCreateWindow(1, 1, "", nullptr, nullptr);
#elif defined(VCLIB_RENDER_BACKEND_OPENGL2)
    // window whose OpenGL context is shared by every window, see
    // openGLShareWindow()
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 2);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
    glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);
    mOpenGLShareWindow = detail::createContextWindow(1, 1, "", nullptr);
#endif
    glfwDefaultWindowHints();
#if defined(VCLIB_RENDER_BACKEND_BGFX) || defined(VCLIB_RENDER_BACKEND_OPENGL2)
    if (!hiddenWindow()) {
        glfwTerminate();
        s_instance = nullptr;
        throw std::runtime_error("Failed to create the hidden GLFW window");
    }
#endif
}

Application::~Application() {
    // windows that outlive the application are closed now, while glfw (and
    // the render context) are still alive
    while (!mWindows.empty())
        closeWindow(mWindows.begin());

#ifdef VCLIB_RENDER_BACKEND_BGFX
    vcl::Context::shutdown();
    // the default surface must outlive every window and bgfx
    if (mBgfxDefaultWindow)
        glfwDestroyWindow(mBgfxDefaultWindow);
#endif
#ifdef VCLIB_RENDER_BACKEND_OPENGL2
    // the last window of the share group: its resources are gone
    if (mOpenGLShareWindow)
        detail::destroyContextWindow(mOpenGLShareWindow);
    vcl::detail::sharedOpenGLContextDestroyed();
#endif
    glfwTerminate();
    s_instance = nullptr;
}

#ifdef VCLIB_RENDER_BACKEND_BGFX
/**
 * Initializes bgfx with an application-owned hidden window as its default
 * surface, so it remains valid after individual GLFW windows are destroyed.
 * Visible windows use separate swap chains, which the renderer must support.
 * An existing headless context is accepted, but a context using an unrelated
 * default window is rejected.
 */
void Application::initBgfxContext()
{
    const bool initializing = !vcl::Context::isInitialized();
    if (initializing) {
        vcl::Context::init(
            detail::WindowManagerNative::winId(mBgfxDefaultWindow),
            detail::WindowManagerNative::displayId(),
            detail::WindowManagerNative::handleType());
    }
    else if (
        !vcl::Context::instance().isHeadless() &&
        !vcl::Context::instance().isDefaultWindow(
            detail::WindowManagerNative::winId(mBgfxDefaultWindow))) {
        throw std::runtime_error(
            "GLFW windows require a bgfx context initialized by GLFW or "
            "a headless bgfx context");
    }

    if (!(bgfx::getCaps()->supported & BGFX_CAPS_SWAP_CHAIN)) {
        if (initializing)
            vcl::Context::shutdown();
        throw std::runtime_error(
            "The bgfx renderer does not support GLFW window swap chains");
    }
}
#endif

#ifdef VCLIB_RENDER_BACKEND_OPENGL2
/**
 * Returns an application-owned hidden window whose OpenGL context is shared by
 * every GLFW window. The textures of the drawable objects and of ImGui are then
 * valid in every window, also after the window where they were created is
 * destroyed, as with Qt::AA_ShareOpenGLContexts in the Qt windows. The objects
 * that own OpenGL resources release them with its context current when no
 * window is available (see vcl::callWithSharedOpenGLContext()).
 */
GLFWwindow* Application::openGLShareWindow() const
{
    return mOpenGLShareWindow;
}
#endif

void Application::registerWindow(WindowManagerBase* win, CloseCallback close) {
    if (!close)
        throw std::invalid_argument("A GLFW window requires a close callback");
    mWindows.emplace(win, close);
    
    GLFWwindow* window = win->glfwWindow();
    glfwSetWindowUserPointer(window, win);
    
    // Set all GLFW callbacks for this window
    glfwSetFramebufferSizeCallback(window, &Application::framebufferSizeCallback);
    glfwSetWindowContentScaleCallback(window, &Application::contentScaleCallback);
    glfwSetKeyCallback(window, &Application::keyCallback);
    glfwSetCursorPosCallback(window, &Application::cursorPosCallback);
    glfwSetMouseButtonCallback(window, &Application::mouseButtonCallback);
    glfwSetScrollCallback(window, &Application::scrollCallback);
}

void Application::unregisterWindow(WindowManagerBase* win) {
    mWindows.erase(win);
}

void Application::closeWindow(WindowRegistry::iterator it) {
    const auto [win, close] = *it;
    // Unregister first because the callback may throw or close another window.
    mWindows.erase(it);
    close(win);
}

int Application::exec() {
    while (!mWindows.empty()) {
        glfwPollEvents();
        
        for (auto it = mWindows.begin(); it != mWindows.end(); ) {
            WindowManagerBase* win = it->first;
            if (win->shouldClose()) {
                closeWindow(it);
                // A close callback may have destroyed the next window.
                it = mWindows.upper_bound(win);
            } else {
                ++it;
            }
        }
        
        for (const auto& [win, close] : mWindows)
            win->paint();
    }
    return 0;
}

} // namespace vcl::glfw
