// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_GLFW_WINDOW_MANAGER_H
#define VCL_GLFW_WINDOW_MANAGER_H

#include "detail/window_manager_native.h"
#include "input.h"

#include <vclib/glfw/application.h>
#include <vclib/render/concepts/render_app.h>
#include <vclib/render/window_managers.h>
#include <vclib/space/core/point.h>

#include <GLFW/glfw3.h>

#include <stdexcept>
#include <string>

namespace vcl::glfw {



template<typename DerivedRenderApp>
class WindowManager : public WindowManagerBase
{
    std::string mTitle;

    // double click management
    static constexpr int NO_BUTTON = GLFW_MOUSE_BUTTON_LAST + 1;

    // delta time between two clicks
    static constexpr double DOUBLE_CLICK_TIME_SECS   = 0.25;
    static constexpr double DOUBLE_CLICK_DIST_PIXELS = 4.0; // pixels?

    double  mLastPressedTime   = 0.0;
    int     mLastPressedButton = NO_BUTTON;
    Point2d mLastPressedPos    = {0, 0};

protected:
    // the actual GLFW window handle and content scaling factors
    GLFWwindow* mWindow = nullptr;
    float       mScaleX = 1.0f; // content scaling
    float       mScaleY = 1.0f;

public:
    /**
     * @brief The ParentType is the type of the parent class. It is used to
     * initialize the base class (if any). In the glfw::WindowManager, the
     * parent class is void and it is not managed.
     */
    using ParentType = void;

    /**
     * @brief The WINDOW_MANAGER_ID is the ID of the window manager. It is used
     * to identify the window manager implementation (if necessary) by the
     * DerivedRenderApp class.
     */
    static const uint WINDOW_MANAGER_ID = WindowManagerId::GLFW_WINDOW;

    // The window and its context are ready when the constructor returns.
    static constexpr bool DEFER_RENDER_INIT = false;

    WindowManager(ParentType* parent = nullptr) :
            WindowManager("", 1024, 768, parent)
    {
    }

    /**
     * @brief Creates the GLFW window.
     *
     * @throws std::runtime_error if no vcl::glfw::Application exists, or if
     * the window cannot be created.
     */
    WindowManager(
        const std::string& windowTitle,
        uint               width  = 1024,
        uint               height = 768,
        ParentType*               = nullptr) : mTitle(windowTitle)
    {
        static_assert(
            RenderAppConcept<DerivedRenderApp>,
            "The DerivedRenderApp must satisfy the RenderAppConcept.");

        // force Application check
        auto* glfwApp = Application::instance();
        if (!glfwApp) {
            throw std::runtime_error(
                "A vcl::glfw::Application must be created before any GLFW "
                "window");
        }

        // window whose OpenGL context is shared by the new one (OpenGL 2 only)
        GLFWwindow* shareWindow = nullptr;

#if defined(VCLIB_RENDER_BACKEND_BGFX)
        glfwApp->initBgfxContext();
        glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
        glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);
#if defined(__APPLE__)
        glfwWindowHint(GLFW_COCOA_RETINA_FRAMEBUFFER, GLFW_TRUE);
#endif
#elif defined(VCLIB_RENDER_BACKEND_OPENGL2)
        shareWindow = glfwApp->openGLShareWindow();
        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 2);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
        glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);
#endif

        glfwWindowHint(GLFW_SCALE_TO_MONITOR, GLFW_TRUE);

        mWindow = glfwCreateWindow(
            width, height, windowTitle.c_str(), nullptr, shareWindow);
        if (!mWindow)
            throw std::runtime_error("Failed to create the GLFW window");

#ifdef VCLIB_RENDER_BACKEND_OPENGL2
        glfwMakeContextCurrent(mWindow);
