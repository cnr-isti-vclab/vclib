// VCLib - Visual Computing Library
// Copyright (C) 2021-2027 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IMGUI_IMGUI_DRAWER_H
#define VCL_IMGUI_IMGUI_DRAWER_H

#include <vclib/imgui/style.h>
#include <vclib/render/drawers/event_drawer.h>
#include <vclib/render/window_managers.h>

// Include the render backand imgui implementation
#ifdef VCLIB_RENDER_BACKEND_OPENGL2
#include <imgui/backends/imgui_impl_opengl2.h>
#elif defined(VCLIB_RENDER_BACKEND_BGFX)
#include <vclib/bgfx/context.h>
#include <vclib/bgfx_imgui/imgui_impl_bgfx.h>
#endif

// Include the event backend imgui implementations
#ifdef VCLIB_WITH_GLFW
#include <imgui/backends/imgui_impl_glfw.h>

#include <GLFW/glfw3.h>
#endif
#ifdef VCLIB_WITH_QT
#include <vclib/qt_imgui/imgui_impl_qt.h>
#endif

namespace vcl::imgui {

/**
 * @brief The ImGuiDrawer class sets up Dear ImGui for the window of a
 * RenderApp: list it before the drawers that use ImGui, which then call the
 * ImGui functions in their `onDraw`.
 *
 * Each ImGuiDrawer owns an ImGui context, created in `onInit` and destroyed in
 * `onClose`, and makes it current at each draw and event. Unlike the other
 * drawers, it depends on both the window manager (GLFW or Qt widget) and the
 * render backend, because the ImGui backends do.
 *
 * ImGui works in logical pixels on all the platforms: the scale of the display
 * is in `io.DisplayFramebufferScale`, and sizes and fonts must not be scaled
 * (`io.ConfigDpiScaleFonts` must stay off).
 */
template<typename DerivedRenderApp>
class ImGuiDrawer : public BlockerEventDrawer<DerivedRenderApp>
{
    using Base = BlockerEventDrawer<DerivedRenderApp>;

#ifdef VCLIB_RENDER_BACKEND_BGFX
    bgfx::ViewId mImguiViewId = BGFX_INVALID_VIEW;
#endif

    // each drawer owns its own context, backends operate on the current one
    ImGuiContext* mContext = nullptr;

protected:
    using DRA = DerivedRenderApp;
    using Base::derived;

public:
    ImGuiDrawer()
    {
        static_assert(
            DRA::WINDOW_MANAGER_ID == WindowManagerId::GLFW_WINDOW ||
                DRA::WINDOW_MANAGER_ID == WindowManagerId::QT_WIDGET,
            "ImGuiDrawer supports only glfw::WindowManager or "
            "qt::WidgetManager.");
    }

    ImGuiDrawer(uint, uint) : ImGuiDrawer() {}

    virtual void onInit(uint)
    {
        // Known limitation (OpenGL 2 only, not handled): when Qt moves the
        // widget to another top-level window, it may give it a new context.
        // The ImGui textures are still valid there only if
        // Qt::AA_ShareOpenGLContexts is set before the QApplication is
        // created, as vcl::qt::Application does. If the application creates
        // its own QApplication without it, the new context does not share
        // them: ImGui's textures (and the textures of the OpenGL 2 drawable
        // objects) belong to the destroyed context, and they are not drawn
        // anymore.

#ifdef VCLIB_RENDER_BACKEND_BGFX
        mImguiViewId = vcl::Context::instance().requestViewId(false);
        assert(vcl::Context::instance().isValidViewId(mImguiViewId));
#endif

        // setup ImGui context
        IMGUI_CHECKVERSION();
        mContext = ImGui::CreateContext();
        // CreateContext() makes the new context current only if there is none
        ImGui::SetCurrentContext(mContext);
        ImGuiIO& io = ImGui::GetIO();
        // Enable Keyboard Controls
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
        // Enable Gamepad Controls
        // io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;
        // setup modern ImGui style and fonts (before the first frame)
        setupModernStyle();
        setupModernFonts(16.0f);

#ifdef VCLIB_WITH_GLFW
        if constexpr (DRA::WINDOW_MANAGER_ID == WindowManagerId::GLFW_WINDOW) {
            GLFWwindow* mWindow = derived()->glfwWindow();
            // the positions of the mouse arrive through onMouseMove(), that
            // converts them: ImGui must not install its own callback
            GLFWcursorposfun cursorPosCallback =
                glfwSetCursorPosCallback(mWindow, nullptr);
            // setup platform/RenderApp backends (GLFW and ImGui)
#ifdef VCLIB_RENDER_BACKEND_OPENGL2
            ImGui_ImplGlfw_InitForOpenGL(mWindow, true);
            ImGui_ImplOpenGL2_Init();
#elif defined(VCLIB_RENDER_BACKEND_BGFX)
            ImGui_ImplGlfw_InitForOther(mWindow, true);
            ImGui_ImplBgfx_Init();
#endif // VCLIB_RENDER_BACKEND_*
            glfwSetCursorPosCallback(mWindow, cursorPosCallback);
        }
#endif // VCLIB_WITH_GLFW
#ifdef VCLIB_WITH_QT
        if constexpr (DRA::WINDOW_MANAGER_ID == WindowManagerId::QT_WIDGET) {
            QWidget* mWindow = derived(); // the RenderApp is the QWidget
            // setup platform/RenderApp backends (Qt and ImGui)
            ImGui_ImplQt_Init(mWindow);
#ifdef VCLIB_RENDER_BACKEND_OPENGL2
            ImGui_ImplOpenGL2_Init();
#elif defined(VCLIB_RENDER_BACKEND_BGFX)
            ImGui_ImplBgfx_Init();
#endif // VCLIB_RENDER_BACKEND_*
        }
#endif // VCLIB_WITH_QT
    }

