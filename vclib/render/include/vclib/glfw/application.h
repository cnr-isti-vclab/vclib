// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_GLFW_APPLICATION_H
#define VCL_GLFW_APPLICATION_H

#include <GLFW/glfw3.h>
#include <set>

namespace vcl::glfw {

class Application;

template<typename DerivedRenderApp>
class WindowManager;

class WindowManagerBase
{
public:
    virtual ~WindowManagerBase()            = default;
    virtual void        paint()             = 0;
    virtual bool        shouldClose() const = 0;
    virtual GLFWwindow* glfwWindow() const  = 0;

    // GLFW callback handling methods (to be called by Application)
    virtual void onGlfwFramebufferSize(int width, int height)           = 0;
    virtual void onGlfwContentScale(float xscale, float yscale)         = 0;
    virtual void onGlfwKey(int key, int scancode, int action, int mods) = 0;
    virtual void onGlfwMouseButton(int button, int action, int mods)    = 0;
    virtual void onGlfwCursorPos(double xpos, double ypos)              = 0;
    virtual void onGlfwScroll(double xoffset, double yoffset)           = 0;

private:
    friend class Application;

    // Only Application destroys a window, after unregistering it.
    virtual void destroyWindow() = 0;
};

/**
 * @brief Application class for GLFW backend.
 *
 * Create one Application before the GLFW viewers, then call exec(), that runs
 * until all the windows are closed:
 *
 * @code{.cpp}
 * int main(int argc, char** argv)
 * {
 *     vcl::glfw::Application app(argc, argv);
 *     MyViewer viewer;
 *     viewer.show();
 *     return app.exec();
 * }
 * @endcode
 *
 * When the user closes a window, exec() closes its canvas and drawers and
 * destroys the window; the viewer object stays alive until its owner destroys
 * it, but it has no window and no rendering resources anymore: do not call its
 * member functions (e.g. resize(), or the text ones), only destroy it.
 * Destroying the Application does the same with the windows that are still
 * open, before shutting down the render backend and GLFW: the viewers and the
 * drawable objects may be destroyed before or after the Application (with
 * bgfx, before another Application is created: see DrawableObjectConcept).
 *
 * The constructor creates a hidden window: with bgfx, its surface initializes
 * the bgfx context; with OpenGL 2, every window shares its context, so that
 * the OpenGL objects (e.g. textures) are valid in every window. The GLFW window
 * hints set after the constructor (e.g. GLFW_DECORATED) apply to the viewers
 * created next.
 */
class Application
{
public:
    Application(int& argc, char** argv);
    Application(const Application&)            = delete;
    Application& operator=(const Application&) = delete;
    ~Application();

    int exec();

#ifdef VCLIB_RENDER_BACKEND_BGFX
    void initBgfxContext();
#endif

#ifdef VCLIB_RENDER_BACKEND_OPENGL2
    GLFWwindow* openGLShareWindow() const;
#endif

    static Application* instance();

private:
    template<typename>
    friend class WindowManager;

    // Only a WindowManager registers and unregisters itself.
    void registerWindow(WindowManagerBase* win);
    void unregisterWindow(WindowManagerBase* win);

    using WindowRegistry = std::set<WindowManagerBase*>;

    static Application* s_instance;
    WindowRegistry      mWindows;
#ifdef VCLIB_RENDER_BACKEND_BGFX
    GLFWwindow* mBgfxDefaultWindow = nullptr;
#endif
#ifdef VCLIB_RENDER_BACKEND_OPENGL2
    GLFWwindow* mOpenGLShareWindow = nullptr;
#endif

    GLFWwindow* hiddenWindow() const
    {
#ifdef VCLIB_RENDER_BACKEND_BGFX
        return mBgfxDefaultWindow;
#elif defined(VCLIB_RENDER_BACKEND_OPENGL2)
        return mOpenGLShareWindow;
#else
        return nullptr;
#endif
    }

    void closeWindow(WindowRegistry::iterator it);

    // Centralized static GLFW callbacks
    static void framebufferSizeCallback(
        GLFWwindow* window,
        int         width,
        int         height);
    static void contentScaleCallback(
        GLFWwindow* window,
        float       xscale,
        float       yscale);
    static void keyCallback(
        GLFWwindow* window,
        int         key,
        int         scancode,
        int         action,
        int         mods);
    static void mouseButtonCallback(
        GLFWwindow* window,
        int         button,
        int         action,
        int         mods);
    static void cursorPosCallback(GLFWwindow* window, double xpos, double ypos);
    static void scrollCallback(
        GLFWwindow* window,
        double      xoffset,
        double      yoffset);
};

} // namespace vcl::glfw

#endif // VCL_GLFW_APPLICATION_H