#endif

        // get content scale (e.g. for macOS retina displays)
        glfwGetWindowContentScale(mWindow, &mScaleX, &mScaleY);

        glfwApp->registerWindow(this, [](WindowManagerBase* win) {
            static_cast<WindowManager*>(win)->destroyWindow();
        });
    }

    virtual ~WindowManager() {
        if (Application::instance()) {
            Application::instance()->unregisterWindow(this);
        }
        cleanup();
    }

    const std::string& windowTitle() const { return mTitle; }

    void setWindowTitle(const std::string& title)
    {
        mTitle = title;
        glfwSetWindowTitle(mWindow, mTitle.c_str());
    }

    uint width() const
    {
        int width, height;
        glfwGetWindowSize(mWindow, &width, &height);
        return width;
    }

    uint height() const
    {
        int width, height;
        glfwGetWindowSize(mWindow, &width, &height);
        return height;
    }

    void resize(uint width, uint height)
    {
        glfwSetWindowSize(mWindow, width, height);
    }

    void show()
    {
        glfwShowWindow(mWindow);
    }

    void hide()
    {
        glfwHideWindow(mWindow);
    }

    void showMaximized()
    {
        glfwMaximizeWindow(mWindow);
        show();
    }

    /**
     * @brief Returns true if the window is minimized (i.e. iconified), false
     * otherwise.
     * @return true if the window is minimized, false otherwise.
     */
    bool isMinimized() const
    {
        return glfwGetWindowAttrib(mWindow, GLFW_ICONIFIED);
    }

    // required by the WindowManagerConcept
    // because when the Canvas draws, then it requires the WindowManger to
    // update. Here is empty because Application::exec() paints every window
    // at each iteration of its loop.
    void update() {}

    void setContinuousRedraw(bool enabled) { (void) enabled; }

    Point2f dpiScale() const { return Point2f(mScaleX, mScaleY); }

    void* winId() const { return detail::WindowManagerNative::winId(mWindow); }

    static void* displayId()
    {
        return detail::WindowManagerNative::displayId();
    }

    static vcl::NativeWindowHandleType handleType()
    {
        return detail::WindowManagerNative::handleType();
    }


    // WindowManagerBase interface implementation
    void paint() override {
#ifdef VCLIB_RENDER_BACKEND_OPENGL2
        glfwMakeContextCurrent(mWindow);
#endif
        DerivedRenderApp::WM::paint(derived());
#ifdef VCLIB_RENDER_BACKEND_OPENGL2
        glfwSwapBuffers(mWindow);
#endif
    }

    bool shouldClose() const override {
        return glfwWindowShouldClose(mWindow);
    }

    GLFWwindow* glfwWindow() const override {
        return mWindow;
    }

private:
    void destroyWindow()
    {
        if (mWindow) {
            glfwSetFramebufferSizeCallback(mWindow, nullptr);
            // the render resources must be released while the window is valid
            // (and, with OpenGL, while its context is current); the window is
            // destroyed also when that throws
            try {
#ifdef VCLIB_RENDER_BACKEND_OPENGL2
                runInRenderContext(
                    [this] { DerivedRenderApp::WM::close(derived()); });
#else
                DerivedRenderApp::WM::close(derived());
#endif
            }
            catch (...) {
                cleanup();
                throw;
            }
            cleanup();
        }
    }

public:
    // WindowManagerBase GLFW callback interface implementation
    void onGlfwFramebufferSize(int width, int height) override {
        glfwFramebufferSizeCallback(mWindow, width, height);
    }

    void onGlfwContentScale(float xscale, float yscale) override {
        glfwContentScaleCallback(mWindow, xscale, yscale);
    }

    void onGlfwKey(int key, int scancode, int action, int mods) override {
        glfwKeyCallback(mWindow, key, scancode, action, mods);
    }

    void onGlfwMouseButton(int button, int action, int mods) override {
        glfwMouseButtonCallback(mWindow, button, action, mods);
    }

    void onGlfwCursorPos(double xpos, double ypos) override {
        glfwCursorPosCallback(mWindow, xpos, ypos);
    }

    void onGlfwScroll(double xoffset, double yoffset) override {
        glfwScrollCallback(mWindow, xoffset, yoffset);
    }