    // releases the imgui backends and context bound to the window
    virtual void onClose()
    {
        ImGuiContext* previous = ImGui::GetCurrentContext();
        ImGui::SetCurrentContext(mContext);
#ifdef VCLIB_RENDER_BACKEND_OPENGL2
        ImGui_ImplOpenGL2_Shutdown();
#elif defined(VCLIB_RENDER_BACKEND_BGFX)
        ImGui_ImplBgfx_Shutdown();
#endif // VCLIB_RENDER_BACKEND_*
#ifdef VCLIB_WITH_GLFW
        if constexpr (DRA::WINDOW_MANAGER_ID == WindowManagerId::GLFW_WINDOW) {
            ImGui_ImplGlfw_Shutdown();
        }
#endif // VCLIB_WITH_GLFW
#ifdef VCLIB_WITH_QT
        if constexpr (DRA::WINDOW_MANAGER_ID == WindowManagerId::QT_WIDGET) {
            ImGui_ImplQt_Shutdown();
        }
#endif // VCLIB_WITH_QT
        ImGui::DestroyContext(mContext);
        if (previous != mContext)
            ImGui::SetCurrentContext(previous);
        mContext = nullptr;

#ifdef VCLIB_RENDER_BACKEND_BGFX
        // never create the context here: if it has been shut down, the view
        // id is already gone
        if (vcl::Context::isInitialized() &&
            vcl::Context::instance().isValidViewId(mImguiViewId)) {
            vcl::Context::instance().releaseViewId(mImguiViewId);
        }
        mImguiViewId = BGFX_INVALID_VIEW;
#endif
    }

    virtual void onDraw(uint viewId)
    {
        ImGui::SetCurrentContext(mContext);

        // imgui frame
#ifdef VCLIB_RENDER_BACKEND_OPENGL2
        ImGui_ImplOpenGL2_NewFrame();
#elif defined(VCLIB_RENDER_BACKEND_BGFX)
        (void) viewId;
        bgfx::setViewFrameBuffer(mImguiViewId, derived()->frameBuffer());
        ImGui_ImplBgfx_NewFrame(mImguiViewId);
#endif // VCLIB_RENDER_BACKEND_*
#ifdef VCLIB_WITH_GLFW
        if constexpr (DRA::WINDOW_MANAGER_ID == WindowManagerId::GLFW_WINDOW) {
            newGlfwFrame();
        }
#endif // VCLIB_WITH_GLFW
#ifdef VCLIB_WITH_QT
        if constexpr (DRA::WINDOW_MANAGER_ID == WindowManagerId::QT_WIDGET) {
            ImGui_ImplQt_NewFrame();
        }
#endif // VCLIB_WITH_QT
        ImGui::NewFrame();

#ifdef VCLIB_RENDER_BACKEND_OPENGL2
        this->onDrawContent(viewId);
#elif defined(VCLIB_RENDER_BACKEND_BGFX)
        this->onDrawContent(mImguiViewId);
#endif // VCLIB_RENDER_BACKEND_*
    }

