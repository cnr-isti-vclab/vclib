// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_RENDER_CONCEPTS_WINDOW_MANAGER_H
#define VCL_RENDER_CONCEPTS_WINDOW_MANAGER_H

#include <vclib/render/window_managers.h>

#include <vclib/space/core.h>

#include <concepts>

namespace vcl {
/**
 * @brief The WindowManagerConcept concept is used to check if a class satisfies
 * the requirements of the WindowManager concept.
 *
 * Each class that satisfies this concept can be used as a window manager in the
 * @ref vcl::RenderApp class (first template parameter). The WindowManager class
 * is responsible for managing the window and the window events.
 *
 * It is a class that is templated on the RenderApp class (using the CRTP
 * pattern). The class is then allowed to access the member functions of the
 * public members of the @ref vcl::RenderApp class and all the members of the
 * @ref vcl::RenderApp::WM inner class.
 *
 * Moreoever, to work correctly with the RenderApp class, the Canvas class and
 * the Drawer classes, **the WindowManager class should call for each event**
 * (e.g. resize, mouseMove, ...) **the corresponding member function of
 * the vcl::RenderApp::WM inner class**. This is necessary to propagate the
 * event to the Canvas and to the Drawer objects. This requirement is not
 * modeled in this concept definition because any platform can have different
 * event handling.
 *
 * @par Lifecycle
 *
 * The RenderApp owns the lifecycle of the canvas and the drawers (see
 * vcl::RenderApp); the window manager only reports what happens to the window,
 * through the vcl::RenderApp::WM member functions:
 * - Its constructor creates the window, but must not call the RenderApp, nor
 *   must `winId()`, which the RenderApp constructor calls before constructing
 *   the canvas: the canvas and the drawers are constructed after the window
 *   manager. This includes the events sent while the native window is created
 *   (e.g. a Qt resize).
 * - It calls `init` when the rendering context is ready, if it defers the
 *   initialization (see `DEFER_RENDER_INIT`). Otherwise the RenderApp
 *   constructor initializes, inside `runInRenderContext(fn)`.
 * - It calls `resize`, `paint` and the input event functions when they
 *   happen. With OpenGL, it makes the context of the window current before
 *   `init`, `resize` and `paint`.
 * - It calls `surfaceHidden` and `surfaceShown` when the native surface of
 *   the window is hidden and shown (e.g. Qt, which may destroy the native
 *   surface of a hidden window).
 * - If it destroys the native window while the RenderApp is alive (e.g. glfw,
 *   when the user closes the window), it calls `close` right before, with the
 *   context of the window current, and then calls nothing else.
 * - Otherwise the RenderApp destructor closes the canvas and the drawers,
 *   before the window manager is destroyed. It runs the close inside
 *   `runInRenderContext(fn)`, which makes the window's rendering context
 * current when needed (e.g. OpenGL) and restores the previous one afterwards
 * (see vcl::RenderApp::WM::close()).
 *
 * The RenderApp ignores the calls that do not fit the lifecycle (e.g. a paint
 * before `init`, or any call after `close`).
 *
 * @par Constructors
 *
 * The class must have the following constructors:
 * - `WindowManagerType(ParentType* parent = nullptr)`: Default constructor that
 * initializes the window manager with a parent object (if available).
 * - `WindowManagerType(const std::string& windowTitle, uint width, uint height,
 * ParentType* parent = nullptr)`: Constructor that initializes the window
 * manager with the window title, the initial width and height of the window,
 * and a parent object (if available).
 *
 * @par Inner types
 *
 * The class must have the following inner types:
 * - `ParentType`: The type of the parent object of the window manager. This
 * object is used to propagate events from the window manager to the parent
 * object, if available. The parent object is necessary only on some platforms
 * (e.g. Qt). If the parent object is not available, the type should be set to
 * `void`.
 *
 * @par Static constants
 *
 * The class must have the following static constants:
 * - `WINDOW_MANAGER_ID`: The ID of the window manager. It is used to identify
 * the window manager implementation (if necessary) by the DerivedRenderApp
 * class. It must be a static constant of type `uint`. The value of the constant
 * must be equal to one of the values of the @ref vcl::WindowManagerId struct.
 * - `DEFER_RENDER_INIT`: a `static constexpr bool`. When `false`, RenderApp
 * initializes the canvas and drawers at the end of its constructor, inside
 * `runInRenderContext(fn)`, so the rendering context must be ready by then.
 * When `true`, the window manager must call `RenderApp::WM::init()` after
 * construction, when the rendering context is ready and current, and before
 * its first paint. It may call it again when it gives the window a new context
 * (e.g. Qt): only the first call initializes, and the canvas and drawers set
 * the state of the new context at each paint.
 * - `OWNS_FRAME`: a `static constexpr bool`. When `true`, the window manager
 * drives a standalone top-level surface, so the canvas submits the backend
 * frame at the end of `onPaint()` (e.g. `bgfx::frame()`). When `false`, the
 * surface is embedded inside a host `RenderApp` (e.g. an ImGui dockable
 * widget): the canvas renders into an offscreen target without advancing the
 * backend frame, and the host notifies frame completion via
 * `RenderApp::WM::postFrame()`.
 *
 * @par Member functions
 *
 * The class must have the following member functions:
 * - `windowTitle() -> std::string`: Returns the title of the window (any type
 * convertible to `std::string`).
 * - `setWindowTitle(const std::string&) -> void`: Sets the title of the window.
 * - `width() -> uint`: Returns the width of the window.
 * - `height() -> uint`: Returns the height of the window.
 * - `isMinimized() -> bool`: Returns true if the window is minimized (any type
 * convertible to `bool`). A window manager without minimized windows (e.g.
 * headless) returns false.
 * - `dpiScale() -> Point2Concept`: Returns the DPI scale of the window.
 * - `winId() -> void*`: Returns the platform dependent identifier of the
 * window.
 * - `displayId() -> void*`: Returns the platform dependent identifier of the
 * display where the window is placed. This parameter is required only on linux
 * platforms, it can be left nullptr in other platforms. Must be a static
 * method.
 * - `handleType() -> vcl::NativeWindowHandleType`: Returns the native window
 * handle type. Must be a static method.
 * - `update() -> void`: Updates the window.
 * - `setContinuousRedraw(bool) -> void`: When true, the window is painted
 * continuously, without waiting for `update()` (e.g. for benchmarking); when
 * false, it is painted on request. It does nothing in a window manager that
 * already paints at every iteration of its loop (glfw) or that has no display
 * (headless).
 * - `runInRenderContext(auto&& fn) -> void`: Calls `fn()` with the rendering
 * context of the window current when applicable (e.g. OpenGL) and restores the
 * previously current context afterwards; for window managers without a
 * thread-local rendering context, simply calls `fn()`.
 */
template<typename T>
concept WindowManagerConcept = requires (
    T&&                                obj,
    typename RemoveRef<T>::ParentType* pPtr,
    std::string                        s,
    uint                               u,
    void (*fn)()) {
    typename RemoveRef<T>::ParentType;

    { RemoveRef<T>::WINDOW_MANAGER_ID } -> std::same_as<const uint&>;
    { RemoveRef<T>::DEFER_RENDER_INIT } -> std::same_as<const bool&>;
    { RemoveRef<T>::OWNS_FRAME } -> std::same_as<const bool&>;

    RemoveRef<T>();
    RemoveRef<T>(pPtr);
    RemoveRef<T>(s, u, u);
    RemoveRef<T>(s, u, u, pPtr);

    { obj.windowTitle() } -> std::convertible_to<std::string>;

    { obj.width() } -> std::convertible_to<uint>;
    { obj.height() } -> std::convertible_to<uint>;

    { obj.isMinimized() } -> std::convertible_to<bool>;

    { obj.dpiScale() } -> Point2Concept;

    obj.winId(); // todo: try to check return type, should be void*
    { RemoveRef<T>::displayId() } -> std::same_as<void*>;
    { RemoveRef<T>::handleType() } -> std::same_as<vcl::NativeWindowHandleType>;

    // non const requirements
    requires IsConst<T> || requires {
        { obj.setWindowTitle(std::string()) } -> std::same_as<void>;

        { obj.update() } -> std::same_as<void>;

        { obj.setContinuousRedraw(bool()) } -> std::same_as<void>;

        { obj.runInRenderContext(fn) } -> std::same_as<void>;
    };
};

} // namespace vcl

#endif // VCL_RENDER_CONCEPTS_WINDOW_MANAGER_H