protected:
    void* windowPtr() { return reinterpret_cast<void*>(mWindow); }

    // callbacks
    virtual void glfwFramebufferSizeCallback(GLFWwindow*, int width, int height)
    {
#ifdef VCLIB_RENDER_BACKEND_OPENGL2
        glfwMakeContextCurrent(mWindow);
#endif
        DerivedRenderApp::WM::resize(derived(), width, height);
    }

    virtual void glfwContentScaleCallback(
        GLFWwindow*,
        float xscale,
        float yscale)
    {
        mScaleX = xscale;
        mScaleY = yscale;

        int width, height;
        glfwGetFramebufferSize(mWindow, &width, &height);
#ifdef VCLIB_RENDER_BACKEND_OPENGL2
        glfwMakeContextCurrent(mWindow);
#endif
        DerivedRenderApp::WM::resize(derived(), width, height);
    }

    virtual void glfwKeyCallback(
        GLFWwindow*,
        int key,
        int,
        int action,
        int mods)
    {
        // Fix modifiers: some GLFW backends (e.g., X11, Wayland) may report
        // incorrect modifier states when the modifier key itself is
        // pressed/released: https://github.com/glfw/glfw/issues/1630
        mods = fixKeyboardMods(key, action, mods);

        // GLFW modifiers are always set
        DerivedRenderApp::WM::setModifiers(
            derived(), glfw::fromGLFW((glfw::KeyboardModifiers) mods));

        vcl::Key::Enum k = glfw::fromGLFW((glfw::Key) key);

        if (action == GLFW_PRESS || action == GLFW_REPEAT) {
            DerivedRenderApp::WM::keyPress(derived(), k);
        }
        else if (action == GLFW_RELEASE) {
            DerivedRenderApp::WM::keyRelease(derived(), k);
        }
    }

    virtual void glfwMouseButtonCallback(
        GLFWwindow* win,
        int         button,
        int         action,
        int         mods)
    {
        vcl::MouseButton::Enum btn = glfw::fromGLFW((glfw::MouseButton) button);

        DerivedRenderApp::WM::setModifiers(
            derived(), glfw::fromGLFW((glfw::KeyboardModifiers) mods));

        Point2d pos;
        Point2f scale;
        glfwGetCursorPos(win, &pos.x(), &pos.y());
#if defined(__APPLE__)
        // macOS has coherent coordinates with content scale
        pos.x() *= dpiScale().x();
        pos.y() *= dpiScale().y();
#elif defined(__linux__)
        // Wayland on Linux requires scaling to match framebuffer dimensions
        if (handleType() == vcl::NativeWindowHandleType::WAYLAND) {
            pos.x() *= dpiScale().x();
            pos.y() *= dpiScale().y();
        }
#endif

        if (action == GLFW_PRESS) {
            // handle double click
            const double timeSeconds = glfwGetTime();

            if (timeSeconds - mLastPressedTime < DOUBLE_CLICK_TIME_SECS &&
                button == mLastPressedButton &&
                (mLastPressedPos - pos).norm() < DOUBLE_CLICK_DIST_PIXELS) {
                mLastPressedTime   = 0.0;
                mLastPressedButton = NO_BUTTON;
                DerivedRenderApp::WM::mouseDoubleClick(
                    derived(), btn, pos.x(), pos.y());
            }
            else {
                mLastPressedTime   = timeSeconds;
                mLastPressedButton = button;
                mLastPressedPos    = pos;
                DerivedRenderApp::WM::mousePress(
                    derived(), btn, pos.x(), pos.y());
            }
        }
        else if (action == GLFW_RELEASE) {
            DerivedRenderApp::WM::mouseRelease(
                derived(), btn, pos.x(), pos.y());
        }
    }

    virtual void glfwCursorPosCallback(GLFWwindow*, double xpos, double ypos)
    {
#if defined(__APPLE__)
        // macOS has coherent coordinates with content scale
        xpos *= dpiScale().x();
        ypos *= dpiScale().y();
#elif defined(__linux__)
        // Wayland on Linux requires scaling to match framebuffer dimensions
        if (handleType() == vcl::NativeWindowHandleType::WAYLAND) {
            xpos *= dpiScale().x();
            ypos *= dpiScale().y();
        }
#endif
        DerivedRenderApp::WM::mouseMove(derived(), xpos, ypos);
    }

    virtual void glfwScrollCallback(GLFWwindow*, double xoffset, double yoffset)
    {
        {
            // This is ok for macOS
            // TODO: check other platforms
            // TODO: check if content scale must be used
            const double TO_PIXEL_FACTOR = 10;
            DerivedRenderApp::WM::mouseScroll(
                derived(),
                xoffset * TO_PIXEL_FACTOR,
                yoffset * TO_PIXEL_FACTOR);
        }
    }

protected:
#ifdef VCLIB_RENDER_BACKEND_OPENGL2
    // Calls fn with the OpenGL context of the window current, then restores
    // the previous one. The RenderApp uses it to close the canvas and the
    // drawers.
    void runInRenderContext(auto&& fn)
    {
        // restores the previous context also when fn throws
        struct Restorer
        {
            GLFWwindow* previous = glfwGetCurrentContext();

            ~Restorer() { glfwMakeContextCurrent(previous); }
        } restorer;

        if (mWindow)
            glfwMakeContextCurrent(mWindow);
        fn();
    }
#endif

private:
    void cleanup()
    {
        if (mWindow) {
            glfwSetFramebufferSizeCallback(mWindow, nullptr);
            glfwDestroyWindow(mWindow);
            mWindow = nullptr;
        }
    }

    auto* derived() { return static_cast<DerivedRenderApp*>(this); }

    const auto* derived() const
    {
        return static_cast<const DerivedRenderApp*>(this);
    }

    static int fixKeyboardMods(int key, int action, int mods)
    {
        switch (key) {
        case GLFW_KEY_LEFT_SHIFT:
        case GLFW_KEY_RIGHT_SHIFT:
            return (action != GLFW_RELEASE) ? mods | GLFW_MOD_SHIFT :
                                              mods & (~GLFW_MOD_SHIFT);
        case GLFW_KEY_LEFT_CONTROL:
        case GLFW_KEY_RIGHT_CONTROL:
            return (action != GLFW_RELEASE) ? mods | GLFW_MOD_CONTROL :
                                              mods & (~GLFW_MOD_CONTROL);
        case GLFW_KEY_LEFT_ALT:
        case GLFW_KEY_RIGHT_ALT:
            return (action != GLFW_RELEASE) ? mods | GLFW_MOD_ALT :
                                              mods & (~GLFW_MOD_ALT);
        case GLFW_KEY_LEFT_SUPER:
        case GLFW_KEY_RIGHT_SUPER:
            return (action != GLFW_RELEASE) ? mods | GLFW_MOD_SUPER :
                                              mods & (~GLFW_MOD_SUPER);
        default: break;
        }

        return mods;
    }
};

} // namespace vcl::glfw

#endif // VCL_GLFW_WINDOW_MANAGER_H