    virtual void onPostDraw()
    {
        ImGui::SetCurrentContext(mContext);

        // imgui rendering
        ImGui::Render();
#ifdef VCLIB_RENDER_BACKEND_OPENGL2
        ImGui_ImplOpenGL2_RenderDrawData(ImGui::GetDrawData());
#elif defined(VCLIB_RENDER_BACKEND_BGFX)
        ImGui_ImplBgfx_RenderDrawData(ImGui::GetDrawData());
#endif // VCLIB_RENDER_BACKEND_*
#ifndef __linux__
        // FIXME #4: find a clean way to properly update the WindowManager
        // as fast as possible (update inside the paintEvent is not allowed by
        // qt)
        derived()->update();
#endif
    }

    virtual bool onKeyPress(Key::Enum key, const KeyModifiers& modifiers)
    {
        return wantCapture(false);
    }

    virtual bool onKeyRelease(Key::Enum key, const KeyModifiers& modifiers)
    {
        return wantCapture(false);
    }

    virtual bool onMouseMove(double x, double y, const KeyModifiers& modifiers)
    {
#ifdef VCLIB_WITH_GLFW
        if constexpr (DRA::WINDOW_MANAGER_ID == WindowManagerId::GLFW_WINDOW) {
            // from the pixels of the canvas to the logical ones of ImGui
            ImGui::SetCurrentContext(mContext);
            ImGuiIO& io = ImGui::GetIO();
            io.AddMousePosEvent(
                float(x) / io.DisplayFramebufferScale.x,
                float(y) / io.DisplayFramebufferScale.y);
        }
#endif // VCLIB_WITH_GLFW
        return wantCapture();
    }

    virtual bool onMousePress(
        MouseButton::Enum   button,
        double              x,
        double              y,
        const KeyModifiers& modifiers)
    {
        return wantCapture();
    }

    virtual bool onMouseRelease(
        MouseButton::Enum   button,
        double              x,
        double              y,
        const KeyModifiers& modifiers)
    {
        return wantCapture();
    }

    virtual bool onMouseDoubleClick(
        MouseButton::Enum   button,
        double              x,
        double              y,
        const KeyModifiers& modifiers)
    {
        return wantCapture();
    }

    virtual bool onMouseScroll(
        double              x,
        double              y,
        const KeyModifiers& modifiers)
    {
        return wantCapture();
    }

protected:
    bool isWindowMinimized() const { return derived()->isMinimized(); }

private:
    bool wantCapture(bool mouse = true)
    {
        ImGui::SetCurrentContext(mContext);
        const auto& io = ImGui::GetIO();
        return mouse ? io.WantCaptureMouse : io.WantCaptureKeyboard;
    }

#ifdef VCLIB_WITH_GLFW
    // Starts the frame of the GLFW backend, that on Windows and X11 uses
    // physical pixels: moves the scale from the size of the window to the one
    // of the framebuffer. On the other platforms the scale given by ImGui is 1.
    void newGlfwFrame()
    {
        GLFWwindow* window = derived()->glfwWindow();
        float       scale  = ImGui_ImplGlfw_GetContentScaleForWindow(window);
        if (scale <= 0.0f) // some virtual monitors
            scale = 1.0f;

        ImGuiIO& io = ImGui::GetIO();
        // the backend moves the mouse to this position, when ImGui asks for it
        const ImVec2 mousePos = io.MousePos;
        if (io.WantSetMousePos)
            io.MousePos = ImVec2(mousePos.x * scale, mousePos.y * scale);
        ImGui_ImplGlfw_NewFrame();
        io.MousePos = mousePos;

        io.DisplaySize.x /= scale;
        io.DisplaySize.y /= scale;
        io.DisplayFramebufferScale.x *= scale;
        io.DisplayFramebufferScale.y *= scale;

        // When the mouse didn't enter a focused window, ImGui reads its
        // position by itself, in physical pixels: the last one given counts.
        if (glfwGetWindowAttrib(window, GLFW_FOCUSED)) {
            double x = 0.0;
            double y = 0.0;
            glfwGetCursorPos(window, &x, &y);
            io.AddMousePosEvent(float(x) / scale, float(y) / scale);
        }
    }
#endif // VCLIB_WITH_GLFW
};

} // namespace vcl::imgui

#endif // VCL_IMGUI_IMGUI_DRAWER_H
